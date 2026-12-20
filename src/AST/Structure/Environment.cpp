#include "Environment.hpp"
#include "../include/NodeFactory.hpp"

#include <set>
#include <stdexcept>
#include <utility>

namespace AST
{

BaseEnvironment::BaseEnvironment(const vector<std::string>& tokens, const NodeContext& context, NodeKind K)
    : context(context)
{
    std::unordered_map<NodePtr, NodePtr> candidate;

    for (size_t i = 0; i + 1 < tokens.size(); i += 2)
    {
        NodePtr lhs = BaseParser(tokens[i],K).buildAST(context);
        NodePtr rhs = BaseParser(tokens[i + 1],K).buildAST(context);

        auto [iterator, success] = candidate.emplace(lhs, rhs);
        if (!success)
        {
            throw std::runtime_error("Duplicate mapping detected! Target already assigned.");
        }
    }

    if (tokens.size() % 2 == 1)
    {
        NodePtr lhs = BaseParser(tokens.back(),K).buildAST(context);

        auto [iterator, success] = candidate.emplace(lhs, NodeFactory::Zero());
        if (!success)
        {
            throw std::runtime_error("Duplicate mapping detected! Target already assigned.");
        }
    }

    validateAndSetMap(std::move(candidate));
}

NodePtr BaseEnvironment::lookup(const NodePtr& node) const
{
    auto it = map.find(node);
    return it != map.end() ? it->second : nullptr;
}

NodePtr BaseEnvironment::lookup(const std::string& str, NodeKind K) const
{
    NodePtr node = BaseParser(str,K).buildAST(context);
    return lookup(node);
}

void BaseEnvironment::validateAndSetMap(std::unordered_map<NodePtr, NodePtr>&& candidate)
{
    for (const auto& [lhs, rhs] : candidate)
    {
        if (!lhs || !lhs->isSubstitutable())
        {
            throw std::runtime_error("Invalid assignment target! Left-hand side must be substitutable.");
        }
    }

    std::set<NodePtr> visited;
    std::set<NodePtr> inProgress;

    auto hasInfiniteLoop = [&](auto& self, const NodePtr& currentVar) -> bool {
        if (!currentVar) return false;

        if (inProgress.count(currentVar)) return true;
        if (visited.count(currentVar)) return false;

        inProgress.insert(currentVar);

        auto it = candidate.find(currentVar);
        if (it != candidate.end())
        {
            const NodePtr& expression = it->second;

            for (const auto& [otherVar, _] : candidate)
            {
                if (currentVar == otherVar) continue;

                if (expression && expression->owns(otherVar))
                {
                    if (self(self, otherVar)) return true;
                }
            }
        }

        inProgress.erase(currentVar);
        visited.insert(currentVar);
        return false;
    };

    for (const auto& [var, _] : candidate)
    {
        if (hasInfiniteLoop(hasInfiniteLoop, var))
        {
            throw std::runtime_error("Infinite evaluation loop detected! Do better.");
        }
    }

    this->map = std::move(candidate);
}

} // namespace AST
