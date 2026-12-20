#include "Not.hpp"
#include "And.hpp"
#include "Or.hpp"

#include "../../../include/NodeFactory.hpp"
namespace AST
{

BoolNodePtr AST::Not::simplify(BoolOpPtr opNode, const NodeContext &context) const
{
    return opNode;
}
BoolNodePtr Not::expand(BoolOpPtr opNode, const NodeContext &context) const
{
    return opNode;
}
BoolNodePtr Not::localCollapseStructure(BoolOpPtr opNode, const NodeContext &context) const
{
    const auto& arg = opNode->getArgument(0);

    // if the value is already known, negate it
    if(auto val = SoftCasting::toBoolean(arg))
        return NodeFactory::makeBoolean(!val->get());

    auto inner = SoftCasting::toOperator<NodeKind::Bool>(arg);
    if(!inner)
        return opNode;

    // check if inner is a negation, if it is, apply not(not(p)) === p
    if(inner->is<Not>())
        return inner->getArgument<NodeKind::Bool>(0);
    
    // De Morgan, not(p and q) === not p or not q
    if(inner->is<And>())
    {
        vector<BoolNodePtr> res;
        res.reserve(inner->getArguments<NodeKind::Bool>().size());

        for(const auto& arg:inner->getArguments<NodeKind::Bool>())
        {
            res.push_back(context.nodeFactory.makeOperator("not",{arg}));
        }
        return context.nodeFactory.makeOperator("or",res);
    }

    // De Morgan, not(p or q) === not p and not q
    if(inner->is<Or>())
    {
        vector<BoolNodePtr> res;
        res.reserve(inner->getArguments<NodeKind::Bool>().size());

        for(const auto& arg:inner->getArguments<NodeKind::Bool>())
        {
            res.push_back(context.nodeFactory.makeOperator("not",{arg}));
        }
        return context.nodeFactory.makeOperator("and",res);
    }

    return opNode;
}
InfFloat Not::approximate(const vector<InfFloat> &operands, const NodeContext &context) const
{
    if(operands[0] == 0)
        return 1;
    else if(operands[0] == 1)
        return 0;
    
    throw std::runtime_error("Invalid boolean approximation!");
}
std::string Not::toString(const ArgRange<NodeKind::Bool> &args) const
{
    if(auto op = SoftCasting::toOperator<NodeKind::Bool>(args[0]); op && op->getDefinition()->getPrecedence() <= getPrecedence())
        return "not(" + args[0]->toString() + ")";
    else
        return "not " + args[0]->toString();
}
std::string Not::toLaTeX(const ArgRange<NodeKind::Bool> &args, const LaTeXSettings &settings) const
{
    return "\\lnot \\left(" + args[0]->toLaTeX(settings) + "\\right)";
}
BoolOpPtr Not::buildInverseOf(BoolOpPtr opToInvert, const NodeContext &context) const
{
    return context.nodeFactory.makeOperator<NodeKind::Bool>("not", {opToInvert});
}
}