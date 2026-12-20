#include "Multiply.hpp"
#include "../../../include/NodeFactory.hpp"
#include "Exponentiate.hpp"
#include "Add.hpp"

namespace AST
{
    Multiply::Multiply():OpDefinition({OpProperty::COMMUTATIVE,OpProperty::TRUE_ASSOCIATIVE}){}

    InfFloat Multiply::approximate(const vector<InfFloat>& values, const NodeContext& context) const
    {
        
        InfFloat f(1);

        for (const auto& arg : values) {
            f*=arg;
        }
        return f;
    }
    ScalarNodePtr Multiply::simplify(ScalarOpPtr opNode, const NodeContext& context) const
    {
        const auto& oldArgs = opNode->getArguments<NodeKind::Number>();

        constexpr int IDENTITY_ELEMENT = 1;
        constexpr int ABSORBING_ELEMENT = 0;

        std::map<ScalarNodePtr, ScalarNodePtr> degreeMap; 

        for(auto arg : oldArgs)
        {
            if(auto rational = SoftCasting::toRational(arg)) {
                if(rational->getFraction() == ABSORBING_ELEMENT)
                    return context.nodeFactory.makeNumber(ABSORBING_ELEMENT);
            }

            ScalarNodePtr degree = context.nodeFactory.makeNumber(1);
            ScalarNodePtr nodeToInsert = arg;

            // look for exponents
            if(auto op = SoftCasting::toOperator<NodeKind::Number>(arg))
            {
                if(op->is<Exponentiate>())
                {
                    auto base = op->getArgument<NodeKind::Number>(0);
                    auto exponent = op->getArgument<NodeKind::Number>(1);
                    
                        degree = exponent;
                        nodeToInsert = base;            
                }
            }

            // check if the base is a number
            if(auto rational = SoftCasting::toRational(nodeToInsert))
            {
                auto frac = rational->getFraction();
                InfInt absNumerator = abs(numerator(frac));
                InfInt absDenominator = abs(denominator(frac));


                // normalize all rationals into a standard form so symbolic comparrison can account for reciprocals
                // 1/2 -> 2^-1, 3/5 -> (5/3)^-1, 5/3 -> 5/3 (since 5>3)
                if(absDenominator > absNumerator)
                {
                    frac = InfRational(denominator(frac),numerator(frac));
                    degree = context.nodeFactory.makeOperator<NodeKind::Number>("unary-",{degree});
                    nodeToInsert = context.nodeFactory.makeNumber(frac);
                }

                // if(degree == 1 && map.find(nodeToInsert) == map.end()) 
                // {
                //     constant *= rational->getFraction();
                //     continue; // Safe to consume globally
                // }
            }

            // update the map
            if(degreeMap.find(nodeToInsert) == degreeMap.end())
                degreeMap[nodeToInsert] = degree;
            else
                degreeMap[nodeToInsert] = context.nodeFactory.makeOperator<NodeKind::Number>("+",{degreeMap[nodeToInsert], degree}); // delegate to addition 
        }

        // simplify the map
        InfRational constant(1); // create constant accumulator
        std::map<ScalarNodePtr, ScalarNodePtr> simplifiedMap;
        for(auto& [node, degree] : degreeMap)
        {
            if(ScalarOpPtr degreeAddition = SoftCasting::toOperator<NodeKind::Number>(degree))
            {
                degree = OperatorNode::simplify(degreeAddition,context); // combine like exponents using addition directly
            }
            RationalPtr degreeRat = SoftCasting::toRational(degree);
            if(degreeRat && degreeRat->getFraction() == 0) { 
                continue;
            }
            // consume non symbolic constants
            else if(degreeRat && degreeRat->getFraction() == 1) {
                if(auto rational = SoftCasting::toRational(node)) {
                    constant *= rational->getFraction();
                    continue;
                }
            }
            else if(degreeRat && degreeRat->getFraction() == -1)
            {
                if(auto rational = SoftCasting::toRational(node)) {
                    constant *= InfRational(1,rational->getFraction());
                    continue;
                }
            }
            simplifiedMap[node] = degree; 
        }

        degreeMap.clear(); 

        // rebuild the simplified arguments
        vector<ScalarNodePtr> reconstructed;
        reconstructed.reserve(oldArgs.size());

        if(constant != IDENTITY_ELEMENT)
            reconstructed.push_back(context.nodeFactory.makeNumber(constant));
        
        for(auto& [node, degree] : simplifiedMap)
        {
            RationalPtr degreeRat = SoftCasting::toRational(degree); 

            if(degreeRat && degreeRat->getFraction() == 1)
            {
                reconstructed.push_back(node);
                continue;
            }
            // if there is multiplicity in the degree, split it out
            // it may not be as compact, but its more cannonical and exposes more simple structure
            // x^((a*b+c)/a) -> x^b*x^(c/a) (example: 5^(3/2) = 5^((2+1)/2) = 5*5^(1/2))
            else if(degreeRat && abs(degreeRat->getNumerator())>degreeRat->getDenominator())
            {
                InfInt rem = degreeRat->getNumerator()%degreeRat->getDenominator();
                InfInt multiplicity = degreeRat->getNumerator()/degreeRat->getDenominator(); // integer division

                ScalarNodePtr factor1;
                if (multiplicity == 1)
                    factor1 = node;
                else 
                    factor1 = context.nodeFactory.makeOperator<NodeKind::Number>("^", {node,context.nodeFactory.makeNumber(multiplicity)});

                reconstructed.push_back(factor1);
                if (rem != 0)
                {
                    auto factor2 = context.nodeFactory.makeOperator<NodeKind::Number>("^", {
                        node,
                        context.nodeFactory.makeNumber(InfRational(rem, degreeRat->getDenominator()))
                    });

                    reconstructed.push_back(factor2);
                }                
            }
            else
                reconstructed.push_back(context.nodeFactory.makeOperator<NodeKind::Number>("^", {node, degree}));
        }        

        opNode = context.nodeFactory.getWithArguments<NodeKind::Number>(opNode, reconstructed); 
        return localCollapseStructure(opNode,context); 
    }
    ScalarNodePtr Multiply::expand(ScalarOpPtr opNode, const NodeContext& context) const
    {

        // a(b+c) = a*b+a*c
        vector<vector<ScalarNodePtr>> currentCombinations = {{}};

        for(const auto& arg : opNode->getArguments<NodeKind::Number>())
        {
            vector<vector<ScalarNodePtr>> nextCombinations;
            
            if(const auto& addOp = SoftCasting::toOperator<NodeKind::Number>(arg); addOp && addOp->is<Add>()) // distribute over addition
            {
                for(const auto& existingTerms : currentCombinations)
                {
                    for(const auto& addArg : addOp->getArguments<NodeKind::Number>())
                    {
                        auto newCombination = existingTerms;
                        newCombination.push_back(addArg);
                        nextCombinations.push_back(newCombination);
                    }
                }
            }
            else
            {
                for(auto existingTerms : currentCombinations)
                {
                    existingTerms.push_back(arg);
                    nextCombinations.push_back(existingTerms);
                }
            }
            currentCombinations = std::move(nextCombinations);
        }

        vector<ScalarNodePtr> sumArguments;
        for(const auto& termGroup : currentCombinations)
        {
            if(termGroup.size() == 1)
            {
                sumArguments.push_back(termGroup[0]);
            }
            else
            {
                auto rawGroupNode = context.nodeFactory.makeOperator<NodeKind::Number>("*", termGroup);
                sumArguments.push_back(rawGroupNode);
            }
        }

        if(sumArguments.size() == 1)
        {
            return sumArguments[0];
        }

        return context.nodeFactory.makeOperator<NodeKind::Number>("+", sumArguments);
    }


    ScalarNodePtr Multiply::localCollapseStructure(ScalarOpPtr opNode, const NodeContext& context) const
    {

        const auto& oldArgs = opNode->getArguments<NodeKind::Number>();

        vector<ScalarNodePtr> newArgs;
        newArgs.reserve(oldArgs.size());
        InfRational constantProduct(1);

        for(const auto& node: oldArgs)
        {
            if(const auto& number = SoftCasting::toRational(node))
            {
                if(number->getFraction() == 0)
                    return context.nodeFactory.makeNumber(0);
                if(number->getFraction() == 1)
                    continue;
                constantProduct *= number->getFraction();
                continue;
            }

            newArgs.push_back(node);
        }

        if (newArgs.empty())
            return context.nodeFactory.makeNumber(constantProduct);
        if(constantProduct != 1)
            newArgs.insert(newArgs.begin(), context.nodeFactory.makeNumber(constantProduct));
        if(newArgs.size() == 1)
            return newArgs[0]; // collapse to child

        opNode = context.nodeFactory.getWithArguments<NodeKind::Number>(opNode,newArgs);
        return opNode;
    }
    std::string Multiply::toString(const ArgRange<NodeKind::Number> &args) const
    {
        if (args.empty()) 
            return "";

        NodeFactory temp(8 * 1024);

        // seperate divisions so that the print can be prety
        vector<ScalarNodePtr> numeratorList;
        vector<ScalarNodePtr> denominatorList;
        
        // collect into the numerator and denominator buckets
        for(const auto& arg:args)
        {
            auto currRat = SoftCasting::toRational(arg);
            if(currRat)
            {
                if(currRat->getNumerator() != 1)
                    numeratorList.push_back(temp.makeNumber(currRat->getNumerator()));

                if(currRat->getDenominator() != 1)
                    denominatorList.push_back(temp.makeNumber(currRat->getDenominator()));

                continue;
            }

            auto currOp = SoftCasting::toOperator(arg);

            if(!currOp || !currOp->is<Exponentiate>())
            {
                numeratorList.push_back(arg);
                continue;
            }
            
            auto ratExp = SoftCasting::toRational(currOp->getArgument(1));
            auto opExp = SoftCasting::toOperator(currOp->getArgument(1));
            if(ratExp && ratExp->getNumerator() < 0)
                if(ratExp->getFraction() == -1)
                    denominatorList.push_back(currOp->getArgument<NodeKind::Number>(0));
                else
                    denominatorList.push_back(temp.makeOperator<NodeKind::Number>("^",{currOp->getArgument<NodeKind::Number>(0), temp.makeNumber(-ratExp->getFraction())}));
            else if(opExp && opExp->is<Multiply>()) // the exponent is a multipliction node
            {
                auto ratCoeff = SoftCasting::toRational(opExp->getArgument(0));
                if(ratCoeff && ratCoeff->getNumerator() < 0)
                {
                    if(ratCoeff->getFraction() == -1)
                    {
                        ScalarNodePtr remade = opExp->remakeWithoutArgument(0,{temp}).get();
                        denominatorList.push_back(temp.makeOperator<NodeKind::Number>("^",{currOp->getArgument<NodeKind::Number>(0), remade}));
                        continue;
                    }

                    auto newArgs = opExp->getArgumentsCopy<NodeKind::Number>(); // get a copy
                    newArgs[0] = temp.makeNumber(-ratCoeff->getFraction()); // insert the negation in position 0
                    denominatorList.push_back(temp.makeOperator<NodeKind::Number>("^",{currOp->getArgument<NodeKind::Number>(0), temp.makeOperator<NodeKind::Number>("*",newArgs)}));
                }
                else
                    numeratorList.push_back(arg);
            }
            else
                numeratorList.push_back(arg);
            
        }

        std::string str = "";

        auto precedence = getPrecedence();
        auto getWrappedString = [precedence,&numeratorList](const ScalarNodePtr& node) {
            auto op = SoftCasting::toOperator(node);
            auto rat = SoftCasting::toRational(node);
            if ((rat && denominator(rat->getFraction())!=1 )|| (op && op->getDefinition()->getPrecedence() < precedence)) {
                return "(" + node->toString() + ")";
            }
            else if(rat && numerator(rat->getFraction()) == -1 && denominator(rat->getFraction()) == 1 && numeratorList.size() > 1)
                return std::string("-"); // print -x instead of -1x
            return node->toString();
        };

        auto determineString = [getWrappedString](size_t i, const vector<ScalarNodePtr>& list)
        {
            std::string currStr = getWrappedString(list[i]);
            if(i==0)
                return currStr; 

            auto prevNumber = SoftCasting::toRawNumber(list[i-1]);
            auto currNumber = SoftCasting::toRawNumber(list[i]);
            auto currVar    = SoftCasting::toVariable(list[i]);
            auto currOp     = SoftCasting::toOperator(list[i]);

            bool startsWithParen = currStr.front() == '(';

            // Check if prevNumber is -1
            auto prevRat = SoftCasting::toRational(list[i - 1]);
            bool prevIsNegOne = prevRat && prevRat->getFraction() == -1;

            if (prevNumber && (currVar || list[i]->type() == NodeStructuralType::SymbolicConstant) )
            {
                return currStr;
            }
            else if (prevNumber && currOp && (startsWithParen || (currOp->is<Exponentiate>() && SoftCasting::toSymbol(currOp->getArgument(0)) || currOp->getDefinition()->getFormat() == BaseOpDefinition::Format::EXPLICIT_FUNCTION)))
            {
                return currStr;
            }
            else if (prevIsNegOne)
            {
                return currStr;
            }
            else
            {
                return "*"+ currStr;
            }
        };


        bool denEmpty = denominatorList.empty();
        bool numEmpty = numeratorList.empty();

        bool denNeedBrackets = denominatorList.size() >= 2;

        bool numHasLeadingMinus = !numEmpty && determineString(0, numeratorList).front() == '-';
        bool numNeedBrackets = !denEmpty && (numeratorList.size() >= (numHasLeadingMinus ? 3 : 2));

        if(numNeedBrackets)
            str+="(";
        
        for (size_t i = 0; i < numeratorList.size(); i++)
        {
           str+=determineString(i,numeratorList);
        }

        if(numNeedBrackets)
            str+=")";
        if(!denEmpty)
        {
            if(numEmpty)
                {str+="1/";}
            else
                {str+="/";}
        }
        if(denNeedBrackets)
            str+="(";
        for (size_t i = 0; i < denominatorList.size(); i++)
        {
           str+=determineString(i,denominatorList);
        }
        if(denNeedBrackets)
            str+=")";

        return str;
    }

    std::string Multiply::toLaTeX(const ArgRange<NodeKind::Number> &args, const LaTeXSettings &settings) const
    {
        if (args.empty())
            return "";

        NodeFactory temp(8 * 1024);

        vector<ScalarNodePtr> numeratorList;
        vector<ScalarNodePtr> denominatorList;

        // separate factors into numerator and denominator buckets
        for (const auto& arg : args)
        {
            if (auto currRat = SoftCasting::toRational(arg))
            {
                if (currRat->getNumerator() != 1)
                    numeratorList.push_back(temp.makeNumber(currRat->getNumerator()));

                if (currRat->getDenominator() != 1)
                    denominatorList.push_back(temp.makeNumber(currRat->getDenominator()));

                continue;
            }

            auto currOp = SoftCasting::toOperator(arg);
            if (!currOp || !currOp->is<Exponentiate>())
            {
                numeratorList.push_back(arg);
                continue;
            }

            auto ratExp = SoftCasting::toRational(currOp->getArgument(1));
            auto opExp = SoftCasting::toOperator(currOp->getArgument(1));

            if (ratExp && ratExp->getNumerator() < 0)
            {
                if (ratExp->getFraction() == -1)
                    denominatorList.push_back(currOp->getArgument<NodeKind::Number>(0));
                else
                    denominatorList.push_back(temp.makeOperator<NodeKind::Number>("^", {currOp->getArgument<NodeKind::Number>(0), temp.makeNumber(-ratExp->getFraction())}));
            }
            else if (opExp && opExp->is<Multiply>()) // exponent is a multiplication node
            {
                auto ratCoeff = SoftCasting::toRational(opExp->getArgument<NodeKind::Number>(0));
                if (ratCoeff && ratCoeff->getNumerator() < 0)
                {
                    if (ratCoeff->getFraction() == -1)
                    {
                        denominatorList.push_back(temp.makeOperator<NodeKind::Number>("^", {currOp->getArgument<NodeKind::Number>(0), opExp->remakeWithoutArgument(0,{temp}).get()}));
                        continue;
                    }

                    auto newArgs = opExp->getArgumentsCopy<NodeKind::Number>();
                    newArgs[0] = temp.makeNumber(-ratCoeff->getFraction());
                    denominatorList.push_back(temp.makeOperator<NodeKind::Number>("^", {currOp->getArgument<NodeKind::Number>(0), temp.makeOperator<NodeKind::Number>("*", newArgs)}));
                }
                else
                {
                    numeratorList.push_back(arg);
                }
            }
            else
            {
                numeratorList.push_back(arg);
            }
        }

        auto precedence = getPrecedence();

        // wrap individual factors in special cases
        auto getWrappedLaTeX = [precedence, &settings](const ScalarNodePtr& node, const vector<ScalarNodePtr>& list) -> std::string {
            auto op = SoftCasting::toOperator(node);
            auto rat = SoftCasting::toRational(node);

            if ((rat && denominator(rat->getFraction()) != 1) ||
                (op && op->getDefinition()->getPrecedence() < precedence))
            {
                return "\\left(" + node->toLaTeX(settings) + "\\right)";
            }
            else if (rat && numerator(rat->getFraction()) == -1 && denominator(rat->getFraction()) == 1 && list.size() > 1)
            {
                return "-"; // render -x instead of -1x
            }
            return node->toLaTeX(settings);
        };

        // join factors using implicit multiplication or \cdot
        auto buildProduct = [&getWrappedLaTeX,settings](const vector<ScalarNodePtr>& list) -> std::string {
            std::string result;
            for (size_t i = 0; i < list.size(); i++)
            {
                std::string currStr = getWrappedLaTeX(list[i], list);
                if (i == 0)
                {
                    result += currStr;
                    continue;
                }
                if(settings.multiply == LaTeXSettings::MultiplyStyle::StrictDot)
                {
                    result += " \\cdot " + currStr;
                    continue;
                }

                auto prevNumber = SoftCasting::toRawNumber(list[i - 1]);
                auto currVar    = SoftCasting::toVariable(list[i]);
                auto currOp     = SoftCasting::toOperator(list[i]);

                // Check if current factor starts with "\left("
                bool startsWithParen = currStr.rfind("\\left(", 0) == 0;

                // Check if prevNumber is -1
                auto prevRat = SoftCasting::toRational(list[i - 1]);
                bool prevIsNegOne = prevRat && prevRat->getFraction() == -1;

                if (prevNumber && (currVar || list[i]->type() == NodeStructuralType::SymbolicConstant) )
                {
                    result += currStr;
                }
                else if (prevNumber && currOp && (startsWithParen || (currOp->is<Exponentiate>() && SoftCasting::toSymbol(currOp->getArgument(0)) || currOp->getDefinition()->getFormat() == BaseOpDefinition::Format::EXPLICIT_FUNCTION)))
                {
                    result += currStr;
                }
                else if (prevIsNegOne)
                {
                    result += currStr;
                }
                else
                {
                    result += " \\cdot " + currStr;
                }
            }
            return result;
        };

        // assemble numerator and denominator
        bool denEmpty = denominatorList.empty();
        bool numEmpty = numeratorList.empty();

        std::string numStr = numEmpty ? "1" : buildProduct(numeratorList);
        if (denEmpty)
        {
            return numEmpty ? "" : numStr;
        }

        std::string denStr = buildProduct(denominatorList);
        bool numHasLeadingMinus = !numEmpty && numStr.front() == '-';

        if (settings.fracForDivision)
        {
            if(numHasLeadingMinus)
            {
                numStr = numStr.substr(1);//trim the minus
                return "-\\frac{" + numStr + "}{" + denStr + "}";
            }
            else
                return "\\frac{" + numStr + "}{" + denStr + "}";
        }
        else
        {
            bool denNeedBrackets = denominatorList.size() >= 2;
            bool numNeedBrackets = !numEmpty && (numeratorList.size() >= (numHasLeadingMinus ? 3 : 2));

            std::string out;
            out += numNeedBrackets ? "\\left(" + numStr + "\\right)" : numStr;
            out += "/";
            out += denNeedBrackets ? "\\left(" + denStr + "\\right)" : denStr;
            return out;
        }
    }


    ScalarOpPtr Multiply::buildInverseOf(ScalarOpPtr opToInvert, const NodeContext& context) const
    {
        if(opToInvert->getDefinition()->getName() != getName())
            return nullptr; // not the same operator

        const auto& args = opToInvert->getArguments<NodeKind::Number>();
        vector<ScalarNodePtr> newArgs;
        newArgs.reserve(args.size());

        for(const auto& arg: args)
        {
            newArgs.push_back(context.nodeFactory.makeOperator<NodeKind::Number>("^",{arg,context.nodeFactory.makeNumber(-1)})); // a^(-1) = 1/a
        }

        return context.nodeFactory.makeOperator<NodeKind::Number>("*",newArgs);

    }



}