#include "../../../include/NodeFactory.hpp"
#include "Logarithm.hpp"
#include "Multiply.hpp"
#include "Exponentiate.hpp"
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


    ScalarNodePtr Logarithm::simplify(ScalarOpPtr opNode, const NodeContext& context) const
    {
        const auto& args = opNode->getArguments();
        if (args.size() != 2)
            throw std::runtime_error("Malformed logarithm!");
        
        auto innerOp = SoftCasting::toOperator(opNode->getArgument<NodeKind::Number>(0));

        if(innerOp && innerOp->is<Exponentiate>() && innerOp->getArgument(0) == (opNode->getArgument(1)))
            return innerOp->getArgument<NodeKind::Number>(1);
        
        return opNode; 
    }

    ScalarNodePtr Logarithm::expand(ScalarOpPtr opNode, const NodeContext& context) const
    {
        const auto& args = opNode->getArguments<NodeKind::Number>();
        if (args.size() != 2)
            throw std::runtime_error("Malformed logarithm!");

        ScalarNodePtr argument = args[0];
        ScalarNodePtr base = args[1];

        if (auto baseOp = SoftCasting::toOperator(base); baseOp && baseOp->is<Exponentiate>())
        {
            auto invExp = context.nodeFactory.makeOperator<NodeKind::Number>("^", {baseOp->getArgument<NodeKind::Number>(1), context.nodeFactory.makeNumber(-1)});
            return context.nodeFactory.makeOperator<NodeKind::Number>("*", {
                invExp,
                context.nodeFactory.makeOperator<NodeKind::Number>("log", {argument, baseOp->getArgument<NodeKind::Number>(0)})
            });
        }

        auto innerOp = SoftCasting::toOperator(argument);
        if(!innerOp)
            return opNode;
        
        vector<ScalarNodePtr> newArgs;
        if(innerOp->is<Multiply>())
        {
            for(const auto& arg:innerOp->getArguments<NodeKind::Number>())
            {
                newArgs.push_back(context.nodeFactory.makeOperator<NodeKind::Number>("log",{arg,base}));
            }
            return context.nodeFactory.makeOperator<NodeKind::Number>("+",newArgs);
        }
        if(innerOp->is<Exponentiate>())
        {
            return context.nodeFactory.makeOperator<NodeKind::Number>("*",{innerOp->getArgument<NodeKind::Number>(1),context.nodeFactory.makeOperator("log",{innerOp->getArgument<NodeKind::Number>(0),opNode->getArgument<NodeKind::Number>(1)})});
        }        

        return opNode;
    }


    ScalarNodePtr Logarithm::localCollapseStructure(ScalarOpPtr opNode, const NodeContext& context) const
    {
        const auto& args = opNode->getArguments<NodeKind::Number>();
        if (args.size() != 2)
            throw std::runtime_error("Malformed logarithm!");

        ScalarNodePtr argument = args[0];
        ScalarNodePtr base = args[1];
        auto innerOp = SoftCasting::toOperator(argument);
        
        // If the internal structures of the argument and base are identical, log_b(b) is exactly 1
        if (argument == base) {
            return context.nodeFactory.makeNumber(1);
        }

        // if (auto bNum = Casting::toNumber(base))
        //     if( auto aNum = Casting::toNumber(argument)) {
        //         return evaluate({aNum,bNum},Environment());
        //     }
      
        if(innerOp && innerOp->is<Exponentiate>())
        {
            if(innerOp->getArgument(0) == base)
                return innerOp->getArgument<NodeKind::Number>(1); // log(x^b,x) = b
        }

        if (auto num = SoftCasting::toRational(argument)) {
            if(num->getFraction() == 1)
                return context.nodeFactory.makeNumber(0);
        }


        return opNode;
    }
    std::string Logarithm::toString(const ArgRange<NodeKind::Number> &args) const
    {
        if(args.size() != 2)
            throw std::runtime_error("Malformed logarithm!");

        bool natural = false;

        if(NumberPtr num = SoftCasting::toNumber(args[1]))
            if(ScalarSymbolPtr sym = SoftCasting::toSymbol(args[1]))
                if(sym->getName() == "e")
                    natural = true;

        if(natural)
            return "ln("+args[0]->toString()+")";
        else if (auto rat = SoftCasting::toRational(args[1]); rat && rat->getFraction() == 10) // log base 10
            return "log("+args[0]->toString()+")";
        else
            return "log(" + args[0]->toString() +"," + args[1]->toString() + ")";
    }
    std::string Logarithm::toLaTeX(const ArgRange<NodeKind::Number> &args, const LaTeXSettings &settings) const
    {
        if (args.size() != 2)
            throw std::runtime_error("Malformed logarithm!");

        std::string argStr = args[0]->toLaTeX(settings);
        
        if (ScalarSymbolPtr sym = SoftCasting::toSymbol(args[1]); sym && sym->type() == NodeStructuralType::SymbolicConstant && sym->getName() == "e")
            return "\\ln\\left(" + argStr + "\\right)";
        else if (auto rat = SoftCasting::toRational(args[1]); rat && rat->getFraction() == 10) // log base 10
            return "\\log\\left(" + argStr + "\\right)";

        std::string baseStr = args[1]->toLaTeX(settings);
        return "\\log_{" + baseStr + "}\\left(" + argStr + "\\right)";
    }

}