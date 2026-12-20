#pragma once
#include "NodePointers.hpp"
#include "NumberNodes.hpp"
#include "BooleanNode.hpp"
#include "OperatorNode.hpp"


namespace AST
{

class SoftCasting
{
public:
    template <NodeKind K>
    static SymbolPtrOf<K> toSymbol(NodePtrOf<K> node)
    {
        if (!node) return nullptr;
        return node->asSymbol();
    }

    // Purposefully fails if the node is a SymbolicConstant
    static NumberPtr toRawNumber(NodePtr node)
    {
        if (!node) return nullptr;
        if (node->asSymbol()) return nullptr; // No SymbolicConstant nodes!
        return toNumber(node);
    }
    template <NodeKind K>
    static NumberPtr toNumber(NodePtrOf<K> node)
    {
        if (!node) return nullptr;
        return node->asNumber();
    }
    template <NodeKind K>
    static RationalPtr toRational(NodePtrOf<K> node)
    {
        if (!node) return nullptr;
        return toRational(toNumber(node));
    }

    static RationalPtr toRational(NumberPtr node)
    {
        if (!node) return nullptr;
        return node->asRational();
    }

    template <NodeKind K>
    static VarPtrOf<K> toVariable(SymbolPtrOf<K> node)
    {
        if (!node) return nullptr;
        return node->asVariable();
    }

    template <NodeKind K>
    static VarPtrOf<K> toVariable(NodePtrOf<K> node)
    {
        return toVariable(toSymbol(node));
    }

    template <NodeKind D, NodeKind R = D>
    static OpPtrOf<D, R> toOperator(SymbolPtrOf<R> node)
    {
        if (!node)
            return nullptr;

        const auto* op = node->asOperator();
        if (!op)
            return nullptr;

        const auto* definition = op->getDefinition();

        const auto actualDomain = definition->getStructuralDomain();
        const auto actualRange = definition->getStructuralRange();

        if (D != NodeKind::Any && actualDomain != D)
            return nullptr;

        if (R != NodeKind::Any && actualRange != R)
            return nullptr;

        return op;
    }

    template <NodeKind D = NodeKind::Any, NodeKind R = D>
    static OpPtrOf<D,R> toOperator(NodePtrOf<R> node)
    {
        return toOperator<D,R>(toSymbol(node));
    }

    template <NodeKind R>
    static OpPtrOf<NodeKind::Any, R>
    toOperator(SymbolPtrOf<R> node)
    {
        if (!node)
            return nullptr;

        const auto* op = node->asOperator();
        if (!op)
            return nullptr;

        const auto* definition = op->getDefinition();
        if (!definition)
            return nullptr;

        if (definition->getStructuralRange() != R)
            return nullptr;

        return OpPtrOf<NodeKind::Any, R>{op};
    }

    // Explicit typed access: both dimensions are checked.
    template <NodeKind D, NodeKind R>
    static OpPtrOf<D, R>
    toOperatorTyped(SymbolPtrOf<R> node)
    {
        if (!node)
            return nullptr;

        const auto* op = node->asOperator();
        if (!op)
            return nullptr;

        const auto* definition = op->getDefinition();
        if (!definition)
            return nullptr;

        if (definition->getStructuralDomain() != D ||
            definition->getStructuralRange() != R)
            return nullptr;

        return OpPtrOf<D, R>{op};
    }


    template <NodeKind K>
    static BoolPtr toBoolean(NodePtrOf<K> node)
    {
        return node->asBool();
    }
};

};