#include "BaseNode.hpp"
#include "../include/NodeFactory.hpp"
#include <set>
#include <algorithm>
#include <typeinfo>

namespace AST
{
    // perform a comparison of numbers directly
    // assume a and b are of the same nodekind
    static inline int concreteValueComp(NodePtr a, NodePtr b)
    {
        const auto& idA = typeid(a);
        if(idA == typeid(ScalarNodePtr))
        {
            auto a1 = SoftCasting::toNumber(a);
            auto a2 = SoftCasting::toNumber(b);

            return a1->compare(a2);
        }
        else if(idA == typeid(BoolNodePtr))
        {
            auto a1 = SoftCasting::toBoolean(a);
            auto a2 = SoftCasting::toBoolean(b);

            return a1->compare(a2);
        }
        else
            return a->toString().compare(b->toString()); // fallback to string comp
    }

    Node::PolynomialView Node::extractMetadata(ScalarNodePtr node)
    {
        auto one = NodeFactory::One();
        if (node->type() != NodeStructuralType::Operator)
            return {node, one, one}; // {base, degree, coeff}

        auto op = SoftCasting::toOperator(node);

        if (op->is<Exponentiate>())
        {
            if (auto exp = SoftCasting::toRawNumber(op->getArgument(1)))
                return {op->getArgument<NodeKind::Number>(0), exp, one};
            return {node, one, one};
        }

        if (op->is<Multiply>())
        {
            const auto& args = op->getArguments<NodeKind::Number>();
            if (args.empty())
                return {node, one, one};

            // peel off leading numeric coeff
            size_t startIdx = 0;
            NumberPtr coeff = one;
            if (auto num = SoftCasting::toRawNumber(args[0])) {
                coeff = num;
                startIdx = 1;
            }

            // if there was only a number, return it
            if (startIdx >= args.size())
                return {coeff, one, one};

            // if only one symbolic factor remains
            if (args.size() - startIdx == 1) {
                auto meta = extractMetadata(args[startIdx]);
                return {meta.node, meta.degree, coeff};
            }

            // multiple symbolic factors, get the heaviest one that is in the back
            auto tailMeta = extractMetadata(args.back());
            if (tailMeta.node->type() == NodeStructuralType::Variable || tailMeta.node->type() == NodeStructuralType::Operator) {
                return {tailMeta.node, tailMeta.degree, coeff};
            }

            return {node, one, coeff};
        }

        return {node, one, one};
    }

    int Node::nodeRank(NodePtr node)
    {
        // most common case
        if(auto op = SoftCasting::toOperator(node))
        {
            if(op->getDefinition()->isAtomic())
                return nodeRank(op->getArgument(0));
            return 3; 
        }

        if (node->type() == NodeStructuralType::ConcreteValue)
            return 0;
        else if (node->type() == NodeStructuralType::SymbolicConstant)
            return 1;
        else if(auto sym = SoftCasting::toSymbol(node); sym && sym->isConstant())
            return 1;
        else if (node->type() == NodeStructuralType::Variable)
            return 2;
        else
            return 9999; //fallback
    }

    static int compareRaw(NodePtr a, NodePtr b, bool reverseAlphabet)
    {
        if (a == b) return 0;

        int rankA = Node::nodeRank(a);
        int rankB = Node::nodeRank(b);
        if (rankA != rankB)
            return rankA - rankB;

        if (a->type() == NodeStructuralType::ConcreteValue && b->type() == NodeStructuralType::ConcreteValue)
            return concreteValueComp(a,b);
        
        auto opA = SoftCasting::toOperator(a);
        auto opB = SoftCasting::toOperator(b);

        // treat atomic operators as if they are their arguments but break ties by depth
        // for information on what constitutes atomic operators, see the header for isAtomic()
        static auto unwrapAtomic = [](NodePtr n) -> std::pair<NodePtr, int> {
            int depth = 0;
            while (auto op = SoftCasting::toOperator(n)) {
                if (!op->getDefinition()->isAtomic()) break;
                n = op->getArgument(0);
                depth++;
            }
            return {n, depth};
        };

        // unwrap A and B
        auto [coreA, atomicDepthA] = unwrapAtomic(a);
        auto [coreB, atomicDepthB] = unwrapAtomic(b);

        // if unwrapping actually did something,
        if (atomicDepthA > 0 || atomicDepthB > 0) {
            if (coreA != coreB) { // if the cores are different, compare them directly
                int coreComp = compareRaw(coreA, coreB, reverseAlphabet);
                if (coreComp != 0) return coreComp;
            }
            if (atomicDepthA != atomicDepthB) // if the cores are the same, compare depth, F(x) < F(F(x))
                return atomicDepthA - atomicDepthB;
        }
           
        if (opA && opB)
        {
            int comp = opA->getName().compare(opB->getName()) * (reverseAlphabet? -1:1);
            if (comp != 0) return comp;

            if(opA->getArguments().size() != opB->getArguments().size())
                return opA->getArguments().size() - opB->getArguments().size();

            size_t minSize = opA->getArguments().size();
            for (size_t i = 0; i < minSize; i++)
            {
                comp = Node::compare(opA->getArgument(i), opB->getArgument(i),reverseAlphabet);
                if (comp != 0) return comp;
            }
        }


        auto varA = SoftCasting::toVariable(a);
        auto varB = SoftCasting::toVariable(b);

        if (varA && varB)
            return a->asSymbol()->getName().compare(b->asSymbol()->getName()) * (reverseAlphabet? -1:1);
        else if(varA)
            return -1;
        else if(varB)
            return 1;
        
        return 0;
    }

    // returns a negative number if a<b, 0 if a=b, positive if a>b (In the structural sense, not nesecarily numerically)
    int Node::compare(ScalarNodePtr a, ScalarNodePtr b,bool reverseAlphabet)
    {
        if (a == b) return 0; // don't waste time

        auto polyA = extractMetadata(a);
        auto polyB = extractMetadata(b);

        int rankA = nodeRank(polyA.node);
        int rankB = nodeRank(polyB.node);

        if (rankA != rankB)
            return rankA - rankB;

        if (polyA.node->type() == NodeStructuralType::ConcreteValue)
        {
            int comp = SoftCasting::toNumber(polyA.node)->compare(SoftCasting::toNumber(polyB.node));
            if (comp != 0) return comp;

            comp = polyA.degree->compare(polyB.degree);
            if (comp != 0) return comp;

            comp = polyA.coeff->compare(polyB.coeff);
            if (comp != 0) return comp;

            return compareRaw(a, b, reverseAlphabet);
        }
        if (polyA.node->type() == NodeStructuralType::Variable || polyA.node->type() == NodeStructuralType::SymbolicConstant)
        {
            int comp = polyA.degree->compare(polyB.degree);
            if (comp != 0) return comp;

            comp = polyA.node->asSymbol()->getName().compare(polyB.node->asSymbol()->getName()) * (reverseAlphabet? -1:1);
            if (comp != 0) return comp;

            comp = polyA.coeff->compare(polyB.coeff);
            if (comp != 0) return comp;
            // tie breaker total ordering
            return compareRaw(a, b,reverseAlphabet);
        }

        // operator case, fallback to compareRaw
        int comp = compareRaw(polyA.node, polyB.node,reverseAlphabet);
        if (comp != 0) return comp;

        comp = polyA.degree->compare(polyB.degree);
        if (comp != 0) return comp;

        comp = polyA.coeff->compare(polyB.coeff);
        if (comp != 0) return comp;

        return compareRaw(a, b,reverseAlphabet);
    }

    int Node::compare(BoolNodePtr a, BoolNodePtr b, bool reverseAlphabet)
    {
        return compareRaw(a,b,reverseAlphabet);
    }

    size_t Node::nodeDepth(NodePtr a)
    {
        if (a->type() == NodeStructuralType::ConcreteValue || a->type() == NodeStructuralType::SymbolicConstant || a->type() == NodeStructuralType::Variable)
            return 1;

        auto op = SoftCasting::toOperator(a);
        if(!op)
            return 1;
        
        size_t depth = 1;

        for(const auto& arg:op->getArguments())
        {
            size_t argDepth = nodeDepth(arg);
            depth = std::max(argDepth,depth);
        }

        return depth + 1;
    }

    bool Node::moreComplexStructure(ScalarNodePtr a, ScalarNodePtr b)
    {
        if (a == b) return false;
        if (!a) return false;
        if (!b) return true;

        int rankA = Node::nodeRank(a);
        int rankB = Node::nodeRank(b);
        if (rankA != rankB)
            return rankA > rankB;

        auto opA = SoftCasting::toOperator(a);
        auto opB = SoftCasting::toOperator(b);

        if (opA && opB)
        {
            
            static auto isHeavyPower = [](OpPtr op) -> bool {
                if (op->is<Exponentiate>()) return false;
                auto expRat = SoftCasting::toRational(op->getArgument(1));
                return !expRat || !expRat->isInteger() || expRat->getNumerator() < 0;
            };
            bool heavyA = isHeavyPower(opA);
            bool heavyB = isHeavyPower(opB);
            if (heavyA != heavyB)
                return heavyA;

            int depthA = nodeDepth(opA);
            int depthB = nodeDepth(opB);
            if (depthA != depthB)
                return depthA > depthB;

            size_t sizeA = opA->getDescendantsAsSet<NodeKind::Number>().size();
            size_t sizeB = opB->getDescendantsAsSet<NodeKind::Number>().size();
            if (sizeA != sizeB)
                return sizeA > sizeB;

            const auto &argsA = opA->getArguments<NodeKind::Number>();
            const auto &argsB = opB->getArguments<NodeKind::Number>();
            size_t minArgs = std::min(argsA.size(), argsB.size());
            for (size_t i = 0; i < minArgs; ++i) {
                if (argsA[i] != argsB[i])
                    return moreComplexStructure(argsA[i], argsB[i]);
            }
            if (argsA.size() != argsB.size())
                return argsA.size() > argsB.size();
        }
        return canonicalMore(a,b);
    }

}