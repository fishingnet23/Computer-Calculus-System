#include "Not.hpp"
#include "And.hpp"
#include "Or.hpp"

#include "../../../include/NodeFactory.hpp"

namespace AST
{
BoolNodePtr And::simplify(BoolOpPtr opNode, const NodeContext &context) const
{
    vector<BoolNodePtr> trimmed;

    const auto& args = opNode->getArguments<NodeKind::Bool>();
    size_t i = args.size() - 1;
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

    if (trimmed.size() == 1)
        return trimmed[0];

    opNode = context.nodeFactory.getWithArguments<NodeKind::Bool>(opNode, trimmed);
    return opNode;
}

BoolNodePtr And::expand(BoolOpPtr opNode, const NodeContext &context) const
{
    vector<BoolNodePtr> nonOrs, ors;
    for (const auto& arg : opNode->getArguments<NodeKind::Bool>())
    {
        if (auto op = SoftCasting::toOperator<NodeKind::Bool>(arg); op && op->is<Or>())
            ors.push_back(arg);
        else
            nonOrs.push_back(arg);
    }

    if (ors.empty())
        return opNode;

    // fold all children together locally to make Add::expand fully commit
    while (ors.size() > 1)
    {
        auto orA = SoftCasting::toOperator<NodeKind::Bool>(ors[0]);
        auto orB = SoftCasting::toOperator<NodeKind::Bool>(ors[1]);

        vector<BoolNodePtr> prod;
        prod.reserve(orA->getArguments().size() * orB->getArguments().size());
        for (const auto& a : orA->getArguments<NodeKind::Bool>())
            for (const auto& b : orB->getArguments<NodeKind::Bool>())
                prod.push_back(context.nodeFactory.makeOperator<NodeKind::Bool>("and", {a, b}));

        BoolNodePtr merged = context.nodeFactory.makeOperator<NodeKind::Bool>("or", prod);
        if (auto mergedOp = SoftCasting::toOperator<NodeKind::Bool>(merged); mergedOp && mergedOp->is<Or>())
        {
            // prune inline without restarting the whole pass system
            const auto& mArgs = mergedOp->getArguments<NodeKind::Bool>();
            vector<BoolNodePtr> trimmed;
            for (size_t i = mArgs.size(); i-- > 0; )
            {
                bool sup = false;
                for (size_t j = 0; j < i; j++)
                    if (mArgs[i]->owns(mArgs[j], true)) { sup = true; break; }
                if (!sup) trimmed.push_back(mArgs[i]);
            }
            merged = trimmed.size() == 1 ? trimmed[0] : (BoolNodePtr)context.nodeFactory.getWithArguments<NodeKind::Bool>(mergedOp, trimmed);
        }

        ors.erase(ors.begin(), ors.begin() + 2);
        if (auto mBool = SoftCasting::toBoolean(merged); mBool && !mBool->get())
            return NodeFactory::False();
        if (auto mOp = SoftCasting::toOperator<NodeKind::Bool>(merged); mOp && mOp->is<Or>())
            ors.insert(ors.begin(), merged); // keep smallest at front
        else
            nonOrs.push_back(merged);
    }

    if (ors.empty())
        return nonOrs.size() == 1 ? nonOrs[0] : (BoolNodePtr)context.nodeFactory.makeOperator<NodeKind::Bool>("and", nonOrs);

    
    if (nonOrs.empty())
        return ors[0];

    // distribute remaining nonOr literals into the single surviving Or
    auto finalOr = SoftCasting::toOperator<NodeKind::Bool>(ors[0]);
    BoolNodePtr prefix = nonOrs.size() == 1 ? nonOrs[0] : (BoolNodePtr)context.nodeFactory.makeOperator<NodeKind::Bool>("and", nonOrs);

    vector<BoolNodePtr> finalTerms;
    finalTerms.reserve(finalOr->getArguments<NodeKind::Bool>().size());
    for (const auto& inner : finalOr->getArguments<NodeKind::Bool>())
        finalTerms.push_back(context.nodeFactory.makeOperator<NodeKind::Bool>("and", {prefix, inner}));

    return context.nodeFactory.makeOperator<NodeKind::Bool>("or", finalTerms);
}


BoolNodePtr And::localCollapseStructure(BoolOpPtr opNode, const NodeContext &context) const
{
    vector<BoolNodePtr> trimmed;

    const auto& args = opNode->getArguments<NodeKind::Bool>();
    for (size_t i = 0; i < args.size(); i++)
    {
        const auto& arg = args[i];
        auto boolArg = SoftCasting::toBoolean(arg);

        if (boolArg)
        {
            if (!boolArg->get()) // p && F === F
                return NodeFactory::False();
            else
                continue; // skip since this is redundant information
        }

        // Strict total order places p immediately before not p and duplicates adjacent
        if (i < args.size() - 1)
        {
            if (auto nextOp = SoftCasting::toOperator<NodeKind::Bool>(args[i + 1]); nextOp && nextOp->is<Not>() && nextOp->getArgument(0) == arg)
                return NodeFactory::False(); // p and not p === F
            else if (args[i + 1] == args[i])
                continue; // p and p === p
        }

        trimmed.push_back(arg);
    }

    // Dual of p or (not p and q) == p or q:
    // p and (not p or q) == p and q (works when p is a variable or negated variable)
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
            auto innerOr = SoftCasting::toOperator<NodeKind::Bool>(trimmed[j]);
            if (!innerOr || !innerOr->is<Or>()) { continue; }
            for (size_t k = 0; k < innerOr->getArguments().size(); k++)
            {
                if (innerOr->getArgument(k) == targetComplement)
                {
                    trimmed[j] = innerOr->remakeWithoutArgument(k, context).get();
                    break;
                }
            }
        }
    }

    if (trimmed.empty()) // T && T === T
        return NodeFactory::True();
    else if (trimmed.size() == 1)
        return trimmed[0];

    opNode = context.nodeFactory.getWithArguments<NodeKind::Bool>(opNode, trimmed);
    return opNode;
}

InfFloat And::approximate(const vector<InfFloat> &operands, const NodeContext &context) const
{
    for (const InfFloat& arg : operands)
        if (arg == 0)
            return 0;
    return 1;
}

std::string And::toString(const ArgRange<NodeKind::Bool> &args) const
{
    static auto wrap = [](NodePtr arg)
    {
        if (auto op = SoftCasting::toOperator<NodeKind::Bool>(arg); op && op->is<Or>())
            return "(" + arg->toString() + ")";
        else
            return arg->toString();
    };

    std::string str = wrap(args[0]);
    for (size_t i = 1; i < args.size(); i++)
        str += " and " + wrap(args[i]);
    return str;
}

std::string And::toLaTeX(const ArgRange<NodeKind::Bool> &args, const LaTeXSettings &settings) const
{

    static auto wrap = [](NodePtr arg, const LaTeXSettings& settings)
    {
        if(auto op = SoftCasting::toOperator<NodeKind::Bool>(arg); op && op->is<Or>())
            return "\\left(" + arg->toLaTeX(settings) + "\\right)";
        else
            return arg->toLaTeX(settings);
    };
    
    std::string str = wrap(args[0],settings);
    for(size_t i=1;i<args.size();i++)
        str += " \\land " +wrap(args[i],settings);
    return str;
}
}
