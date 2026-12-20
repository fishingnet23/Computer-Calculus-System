#include "../../../include/NodeFactory.hpp"
#include "Exponentiate.hpp"
#include "../../../include/Utilities.hpp"
#include "Logarithm.hpp"
#include "Multiply.hpp"
#include "Add.hpp"
#include "../Trigonometry/Sin.hpp"

namespace AST
{



    Exponentiate::Exponentiate():OpDefinition({OpProperty::RIGHT_ASSOCIATIVE}){}


    InfFloat Exponentiate::approximate(const vector<InfFloat> &operands, const NodeContext& context) const
    {
        if(operands.size()!=2)
            throw std::runtime_error("Malformed exponentiation!");

        return pow(operands[0],operands[1]);
    }

    ScalarNodePtr Exponentiate::simplify(ScalarOpPtr opNode, const NodeContext& context) const
    {
        auto exp = opNode->getArgument<NodeKind::Number>(1);
        auto base = opNode->getArgument<NodeKind::Number>(0);

        auto expOp = SoftCasting::toOperator<NodeKind::Number>(exp);
        auto baseOp = SoftCasting::toOperator<NodeKind::Number>(base);
        auto expRat = SoftCasting::toRational(exp);
        
        if(expOp && expOp->is<Logarithm>())
        {
            auto logBase = expOp->getArgument<NodeKind::Number>(1);
                if(logBase == base)
                    return expOp->getArgument<NodeKind::Number>(0); // return the inner expression of the log
        }

        if (baseOp && baseOp->is<Multiply>())
        {
            vector<ScalarNodePtr> distributedArgs;
            distributedArgs.reserve(baseOp->getArguments<NodeKind::Number>().size());
            for (const auto& child : baseOp->getArguments<NodeKind::Number>())
            {
                distributedArgs.push_back(context.nodeFactory.makeOperator<NodeKind::Number>("^", {child, exp}));
            }
            return context.nodeFactory.makeOperator<NodeKind::Number>("*", distributedArgs);
        }

        //the general (a^b)^c = a^(b*c)
        if (baseOp && baseOp->is<Exponentiate>())
        {
            const auto& innerArgs = baseOp->getArguments<NodeKind::Number>();
            ScalarNodePtr innerBase = innerArgs[0];
            ScalarNodePtr innerExp = innerArgs[1];

            ScalarNodePtr newCombinedExp = context.nodeFactory.makeOperator<NodeKind::Number>("*", {innerExp, exp});
            
            return context.nodeFactory.makeOperator<NodeKind::Number>("^", {innerBase, newCombinedExp});
        }

        if(!expRat)
            return opNode;
        
        
        if(!expRat->isInteger())
            return opNode;
        
        InfInt n = expRat->getNumerator();
        
        if(baseOp && baseOp->is<Sin>() && abs(n) >= 2) // sin(u)^(2k) -> (1-cos(u)^2)^k & sin(u)^(2k+-1) -> sin(u)^(+-1)*(1-cos(u)^2)^k
        {   
            
            InfInt k = n/2; // integer division
            
            // assume sin is not malformed
            auto cosSquared = context.nodeFactory.makeOperator<NodeKind::Number>("^",{context.nodeFactory.makeOperator("cos",{baseOp->getArgument<NodeKind::Number>(0)}),context.nodeFactory.makeNumber(2)});
            auto oneMinus = context.nodeFactory.makeOperator<NodeKind::Number>("-",{context.nodeFactory.One(),cosSquared});
            auto toTheK = context.nodeFactory.makeOperator<NodeKind::Number>("^",{oneMinus,context.nodeFactory.makeNumber(k)});
            
            if(n % 2 == 0) // k = 2n
                return toTheK; // (1-cos(u)^2)^k
            // k=2n+1 or k=2n-1
            auto sinFactor = (n > 0) ? baseOp : context.nodeFactory.makeOperator<NodeKind::Number>("^", {baseOp, context.nodeFactory.makeNumber(-1)});
            return context.nodeFactory.makeOperator<NodeKind::Number>("*", {sinFactor, toTheK});
        }

        return opNode; 
    }

    ScalarNodePtr Exponentiate::expand(ScalarOpPtr opNode, const NodeContext& context) const
    {
        const auto& args = opNode->getArguments<NodeKind::Number>();
        if (args.size() != 2)
            throw std::runtime_error("Malformed exponentiation!");

        ScalarNodePtr base = args[0];
        ScalarNodePtr exp = args[1];

        auto expOp = SoftCasting::toOperator(exp);

        if(expOp)
        {
            // x^(a+b) -> x^a*x^b
            if(expOp->is<Add>())
            {
                const auto& expArgs = expOp->getArguments<NodeKind::Number>();
                vector<ScalarNodePtr> termsToMultiply;
                termsToMultiply.reserve(expArgs.size());

                for(const auto& arg:expArgs)
                {
                    termsToMultiply.push_back(context.nodeFactory.makeOperator<NodeKind::Number>("^",{base,arg}));
                }

                return context.nodeFactory.makeOperator<NodeKind::Number>("*",termsToMultiply);
            }
        }

        if (SoftCasting::toVariable(base) || SoftCasting::toNumber(base))
        {
            return opNode;
        }
        auto baseOp = SoftCasting::toOperator(base);
        if (!baseOp) 
        {
            return opNode;
        }


        InfRational expVal;
        auto expRat = SoftCasting::toRational(exp);
        if(expRat)
            expVal = expRat->getFraction();
        else
            return opNode;

        if (!expRat->isInteger()) return opNode; 
        if (expVal == 1) return base;
        InfInt n = numerator(expVal);

        if (expVal < 0 )
            return opNode;

        if (baseOp->is<Add>())
        {
            ScalarNodePtr result = context.nodeFactory.makeNumber(1);
            ScalarNodePtr currentMultiplier = base;

            while (n > 0)
            {
                if (n % 2 == 1)
                {
                    result = OperatorNode::canonicalize(context.nodeFactory.makeOperator<NodeKind::Number>("*", {result, currentMultiplier}),context);
                }
                if (n > 1)
                {
                    currentMultiplier =  OperatorNode::canonicalize(context.nodeFactory.makeOperator<NodeKind::Number>("*", {currentMultiplier, currentMultiplier}),context);
                }
                n /= 2;
            }
            if(n<0)
                result = context.nodeFactory.makeOperator<NodeKind::Number>("^",{result,context.nodeFactory.makeNumber(-1)});

            return result;
        }
        return opNode;
    }

    ScalarNodePtr Exponentiate::localCollapseStructure(ScalarOpPtr opNode, const NodeContext& context) const
    {
        const auto& args = opNode->getArguments<NodeKind::Number>();
        if (args.size() != 2)
            throw std::runtime_error("Malformed exponentiation!");

        ScalarNodePtr base = args[0];
        ScalarNodePtr exp = args[1];

        auto baseNum = SoftCasting::toRational(base);
        auto expNum = SoftCasting::toRational(exp);
        auto baseVar = SoftCasting::toVariable(base);
        auto innerOp = SoftCasting::toOperator(base);

        // check if the base is the imaginary identity i, if it is, cycle the degree
        if (baseVar && baseVar->getName() == "i" && expNum)
        {
            auto expFrac = expNum->getFraction();
            static auto normalizeI = [](const InfInt& power, const ScalarNodePtr& base, const NodeContext& context) -> ScalarNodePtr {                
                InfInt rem = power % 4;
                if (rem < 0) rem += 4;

                if (rem == 0) return context.nodeFactory.makeNumber(1);
                if (rem == 1) return base; // returns i
                if (rem == 2) return context.nodeFactory.makeNumber(-1);
                // Returns -i as (-1 * i)
                return context.nodeFactory.makeOperator<NodeKind::Number>("*", {context.nodeFactory.makeNumber(-1), base});
            };

            InfInt p = numerator(expFrac);
            InfInt q = denominator(expFrac);

            if (q == 1)
            {
                return normalizeI(p, base,context);
            }

            // Reduce p modulo 4*q so angle (p * pi) / (2 * q) is in [0, 2*pi)
            InfInt mod = 4 * q;
            p %= mod;
            if (p < 0) p += mod;

            if (p % q == 0)
            {
                return normalizeI(p / q, base,context);
            }

            // Angle is (p / (2 * q)) * pi
            InfRational angleCoeff(p, 2 * q); // assumes InfRational reduces fraction to lowest terms
            ScalarNodePtr angle = context.nodeFactory.makeOperator<NodeKind::Number>(
                "*", {context.nodeFactory.makeNumber(angleCoeff), context.nodeFactory.makeNumberFromLiteral("pi")});

            ScalarNodePtr cosPart = context.nodeFactory.makeOperator<NodeKind::Number>("cos", {angle});
            ScalarNodePtr sinPart = context.nodeFactory.makeOperator<NodeKind::Number>(
                "*", {base, context.nodeFactory.makeOperator("sin", {angle})});

            return context.nodeFactory.makeOperator<NodeKind::Number>("+", {cosPart, sinPart});

        }
        if (baseNum)
        {
            InfRational baseVal = baseNum->getFraction();

            if (baseVal == 1.0)
                return context.nodeFactory.makeNumber(1);
            if (baseVal == 0.0)
            {
                if (expNum && expNum->getFraction() == 0)
                    throw std::runtime_error("Indeterminate form: 0^0");
                if (!expNum || expNum->getFraction() > 0)
                    return context.nodeFactory.makeNumber(0);
            }
            if(auto numericExponent = SoftCasting::toRational(exp))
            {
                auto baseFrac = baseNum->getFraction();
                auto expFrac = numericExponent->getFraction();
                // there's a hidden complex number in here
                if (baseFrac < 0 && (denominator(expFrac) % 2 == 0))
                {
                    auto iPower = numerator(expFrac); 
                    
                    auto posBase = context.nodeFactory.makeNumber(-baseFrac);
                    auto realPart = context.nodeFactory.makeOperator<NodeKind::Number>("^", {posBase, exp});
                    
                    auto iSymbol = context.nodeFactory.makeNumberFromLiteral("i");
                    ScalarNodePtr imagPart;
                    if (iPower == 1) {
                        imagPart = iSymbol;
                    } else {
                        imagPart = context.nodeFactory.makeOperator<NodeKind::Number>("^", {iSymbol, context.nodeFactory.makeNumber(iPower)});
                    }
                    
                    return context.nodeFactory.makeOperator<NodeKind::Number>("*", {realPart, imagPart});
                }
            }
        }
        if (expNum)
        {
            auto expFrac = expNum->getFraction();
            
            if (expFrac == 0)
                return context.nodeFactory.makeNumber(1);
            if (expFrac == 1)
                return base; // strip the operator
        
            if (baseNum && denominator(expFrac) == 1)
            {  
                auto baseFrac = baseNum->getFraction();
                InfInt p = pow(numerator(baseFrac),abs(numerator(expFrac)).convert_to<unsigned long>());
                InfInt q = pow(denominator(baseFrac),abs(numerator(expFrac)).convert_to<unsigned long>());
                InfRational res;
                if(numerator(expFrac) >= 0 || p==0)
                    res = InfRational(p,q);
                else
                    res = InfRational(q,p);

                return context.nodeFactory.makeNumber(res);
            }
            // integer radical, try to simplify
            else if(baseNum && baseNum->getFraction() >= 0 && numerator(expFrac) == 1)
            {
                auto radicand = numerator(baseNum->getFraction());
                unsigned long long rootSize = denominator(expFrac).convert_to<unsigned long long>();
                InfInt outCoeff;
                InfInt outRadicand;
                Utilities::simplifyRoot(rootSize,radicand,outCoeff,outRadicand);

                if(outRadicand == 1) {
                    return context.nodeFactory.makeNumber(outCoeff);
                }
                auto remainderRootNode = context.nodeFactory.makeOperator<NodeKind::Number>("^", {context.nodeFactory.makeNumber(outRadicand), exp});

                if(outCoeff == 1) {
                    return remainderRootNode;
                }
                return context.nodeFactory.makeOperator<NodeKind::Number>("*", {context.nodeFactory.makeNumber(outCoeff), remainderRootNode});

            }
            // extract duplicate factors when the base is real ( 2^(3/2) -> 2*2^(1/2) )
            else if(baseNum && baseNum->getFraction() >= 0)
            {
                auto expNum = numerator(expFrac);
                auto expDen = denominator(expFrac);

                auto multiplicity = expNum / expDen;
                if (multiplicity == 0)
                    return opNode;

                auto rem = expNum % expDen;


                ScalarNodePtr factor1;
                if (multiplicity == 1)
                    factor1 = baseNum;
                else 
                    factor1 = context.nodeFactory.makeOperator<NodeKind::Number>("^", {baseNum,context.nodeFactory.makeNumber(multiplicity)});

                if (rem == 0)
                    return factor1;

                auto factor2 = context.nodeFactory.makeOperator<NodeKind::Number>("^", {
                    baseNum,
                    context.nodeFactory.makeNumber(InfRational(rem, expDen))
                });

                return context.nodeFactory.makeOperator<NodeKind::Number>("*", {factor1, factor2});
            }
        }
        

        // (a^b)^c = a^(b*c) when b and c are both integers
        if (innerOp && innerOp->is<Exponentiate>())
        {
            const auto& innerArgs = innerOp->getArguments<NodeKind::Number>();
            ScalarNodePtr innerBase = innerArgs[0];
            ScalarNodePtr innerExp = innerArgs[1];

            auto innerExpNum = SoftCasting::toRational(innerExp);
            // b and c are both integers
            if(expNum && innerExpNum && expNum->isInteger() && innerExpNum->isInteger())
            {
                ScalarNodePtr newCombinedExp = context.nodeFactory.makeOperator<NodeKind::Number>("*", {innerExp, exp});
                return context.nodeFactory.makeOperator<NodeKind::Number>("^", {innerBase, newCombinedExp});
            }
        }

        return opNode;
    }
    std::string Exponentiate::toString(const ArgRange<NodeKind::Number> &args) const
    {
        if (args.size() < 2)
            return "";
        
        NodeFactory temp(8 * 1024);

        std::string baseStr = args[0]->toString();
        bool wrapBase = false;

        if (auto baseOp = SoftCasting::toOperator(args[0]);
            baseOp && baseOp->getDefinition()->getFormat() != BaseOpDefinition::Format::EXPLICIT_FUNCTION) {
            wrapBase = true;
        } else if (auto rat = SoftCasting::toRational(args[0])) {
            auto frac = rat->getFraction();
            if (frac < 0 || denominator(frac) != 1) {
                wrapBase = true;
            }
        } else if (!baseStr.empty() && baseStr[0] == '-') {
            wrapBase = true;
        }

        std::string str;
        auto exp = args[1];
        bool negative = Utilities::isNegative(exp);

        auto expRat = SoftCasting::toRational(exp);
        if(negative && expRat)
        {
            // make it positive
            if(expRat->getFraction() == -1)
                exp = nullptr; // no exp!
            else
                exp = temp.makeNumber(-expRat->getFraction());
        }
        else if(auto opExp = SoftCasting::toOperator(exp); opExp && negative)
        {
            auto ratCoeff = SoftCasting::toRational(opExp->getArgument(0));
            if(ratCoeff && ratCoeff->getNumerator() < 0)
            {
                if(ratCoeff->getFraction() == -1)
                {
                    exp = ScalarNodePtr{opExp->remakeWithoutArgument(0,{temp}).get()};
                }
                else
                {
                    auto newArgs = opExp->getArgumentsCopy<NodeKind::Number>(); // get a copy
                    newArgs[0] = temp.makeNumber(-ratCoeff->getFraction()); // insert the negation in position 0
                    exp = temp.makeOperator("*",newArgs);
                }
            }
        }
        expRat = SoftCasting::toRational(exp); // update the rational view
        
        bool isRoot = exp && expRat && abs(expRat->getDenominator()) > 1;
        bool isSqrt = isRoot && expRat->getDenominator() == 2;

        if(negative)
            str ="1/";
        
        if(isRoot)
        {   
            std::string numeratorExp;
            
            if(auto bRat = SoftCasting::toRational(args[0]))
            {
                InfInt n = expRat->getNumerator();
                InfRational res(pow(bRat->getNumerator(),n.convert_to<unsigned long long>()),pow(bRat->getDenominator(),n.convert_to<unsigned long long>()));
                numeratorExp = temp.makeNumber(res)->toString();
            }
            else
                numeratorExp = (wrapBase ? "(" + baseStr + ")" : baseStr) + "^" + AST::toString(expRat->getNumerator());

            std::string denominatorString = AST::toString(expRat->getDenominator());
            if(isSqrt)
                if(expRat->getNumerator() == 1)
                    str+= "sqrt("+baseStr+")";
                else
                    str+= "sqrt("+numeratorExp+")";
            else if(expRat->getNumerator() == 1)
                str += "root("+baseStr+"," + denominatorString + ")";
            else
                str += "root("+numeratorExp+"," + denominatorString + ")";
            return str; // done
        }
        else
            str += wrapBase ? "(" + baseStr + ")" : baseStr;

        
        bool wrapExp =exp && ( SoftCasting::toOperator(exp) || (expRat && denominator(expRat->getFraction()) != 1));            
        if (wrapExp)
            str += "^(" + exp->toString() + ")";
        else if(exp)
            str += "^" + exp->toString();
        

        return str;
    }

    std::string Exponentiate::toLaTeX(const ArgRange<NodeKind::Number> &args, const LaTeXSettings &settings) const
    {
        if (args.size() < 2)
            return "";

        NodeFactory temp(8 * 1024);

        std::string baseStr = args[0]->toLaTeX(settings);
        bool wrapBase = false;

        if (auto baseOp = SoftCasting::toOperator(args[0]);
            baseOp && baseOp->getDefinition()->getFormat() != BaseOpDefinition::Format::EXPLICIT_FUNCTION) {
            wrapBase = true;
        } else if (auto rat = SoftCasting::toRational(args[0])) {
            auto frac = rat->getFraction();
            if (frac < 0 || denominator(frac) != 1) {
                wrapBase = true;
            }
        } else if (!baseStr.empty() && baseStr[0] == '-') {
            wrapBase = true;
        }

        auto exp = args[1];
        bool negative = Utilities::isNegative(exp);
        auto expRat = SoftCasting::toRational(exp);

        if (negative && expRat)
        {
            if (expRat->getFraction() == -1)
                exp = nullptr;
            else
                exp = temp.makeNumber(-expRat->getFraction());
        }
        else if (auto opExp = SoftCasting::toOperator(exp); opExp && negative)
        {
            auto ratCoeff = SoftCasting::toRational(opExp->getArgument(0));
            if (ratCoeff && ratCoeff->getNumerator() < 0)
            {
                if (ratCoeff->getFraction() == -1)
                {
                    exp = ScalarNodePtr{opExp->remakeWithoutArgument(0,{temp}).get()};
                }
                else
                {
                    auto newArgs = opExp->getArgumentsCopy<NodeKind::Number>(); // mutable copy
                    newArgs[0] = temp.makeNumber(-ratCoeff->getFraction());
                    exp = temp.makeOperator("*",newArgs);
                }
            }
        }

        expRat = SoftCasting::toRational(exp); // update the rational view
        bool rootNotation = settings.preferRootNotation && expRat && abs(expRat->getDenominator()) > 1;

        std::string wrappedBase = wrapBase ? "\\left(" + baseStr + "\\right)" : baseStr;
        std::string coreStr;

        if (!exp)
        {
            coreStr = wrappedBase;
        }
        else if (rootNotation)
        {
            InfInt n = expRat->getNumerator();
            InfInt d = expRat->getDenominator();
            std::string numeratorExp;
            
            if(auto bRat = SoftCasting::toRational(args[0]))
            {
                InfRational res(pow(bRat->getNumerator(),n.convert_to<unsigned long long>()),pow(bRat->getDenominator(),n.convert_to<unsigned long long>()));
                numeratorExp = temp.makeNumber(res)->toLaTeX(settings);
            }
            else
                numeratorExp = (wrappedBase + "^{" + AST::toString(n) + "}");

            // only wrap the base inside the radical if raising it to power n
            std::string radicand = (n == 1) ? baseStr : numeratorExp;

            coreStr = "\\sqrt";
            if (d != 2)
                coreStr += "[" + AST::toString(d) + "]";
            coreStr += "{" + radicand + "}";
        }
        else
        {
            coreStr = wrappedBase + "^{" + exp->toLaTeX(settings) + "}";
        }

        if (negative)
        {
            if (settings.fracForDivision)
                return "\\frac{1}{" + coreStr + "}";
            else
                return "1/{" + coreStr + "}";
        }

        return coreStr;
    }

}