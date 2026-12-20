#include "Nodes.hpp"
#include "../include/NodeFactory.hpp"

#include <string>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <map>
#include <set>
#include <vector>
#include <memory>
#include <algorithm>
#include <numeric>
#include <optional>
#include <variant>
#include <cstddef>
#include <functional>
#include "OperatorNode.hpp"


namespace AST
{

    OperatorNode::OperatorNode(const ArgRange<> &args, const BaseOpDefinition* op, allocator_type alloc) 
        : Symbol(op ? op->getName() : "OP"),Node(op ? op->getStructuralRange() : NodeKind::Any), op(op),arguments(args.begin(),args.end(),alloc)
        {
            constant = true;
            for(const auto& arg:arguments)
            {
                if(auto op = SoftCasting::toOperator(arg))
                {
                    if(!op->constant)
                    {
                        constant = false;
                        break;
                    }
                }
                else if(!SoftCasting::toNumber(arg) && !SoftCasting::toBoolean(arg))
                {
                    constant = false;
                    break;
                }
            }
        } 
 
    NodePtr OperatorNode::remakeWithArgsFromInterval(size_t start, size_t end,const NodeContext& context) const
    {
        vector<NodePtr> args;
        args.reserve(end-start);

        for(size_t i = start;i<end;i++)
            args.push_back(arguments[i]);

        auto res = context.nodeFactory.makeOperator(name,args,kind);
        return res->getDefinition()->localCollapseStructure(res,context);
    }

    NodePtr OperatorNode::remakeWithoutArgument(size_t elementIndex,const NodeContext& context) const
    {
        vector<NodePtr> args;
        args.reserve(arguments.size() - 1);

        for(int i=0;i<arguments.size();i++)
        {
            if(i==elementIndex)
                continue;
            args.push_back(arguments[i]);
        }
        auto res = context.nodeFactory.makeOperator(name,args,kind);
        return res->getDefinition()->localCollapseStructure(res,context);
    }

    OperatorNode::OperatorNode(const OperatorNode& other, allocator_type alloc) 
        : Symbol(other),Node(other), op(other.op) ,arguments(other.arguments,alloc){}

    NodeKind OperatorNode::getStructuralDomain() const
    {
        return op->getStructuralDomain();
    }
    NodeKind OperatorNode::getStructuralRange() const
    {
        return op->getStructuralRange();
    }
    bool OperatorNode::owns(const NodePtr other, bool direct) const
    {
        if(other == this)
            return true;
        // if this operator is associative and the other node is the same operator as this one,
        // check ownership of individual arguments, if all arguments are directly present, the other operator itself is owned
        if (this->getDefinition()->hasProperty(OpProperty::TRUE_ASSOCIATIVE))
        {
            if (auto otherOp = SoftCasting::toOperator(other); otherOp && otherOp->sameOperator(this))
            {
                if(this->getArguments().size() < otherOp->getArguments().size())
                    return false;

                for (const auto& innerArg : otherOp->getArguments())
                {
                    if(direct)
                    {    // check the top level arguments of this, don't recurse
                        if (std::find(arguments.begin(), arguments.end(), innerArg) == arguments.end())
                            return false;
                    }
                    else if(!this->owns(innerArg))
                        return false;
                }
                return true;
            }
        }
        for(const auto& arg:arguments)
        {
            if (direct ? (arg == other) : arg->owns(other))
                return true;
        }
        return false;
    }
    
    bool OperatorNode::isSubstitutable() const
    {
        return op->hasProperty(OpProperty::FUNCTIONAL_MAPPING) && !constant; // constant is redundant here but is for safety in case I change it later
    }
    // method that applies properties of the operator to streamline its arguments
    // for example, sorts the arguments of commutative operators
    OpPtr OperatorNode::_unify(OpPtr opToSimplify,const NodeContext& context, bool recurse)
    {

        if(!opToSimplify)
            return nullptr;

        if(context.nodeFactory.isUnified(opToSimplify))
        {
            if (Config::DEBUG_MODE) std::cout << "Already unified according to NodeFactory: " << opToSimplify->getPostFix() << std::endl;
            return opToSimplify;
        }

        if (Config::DEBUG_MODE) std::cout << "Pre unification: " << opToSimplify->getPostFix() << std::endl;
        // unify children (during expansion/simplification, they may become disorderly again despite the bottom up approach)

        vector<NodePtr> unifiedArgs;
        
        unifiedArgs.reserve(opToSimplify->getArguments().size());
        for(const auto& arg : opToSimplify->getArguments())
            if(auto innerOp = SoftCasting::toOperator(arg); innerOp && recurse) // recurse only if told to
                unifiedArgs.push_back(unify(innerOp,context));
            else
                unifiedArgs.push_back(arg);

        bool associative = opToSimplify->getDefinition()->hasProperty(OpProperty::TRUE_ASSOCIATIVE);
        bool commutative = opToSimplify->getDefinition()->hasProperty(OpProperty::COMMUTATIVE);


        if(associative)
        {
            vector<NodePtr> flattenedArgs = {};
            flattenedArgs.reserve(unifiedArgs.size() * 2);
            for(const auto& arg : unifiedArgs)
            {
                auto op = SoftCasting::toOperator(arg);
                if(op && op->sameOperator(opToSimplify))
                {
                    const OperatorNode* innerOp = arg->asSymbol()->asOperator();
                    for(const auto& innerArg : innerOp->arguments)
                    {
                        flattenedArgs.push_back(innerArg);
                    }
                }
                else
                    flattenedArgs.push_back(arg);
            }
            unifiedArgs = std::move(flattenedArgs);
        }

        if(commutative)
        {

            auto format = opToSimplify->getDefinition()->getSortingFormat();
            if(format == BaseMappingRule::SortingFormat::ASCEND)
                std::sort(unifiedArgs.begin(), unifiedArgs.end(), canonicalLess);
            else if(format == BaseMappingRule::SortingFormat::LEX_PRESERVING_DESCEND)
                std::sort(unifiedArgs.begin(), unifiedArgs.end(), canonicalMore);
            else
                std::sort(unifiedArgs.begin(), unifiedArgs.end(), canonicalMoreReverseAlphabet);
        }

        opToSimplify = context.nodeFactory.makeOperator(opToSimplify->getName(),ArgRange(unifiedArgs),true,opToSimplify->getKind());
        if(Config::DEBUG_MODE) std::cout << "Post unification: " << opToSimplify->getPostFix() << std::endl;

        context.nodeFactory.markUnified(opToSimplify); // this function indeed did its job, let the NodeFactory know

        return opToSimplify;
    }
    NodePtr OperatorNode::_localSimplify(OpPtr opToSimplify,const NodeContext& context)
    {   
        if(!opToSimplify)
            return nullptr;
        return opToSimplify->getDefinition()->localCollapseStructure(opToSimplify,context);
    }
    NodePtr OperatorNode::_simplify(OpPtr opToSimplify,const NodeContext& context)
    {
        if(!opToSimplify)
            return nullptr;
        if (Config::DEBUG_MODE) std::cout << "Pre simplification: " << opToSimplify->getPostFix() << std::endl;
        opToSimplify = unify(opToSimplify,context);
        // simplify locally then try recursively
        auto cleaned = localSimplify(opToSimplify,context);
        opToSimplify = SoftCasting::toOperator(cleaned);
        
        if(!opToSimplify)
            return cleaned;

        vector<NodePtr> simplifiedArgs;
        simplifiedArgs.reserve(opToSimplify->getArguments().size());

        for(const auto& arg : opToSimplify->getArguments())
        {
            if(auto innerOperator = SoftCasting::toOperator(arg)) {
                simplifiedArgs.push_back(simplify(innerOperator,context));
            } else {
                simplifiedArgs.push_back(arg);
            }
        }
        
        opToSimplify = context.nodeFactory.getWithArguments(opToSimplify,ArgRange(simplifiedArgs),opToSimplify->getKind());
        opToSimplify = unify(opToSimplify,context);
    
        // second shallow cleaning, ensures compressions that can only be found after simplifying children are found
        auto postChildClean = opToSimplify->localSimplify(opToSimplify,context);
        opToSimplify = SoftCasting::toOperator(postChildClean);
        
        if(!opToSimplify)
            return postChildClean;

auto* definition = opToSimplify->getDefinition();

if (Config::DEBUG_MODE)
{
    std::cout
        << "[SIMPLIFY DISPATCH]"
        << " Operator: " << opToSimplify->getPostFix()
        << " Node Kind: " << NodeKindHelper::toString(opToSimplify->getKind())
        << " Definition: " << definition->getName()
        << " Domain: " << NodeKindHelper::toString(definition->getStructuralDomain())
        << " Range: " << NodeKindHelper::toString(definition->getStructuralRange())
        << std::endl;
}

auto final = definition->simplify(opToSimplify, context);

if (Config::DEBUG_MODE)
    std::cout << "[SIMPLIFY DISPATCH RETURNED]" << std::endl;
        opToSimplify = SoftCasting::toOperator(final);
        if(!opToSimplify)
            return final;
    
        final = localSimplify(unify(opToSimplify,context),context); // final unification

        if (Config::DEBUG_MODE) std::cout << "Post simplification: " << final->getPostFix() << std::endl;
        return final;
    }
    NodePtr OperatorNode::_expand(OpPtr opToExpand,const NodeContext& context)
    {
        if(!opToExpand)
            return nullptr;

        if (Config::DEBUG_MODE) std::cout << "Pre expansion: " << opToExpand->getPostFix() << std::endl;
        opToExpand = unify(opToExpand,context);
        // simplify locally then try recursively
        auto cleaned = localSimplify(opToExpand,context);
        opToExpand = SoftCasting::toOperator(cleaned);
        
        if(!opToExpand)
            return cleaned;

        vector<NodePtr> simplifiedArgs;
        simplifiedArgs.reserve(opToExpand->getArguments().size());

        for(const auto& arg : opToExpand->getArguments())
        {
            if(auto innerOperator = SoftCasting::toOperator(arg)) {
                simplifiedArgs.push_back(expand(innerOperator,context));
            } else {
                simplifiedArgs.push_back(arg);
            }
        }
        
        opToExpand = context.nodeFactory.getWithArguments(opToExpand,ArgRange(simplifiedArgs),opToExpand->getKind());
        opToExpand = unify(opToExpand,context);
    
        // second shallow cleaning, ensures compressions that can only be found after expanding children are found
        auto postChildClean = opToExpand->getDefinition()->localCollapseStructure(opToExpand,context);
        opToExpand = SoftCasting::toOperator(postChildClean);
        
        if(!opToExpand)
            return postChildClean;

        auto final = opToExpand->getDefinition()->expand(opToExpand,context);
        opToExpand = SoftCasting::toOperator(final);
        if(!opToExpand)
            return final;

        final = localSimplify(unify(opToExpand,context),context); // final unification

        if (Config::DEBUG_MODE) std::cout << "Post expansion: " << final->getPostFix() << std::endl;
        return final;
    }
    NodePtr OperatorNode::_canonicalize(OpPtr opToSimplify,const NodeContext& context)
    {
        NodePtr expanded = expand(opToSimplify,context); 
        
        opToSimplify = SoftCasting::toOperator(expanded);
        if(!opToSimplify)
            return expanded;
            
        return simplify(opToSimplify,context); 
    }
    NodePtr OperatorNode::_factorize(OpPtr opToFactorize,  const NodeContext& context,Config::FactoringSettings settings)
    {
        opToFactorize = unify(opToFactorize,context);

        vector<NodePtr> factorizedArgs;
        factorizedArgs.reserve(opToFactorize->getArguments().size());

        for(const auto& arg : opToFactorize->getArguments())
        {
            if(auto innerOperator = SoftCasting::toOperator(arg)) {
                factorizedArgs.push_back(factorize(innerOperator,context,settings));
            } else {
                factorizedArgs.push_back(arg);
            }
        }

        opToFactorize = context.nodeFactory.getWithArguments(opToFactorize,ArgRange(factorizedArgs),opToFactorize->getKind());
        auto res = simplify(opToFactorize,context);
        opToFactorize = SoftCasting::toOperator(res);
        if(!opToFactorize)
            return res;
        res = opToFactorize->getDefinition()->factorize(opToFactorize,context,settings);
        opToFactorize = SoftCasting::toOperator(res);
        if(!opToFactorize)
            return res;
        res = simplify(opToFactorize,context);
        
        return res;
    }
    InfFloat OperatorNode::approximate(OpPtr opToApproximate, const NodeContext& context)
    {
        vector<InfFloat> approximateArgs;
        approximateArgs.reserve(opToApproximate->getArguments().size());
        for(const auto& arg : opToApproximate->getArguments())
        {
            if(auto innerOperator = SoftCasting::toOperator(arg)) {
                approximateArgs.push_back(approximate(innerOperator,context));
            } else if(auto innerNum = SoftCasting::toNumber(arg)){

                auto val = innerNum->approximate();
                if(!val)
                    throw std::runtime_error("Cannot approximate: '" + arg->toString() + "' as a floating point number.");

                approximateArgs.push_back(*val);
            }
            else
                throw std::runtime_error("Cannot approximate: '" + arg->toString() + "' as a floating point number.");
        }

        auto finalApprox = opToApproximate->getDefinition()->approximate(approximateArgs,context);

        return finalApprox;
    }
    const std::string OperatorNode::toString() const
    {
        return op->toString(arguments);
    }
    const std::string OperatorNode::toLaTeX(const LaTeXSettings &settings) const
    {
        return op->toLaTeX(arguments,settings);
    }
    bool OperatorNode::sameOperator(const NodePtr other) const
    {
        auto sym = SoftCasting::toSymbol(other);
        return sym && getName() == sym->getName();
    }

}