// Environment.hpp
#pragma once

#include "NodePointers.hpp"
#include "../Parsing/Parser.hpp"

#include <unordered_map>
#include <string>

namespace AST
{
template <NodeKind K>
struct Environment;

struct BaseEnvironment
{
    std::unordered_map<NodePtr, NodePtr> map;
    const NodeContext& context;

private:
    template <NodeKind K>
    friend struct Environment;
public:
    explicit BaseEnvironment(const vector<std::string>& tokens, const NodeContext& context, NodeKind K);
    explicit BaseEnvironment(const NodeContext& context) : context(context) {}

    NodePtr lookup(const NodePtr& node) const;
    NodePtr lookup(const std::string& str, NodeKind K) const;

    void validateAndSetMap(std::unordered_map<NodePtr, NodePtr>&& candidate);

    template <NodeKind K>
    void setMapTyped(const std::unordered_map<NodePtrOf<K>, NodePtrOf<K>>& inputs)
    {
        std::unordered_map<NodePtr, NodePtr> candidate;
        for (const auto& [lhs, rhs] : inputs)
        {
            auto [iterator, success] = candidate.emplace(lhs, rhs);
            if (!success)
            {
                throw std::runtime_error("Duplicate mapping detected! Target already assigned.");
            }
        }
        validateAndSetMap(std::move(candidate));
    }

    template <NodeKind K>
    void setStringMapTyped(const std::unordered_map<std::string, NodePtrOf<K>>& inputs)
    {
        std::unordered_map<NodePtr, NodePtr> candidate;
        for (const auto& [str, rhs] : inputs)
        {
            NodePtr parsed = BaseParser(str,K).buildAST(context);
            candidate.emplace(parsed, rhs);
        }
        validateAndSetMap(std::move(candidate));
    }
};

template <NodeKind K = NodeKind::Number>
struct Environment : public BaseEnvironment
{
    explicit Environment(const vector<std::string>& tokens, const NodeContext& context): BaseEnvironment(tokens, context, K) {}
    explicit Environment(const std::unordered_map<NodePtrOf<K>, NodePtrOf<K>>& mapping, const NodeContext& context): BaseEnvironment(context){setMapTyped(mapping);}
    explicit Environment(const std::unordered_map<std::string, NodePtrOf<K>>& mapping, const NodeContext& context): BaseEnvironment(context){setStringMapTyped(mapping);}

    explicit Environment(const NodeContext& context) : BaseEnvironment(context) {}

    NodePtrOf<K> operator[](const NodePtrOf<K>& node) const { return BaseEnvironment::lookup(node).get(); }
    NodePtrOf<K> lookup(const NodePtrOf<K>& node) const { return BaseEnvironment::lookup(node).get(); }
    NodePtrOf<K> lookup(const std::string& str) const { return BaseEnvironment::lookup(str, K).get(); }

    void setMap(const std::unordered_map<NodePtrOf<K>, NodePtrOf<K>>& mapping)
    {
        setMapTyped(mapping);
    }
};
} // namespace AST
