#include "../../include/NodeFactory.hpp"
#include "Logarithm.hpp"

namespace AST
{
    Logarithm::Logarithm():OpDefinition({OpProperty::RIGHT_ASSOCIATIVE}){}


    InfFloat Logarithm::approximate(const vector<InfFloat>& operands, const NodeContext& context) const {
       if (operands.size() != 2)
        throw std::runtime_error("Malformed logarithm!");

        const GuardFloat x = operands[0];
        const GuardFloat b = operands[1];

        if (x <= 0 || b <= 0 || b == 1)
            throw std::domain_error("Invalid logarithm operands!");

        // Fast, higher-accuracy paths for standard bases
        if (b == 10) return static_cast<InfFloat>(log10(x));
        if (b == 2)  return static_cast<InfFloat>(log2(x));

        const GuardFloat result = log(x) / log(b);
        return static_cast<InfFloat>(result);
    }


    NodePtr Logarithm::simplify(OpPtr opNode, const NodeContext& context) const
    {
        const auto& args = opNode->getArguments();
        if (args.size() != 2)
            throw std::runtime_error("Malformed logarithm!");
        
        auto innerOp = SoftCasting::toOperator(opNode->getArgument(0));

        if(innerOp && innerOp->getName() == "^" && innerOp->getArgument(0) == (opNode->getArgument(1)))
            return innerOp->getArgument(1);
        
        return opNode; 
    }

    NodePtr Logarithm::expand(OpPtr opNode, const NodeContext& context) const
    {
        auto& args = opNode->getArguments();
        if (args.size() != 2)
            throw std::runtime_error("Malformed logarithm!");

        NodePtr argument = args[0];
        NodePtr base = args[1];

        if (auto baseOp = SoftCasting::toOperator(base); baseOp && baseOp->getName() == "^")
        {
            auto invExp = context.nodeFactory.makeOperator("^", {baseOp->getArgument(1), context.nodeFactory.makeNumber(-1)});
            return context.nodeFactory.makeOperator("*", {
                invExp,
                context.nodeFactory.makeOperator("log", {argument, baseOp->getArgument(0)})
            });
        }

        auto innerOp = SoftCasting::toOperator(argument);
        if(!innerOp)
            return opNode;
        
        vector<NodePtr> newArgs;
        if(innerOp->getName() == "*")
        {
            for(const auto& arg:innerOp->getArguments())
            {
                newArgs.push_back(context.nodeFactory.makeOperator("log",{arg,base}));
            }
            return context.nodeFactory.makeOperator("+",newArgs);
        }
        if(innerOp->getName() == "^")
        {
            return context.nodeFactory.makeOperator("*",{innerOp->getArgument(1),context.nodeFactory.makeOperator("log",{innerOp->getArgument(0),opNode->getArgument(1)})});
        }        

        return opNode;
    }


    NodePtr Logarithm::localCollapseStructure(OpPtr opNode, const NodeContext& context) const
    {
        auto& args = opNode->getArguments();
        if (args.size() != 2)
            throw std::runtime_error("Malformed logarithm!");

        NodePtr argument = args[0];
        NodePtr base = args[1];
        auto innerOp = SoftCasting::toOperator(argument);
        
        // If the internal structures of the argument and base are identical, log_b(b) is exactly 1
        if (argument == base) {
            return context.nodeFactory.makeNumber(1);
        }

        // if (auto bNum = Casting::toNumber(base))
        //     if( auto aNum = Casting::toNumber(argument)) {
        //         return evaluate({aNum,bNum},Environment());
        //     }
      
        if(innerOp && innerOp->getName() == "^")
        {
            if(innerOp->getArgument(0) == base)
                return innerOp->getArgument(1); // log(x^b,x) = b
        }

        if (auto num = SoftCasting::toRational(argument)) {
            if(num->getFraction() == 1)
                return context.nodeFactory.makeNumber(0);
        }


        return opNode;
    }
    std::string Logarithm::toString(const vector<NodePtr> &args) const
    {
        if(args.size() != 2)
            throw std::runtime_error("Malformed logarithm!");

        bool natural = false;

        if(NumberPtr num = SoftCasting::toNumber(args[1]))
            if(SymbolPtr sym = SoftCasting::toSymbol(args[1]))
                if(sym->getName() == "e")
                    natural = true;

        if(natural)
            return "ln("+args[0]->toString()+")";
        else if (auto rat = SoftCasting::toRational(args[1]); rat && rat->getFraction() == 10) // log base 10
            return "log("+args[0]->toString()+")";
        else
            return "log(" + args[0]->toString() +"," + args[1]->toString() + ")";
    }
    std::string Logarithm::toLaTeX(const vector<NodePtr> &args, const LaTeXSettings &settings) const
    {
        if (args.size() != 2)
            throw std::runtime_error("Malformed logarithm!");

        std::string argStr = args[0]->toLaTeX(settings);
        
        if (SymbolPtr sym = SoftCasting::toSymbol(args[1]); sym && sym->type() == NodeType::SymbolicConstant && sym->getName() == "e")
            return "\\ln\\left(" + argStr + "\\right)";
        else if (auto rat = SoftCasting::toRational(args[1]); rat && rat->getFraction() == 10) // log base 10
            return "\\log\\left(" + argStr + "\\right)";

        std::string baseStr = args[1]->toLaTeX(settings);
        return "\\log_{" + baseStr + "}\\left(" + argStr + "\\right)";
    }

}