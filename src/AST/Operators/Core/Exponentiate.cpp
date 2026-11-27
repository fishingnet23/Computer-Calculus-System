#include "../../include/NodeFactory.hpp"
#include "Exponentiate.hpp"
#include "../../include/Utilities.hpp"


namespace AST
{



    Exponentiate::Exponentiate():OpDefinition({OpProperty::RIGHT_ASSOCIATIVE}){}


    InfFloat Exponentiate::approximate(const vector<InfFloat> &operands) const
    {
        if(operands.size()!=2)
            throw std::runtime_error("Malformed exponentiation!");

        return pow(operands[0],operands[1]);
    }

    NodePtr Exponentiate::simplify(OpPtr opNode) const
    {
        auto exp = opNode->getArgument(1);
        auto base = opNode->getArgument(0);

        auto expOp = SoftCasting::toOperator(exp);
        auto baseOp = SoftCasting::toOperator(base);
        auto expRat = SoftCasting::toRational(exp);
        
        if(expOp && expOp->getName() == "log")
        {
            auto logBase = expOp->getArgument(1);
                if(logBase == base)
                    return expOp->getArgument(0); // return the inner expression of the log
        }

        if (baseOp && baseOp->getName() == "*")
        {
            vector<NodePtr> distributedArgs;
            distributedArgs.reserve(baseOp->getArguments().size());
            for (const auto& child : baseOp->getArguments())
            {
                distributedArgs.push_back(NodeFactory::makeOperator("^", {child, exp}));
            }
            return NodeFactory::makeOperator("*", distributedArgs);
        }

        //the general (a^b)^c = a^(b*c)
        if (baseOp && baseOp->getName() == "^")
        {
            auto& innerArgs = baseOp->getArguments();
            NodePtr innerBase = innerArgs[0];
            NodePtr innerExp = innerArgs[1];

            NodePtr newCombinedExp = NodeFactory::makeOperator("*", {innerExp, exp});
            
            return NodeFactory::makeOperator("^", {innerBase, newCombinedExp});
        }

        if(!expRat)
            return opNode;
        
        
        if(!expRat->isInteger())
            return opNode;
        
        InfInt n = expRat->getNumerator();
        
        if(baseOp && baseOp->getName() == "sin" && abs(n) >= 2) // sin(u)^(2k) -> (1-cos(u)^2)^k & sin(u)^(2k+-1) -> sin(u)^(+-1)*(1-cos(u)^2)^k
        {   
            
            InfInt k = n/2; // integer division
            
            // assume sin is not malformed
            auto cosSquared = NodeFactory::makeOperator("^",{NodeFactory::makeOperator("cos",{baseOp->getArgument(0)}),NodeFactory::makeNumber(2)});
            auto oneMinus = NodeFactory::makeOperator("-",{NodeFactory::One(),cosSquared});
            auto toTheK = NodeFactory::makeOperator("^",{oneMinus,NodeFactory::makeNumber(k)});
            
            if(n % 2 == 0) // k = 2n
                return toTheK; // (1-cos(u)^2)^k
            // k=2n+1 or k=2n-1
            auto sinFactor = (n > 0) ? baseOp : NodeFactory::makeOperator("^", {baseOp, NodeFactory::makeNumber(-1)});
            return NodeFactory::makeOperator("*", {sinFactor, toTheK});
        }

        return opNode; 
    }

    NodePtr Exponentiate::expand(OpPtr opNode) const
    {
        auto& args = opNode->getArguments();
        if (args.size() != 2)
            throw std::runtime_error("Malformed exponentiation!");

        NodePtr base = args[0];
        NodePtr exp = args[1];

        

        auto expOp = SoftCasting::toOperator(exp);

        
        if(expOp)
        {
            // x^(a+b) -> x^a*x^b
            if(expOp->getName() == "+")
            {
                const auto& expArgs = expOp->getArguments();
                vector<NodePtr> termsToMultiply;
                termsToMultiply.reserve(expArgs.size());

                for(const auto& arg:expArgs)
                {
                    termsToMultiply.push_back(NodeFactory::makeOperator("^",{base,arg}));
                }

                return NodeFactory::makeOperator("*",termsToMultiply);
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

        if (baseOp->getName() == "+")
        {
            NodePtr result = NodeFactory::makeNumber(1);
            NodePtr currentMultiplier = base;

            while (n > 0)
            {
                if (n % 2 == 1)
                {
                    result = OperatorNode::canonicalize(NodeFactory::makeOperator("*", {result, currentMultiplier}));
                }
                if (n > 1)
                {
                    currentMultiplier =  OperatorNode::canonicalize(NodeFactory::makeOperator("*", {currentMultiplier, currentMultiplier}));
                }
                n /= 2;
            }
            if(n<0)
                result = NodeFactory::makeOperator("^",{result,NodeFactory::makeNumber(-1)});

            return result;
        }
        return opNode;
    }

    NodePtr Exponentiate::localCollapseStructure(OpPtr opNode) const
    {
        auto& args = opNode->getArguments();
        if (args.size() != 2)
            throw std::runtime_error("Malformed exponentiation!");

        NodePtr base = args[0];
        NodePtr exp = args[1];

        auto baseNum = SoftCasting::toRational(base);
        auto expNum = SoftCasting::toRational(exp);
        auto baseVar = SoftCasting::toVariable(base);
        auto innerOp = SoftCasting::toOperator(base);

        // check if the base is the imaginary identity i, if it is, cycle the degree
        if (baseVar && baseVar->getName() == "i" && expNum)
        {
            auto expFrac = expNum->getFraction();
            static auto normalizeI = [](const InfInt& power, const NodePtr& base) -> NodePtr {                
                InfInt rem = power % 4;
                if (rem < 0) rem += 4;

                if (rem == 0) return NodeFactory::makeNumber(1);
                if (rem == 1) return base; // returns i
                if (rem == 2) return NodeFactory::makeNumber(-1);
                // Returns -i as (-1 * i)
                return NodeFactory::makeOperator("*", {NodeFactory::makeNumber(-1), base});
            };

            InfInt p = numerator(expFrac);
            InfInt q = denominator(expFrac);

            if (q == 1)
            {
                return normalizeI(p, base);
            }

            // Reduce p modulo 4*q so angle (p * pi) / (2 * q) is in [0, 2*pi)
            InfInt mod = 4 * q;
            p %= mod;
            if (p < 0) p += mod;

            if (p % q == 0)
            {
                return normalizeI(p / q, base);
            }

            // Angle is (p / (2 * q)) * pi
            InfRational angleCoeff(p, 2 * q); // assumes InfRational reduces fraction to lowest terms
            NodePtr angle = NodeFactory::makeOperator(
                "*", {NodeFactory::makeNumber(angleCoeff), NodeFactory::makeNumberFromLiteral("pi")});

            NodePtr cosPart = NodeFactory::makeOperator("cos", {angle});
            NodePtr sinPart = NodeFactory::makeOperator(
                "*", {base, NodeFactory::makeOperator("sin", {angle})});

            return NodeFactory::makeOperator("+", {cosPart, sinPart});

        }
        if (baseNum)
        {
            InfFloat baseVal = baseNum->getValue();
            if (baseVal == 1.0)
                return NodeFactory::makeNumber(1);
            if (baseVal == 0.0)
            {
                if (expNum && expNum->getValue() == 0)
                    throw std::runtime_error("Indeterminate form: 0^0");
                if (!expNum || expNum->getValue() > 0)
                    return NodeFactory::makeNumber(0);
            }
            if(auto numericExponent = SoftCasting::toRational(exp))
            {
                auto baseFrac = baseNum->getFraction();
                auto expFrac = numericExponent->getFraction();
                // there's a hidden complex number in here
                if (baseFrac < 0 && (denominator(expFrac) % 2 == 0))
                {
                    auto iPower = numerator(expFrac); 
                    
                    auto posBase = NodeFactory::makeNumber(-baseFrac);
                    auto realPart = NodeFactory::makeOperator("^", {posBase, exp});
                    
                    auto iSymbol = NodeFactory::makeVariable("i");
                    NodePtr imagPart;
                    if (iPower == 1) {
                        imagPart = iSymbol;
                    } else {
                        imagPart = NodeFactory::makeOperator("^", {iSymbol, NodeFactory::makeNumber(iPower)});
                    }
                    
                    return NodeFactory::makeOperator("*", {realPart, imagPart});
                }
            }
        }
        if (expNum)
        {
            auto expFrac = expNum->getFraction();
            
            if (expFrac == 0)
                return NodeFactory::makeNumber(1);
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

                return NodeFactory::makeNumber(res);
            }
            // integer radical, try to simplify
            else if(baseNum && baseNum->getValue() >= 0 && baseNum->getValue() == floor(baseNum->getValue()) && numerator(expFrac) == 1)
            {
                auto radicand = numerator(baseNum->getFraction());
                unsigned long long rootSize = denominator(expFrac).convert_to<unsigned long long>();
                InfInt outCoeff;
                InfInt outRadicand;
                Utilities::simplifyRoot(rootSize,radicand,outCoeff,outRadicand);

                if(outRadicand == 1) {
                    return NodeFactory::makeNumber(outCoeff);
                }
                auto remainderRootNode = NodeFactory::makeOperator("^", {NodeFactory::makeNumber(outRadicand), exp});

                if(outCoeff == 1) {
                    return remainderRootNode;
                }
                return OperatorNode::simplify(NodeFactory::makeOperator("*", {NodeFactory::makeNumber(outCoeff), remainderRootNode}));

            }
        }
        

        // (a^b)^c = a^(b*c) when b and c are both integers
        if (innerOp && innerOp->getName() == "^")
        {
            auto& innerArgs = innerOp->getArguments();
            NodePtr innerBase = innerArgs[0];
            NodePtr innerExp = innerArgs[1];

            auto innerExpNum = SoftCasting::toRational(innerExp);
            // b and c are both integers
            if(expNum && innerExpNum && expNum->isInteger() && innerExpNum->isInteger())
            {
                NodePtr newCombinedExp = NodeFactory::makeOperator("*", {innerExp, exp});
                return NodeFactory::makeOperator("^", {innerBase, newCombinedExp});
            }
        }

        return opNode;
    }
    std::string Exponentiate::toString(const vector<NodePtr> &args) const
    {
        if (args.size() < 2)
            return "";

        std::string baseStr = args[0]->toString();
        bool wrapBase = false;

        if (auto baseOp = SoftCasting::toOperator(args[0]);
            baseOp && baseOp->getDefinition()->getFormat() != OpDefinition::Format::EXPLICIT_FUNCTION) {
            wrapBase = true;
        } else if (auto rat = SoftCasting::toRational(args[0])) {
            auto frac = rat->getFraction();
            if (frac < 0 || denominator(frac) != 1) {
                wrapBase = true;
            }
        } else if (!baseStr.empty() && baseStr[0] == '-') {
            wrapBase = true;
        }

        static auto isNegative = [](NodePtr node){
            if(auto rat = SoftCasting::toRational(node); rat && rat->getFraction()<0)
                return true;
            auto op = SoftCasting::toOperator(node);
            if(op && op->getName() == "*")
                if(auto rat = SoftCasting::toRational(op->getArgument(0)); rat && rat->getFraction() < 0)
                    return true;
            return false;
        };

        std::string str;
        auto exp = args[1];
        bool negative = isNegative(exp);

        auto expRat = SoftCasting::toRational(exp);
        if(negative && expRat)
        {
            // make it positive
            if(expRat->getFraction() == -1)
                exp = nullptr; // no exp!
            else
                exp = NodeFactory::makeNumber(-expRat->getFraction());
        }
        else if(auto opExp = SoftCasting::toOperator(exp); opExp && negative)
        {
            auto ratCoeff = SoftCasting::toRational(opExp->getArgument(0));
            if(ratCoeff && ratCoeff->getNumerator() < 0)
            {
                if(ratCoeff->getFraction() == -1)
                {
                    exp = opExp->remakeWithoutArgument(0);
                }
                else
                {
                    vector<NodePtr> newArgs = opExp->getArguments(); // get a copy
                    newArgs[0] = NodeFactory::makeNumber(-ratCoeff->getFraction()); // insert the negation in position 0
                    exp = NodeFactory::makeOperator("*",newArgs);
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
            std::string numeratorExp = (wrapBase ? "(" + baseStr + ")" : baseStr) + "^" + AST::toString(expRat->getNumerator());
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

    std::string Exponentiate::toLaTeX(const vector<NodePtr> &args, const LaTeXSettings &settings) const
    {
        if (args.size() < 2)
            return "";

        std::string baseStr = args[0]->toLaTeX(settings);
        bool wrapBase = false;

        if (auto baseOp = SoftCasting::toOperator(args[0]);
            baseOp && baseOp->getDefinition()->getFormat() != OpDefinition::Format::EXPLICIT_FUNCTION) {
            wrapBase = true;
        } else if (auto rat = SoftCasting::toRational(args[0])) {
            auto frac = rat->getFraction();
            if (frac < 0 || denominator(frac) != 1) {
                wrapBase = true;
            }
        } else if (!baseStr.empty() && baseStr[0] == '-') {
            wrapBase = true;
        }

        static auto isNegative = [](NodePtr node) {
            if (auto rat = SoftCasting::toRational(node); rat && rat->getFraction() < 0)
                return true;
            auto op = SoftCasting::toOperator(node);
            if (op && op->getName() == "*")
                if (auto rat = SoftCasting::toRational(op->getArgument(0)); rat && rat->getFraction() < 0)
                    return true;
            return false;
        };

        auto exp = args[1];
        bool negative = isNegative(exp);
        auto expRat = SoftCasting::toRational(exp);

        if (negative && expRat)
        {
            if (expRat->getFraction() == -1)
                exp = nullptr;
            else
                exp = NodeFactory::makeNumber(-expRat->getFraction());
        }
        else if (auto opExp = SoftCasting::toOperator(exp); opExp && negative)
        {
            auto ratCoeff = SoftCasting::toRational(opExp->getArgument(0));
            if (ratCoeff && ratCoeff->getNumerator() < 0)
            {
                if (ratCoeff->getFraction() == -1)
                {
                    exp = opExp->remakeWithoutArgument(0);
                }
                else
                {
                    vector<NodePtr> newArgs = opExp->getArguments();
                    newArgs[0] = NodeFactory::makeNumber(-ratCoeff->getFraction());
                    exp = NodeFactory::makeOperator("*", newArgs);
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

            // only wrap the base inside the radical if raising it to power n
            std::string radicand = (n == 1) ? baseStr : (wrappedBase + "^{" + AST::toString(n) + "}");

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