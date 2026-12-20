#include "Not.hpp"
#include "And.hpp"
#include "Or.hpp"

#include "../../../include/NodeFactory.hpp"

namespace AST
{
BoolNodePtr Or::simplify(BoolOpPtr opNode, const NodeContext &context) const
{
    vector<BoolNodePtr> trimmed;
    const auto& args = opNode->getArguments<NodeKind::Bool>();
    size_t i = args.size() - 1;
    trimmed.reserve(i+1);
    while (true)
    {
        bool isSuperset = false;
        for (size_t j = 0; j < i; j++)
        {
            if (args[i]->owns(args[j], true))
            {
                isSuperset = true;
                break;
            }
        }
        if (!isSuperset)
            trimmed.push_back(args[i]);
        if (i == 0)
            break;
        i--;
    }

    if (trimmed.size() < args.size())
    {
        if (trimmed.size() == 1)
            return trimmed[0];
        opNode = context.nodeFactory.getWithArguments<NodeKind::Bool>(opNode, trimmed);
    }

    // DNF -> CNF -> DNF bounce via De Morgan 
    static thread_local bool inBounce = false;
    if (!inBounce && trimmed.size() > 1)
    {
        inBounce = true;

        auto toMinDNF = [&](BoolNodePtr expr) -> BoolNodePtr {
            if (auto op = SoftCasting::toOperator<NodeKind::Bool>(expr))
                expr = OperatorNode::canonicalize(op, context);
            return expr;
        };

        auto neg1 = context.nodeFactory.makeOperator<NodeKind::Bool>("not", {opNode});
        auto minNegDNF = toMinDNF(neg1);

        auto neg2 = context.nodeFactory.makeOperator<NodeKind::Bool>("not", {minNegDNF});
        auto result = toMinDNF(neg2);

        inBounce = false;
        return result;
    }

    return opNode;
}

BoolNodePtr Or::expand(BoolOpPtr opNode, const NodeContext &context) const
{
    return opNode;
}

BoolNodePtr Or::localCollapseStructure(BoolOpPtr opNode, const NodeContext &context) const
{
    vector<BoolNodePtr> trimmed;

    const auto& args = opNode->getArguments<NodeKind::Bool>();
    for (size_t i = 0; i < args.size(); i++)
    {
        const auto& arg = args[i];
        auto boolArg = SoftCasting::toBoolean(arg);

        if (boolArg)
        {
            if (boolArg->get()) // p || T === T
                return NodeFactory::True();
            else
                continue; // skip since this is redundant information
        }

        // more similar must live closer to eachother because of the strict total order of unify()
        // this operation is sorted back heavy, so more complex arguments will be further ahead
        if (i < args.size() - 1)
        {
            if (auto nextOp = SoftCasting::toOperator<NodeKind::Bool>(args[i + 1]); nextOp && nextOp->is<Not>() && nextOp->getArgument(0) == arg)
                return NodeFactory::True(); // p or not p === T
            else if (args[i + 1] == args[i])
                continue; // p or p === p, will collect the last one in the chain
        }

        trimmed.push_back(arg); // this is valuable information
    }

    // now perform p or (not p and q) == p or q
    // only works if p is an atom
    for (size_t i = 0; i < trimmed.size(); i++)
    {
        const auto& p = trimmed[i];
        BoolNodePtr targetComplement = nullptr;
        if (SoftCasting::toVariable(p)) {
            targetComplement = context.nodeFactory.makeOperator<NodeKind::Bool>("not", {p});
        } else if (auto notOp = SoftCasting::toOperator<NodeKind::Bool>(p); notOp && notOp->is<Not>() && SoftCasting::toVariable(notOp->getArgument(0))) {
            targetComplement = notOp->getArgument<NodeKind::Bool>(0);
        } else {
            continue;
        }
        for (size_t j = 0; j < trimmed.size(); j++)
        {
            auto innerAnd = SoftCasting::toOperator<NodeKind::Bool>(trimmed[j]);
            if (!innerAnd || !innerAnd->is<And>()) { continue; }
            for (size_t k = 0; k < innerAnd->getArguments<NodeKind::Bool>().size(); k++)
            {
                if (innerAnd->getArgument(k) == targetComplement)
                {
                    trimmed[j] = innerAnd->remakeWithoutArgument(k, context).get();
                    break;
                }
            }
        }
    }

    if (trimmed.empty()) // F || F === F, if all were already known and none exited, this operator is resolvable
        return NodeFactory::False();
    else if (trimmed.size() == 1)
        return trimmed[0]; // collapse to child
    opNode = context.nodeFactory.getWithArguments<NodeKind::Bool>(opNode, trimmed);

    return opNode;
}

InfFloat Or::approximate(const vector<InfFloat> &operands, const NodeContext &context) const
{
    for (const InfFloat& arg : operands)
        if (arg == 1)
            return 1;
    return 0;
}

std::string Or::toString(const ArgRange<NodeKind::Bool> &args) const
{
    static auto wrap = [](NodePtr arg)
    {
        if (auto op = SoftCasting::toOperator<NodeKind::Bool>(arg); op && op->is<And>())
            return "(" + arg->toString() + ")";
        else
            return arg->toString();
    };

    std::string str = wrap(args[0]);

    for (size_t i = 1; i < args.size(); i++)
    {
        str += " or " + wrap(args[i]);
    }
    return str;
}

std::string Or::toLaTeX(const ArgRange<NodeKind::Bool> &args, const LaTeXSettings &settings) const
{
    static auto wrap = [](NodePtr arg, const LaTeXSettings& settings)
    {
        if (auto op = SoftCasting::toOperator<NodeKind::Bool>(arg); op && op->is<And>())
            return "\\left(" + arg->toLaTeX(settings) + "\\right)";
        else
            return arg->toLaTeX(settings);
    };

    std::string str = wrap(args[0], settings);
    for (size_t i = 1; i < args.size(); i++)
        str += " \\lor " + wrap(args[i], settings);
    return str;
}

}
