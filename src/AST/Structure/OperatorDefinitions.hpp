#pragma once

#include "Nodes.hpp"
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <iostream>

namespace AST {

enum class OpProperty {
    COMMUTATIVE,
    LEFT_ASSOCIATIVE,
    RIGHT_ASSOCIATIVE,
    TRUE_ASSOCIATIVE,
    FUNCTIONAL_MAPPING
};

namespace detail {

// Runtime argument validation returns a non-owning typed view. It never
// materializes a vector; narrowing from Any is explicit and checked.
template <NodeKind K>
std::optional<ArgRange<K>> tryGetTypedArguments(const ArgRange<NodeKind::Any>& args) {
    try {
        return ArgRange<K>::checked(args);
    } catch (const std::invalid_argument&) {
        return std::nullopt;
    }
}

template <NodeKind D, NodeKind R>
std::optional<OpPtrOf<D, R>> tryGetTypedOperator(OpPtrOf<NodeKind::Any> node) {
    if (Config::DEBUG_MODE) {
        std::cerr
            << "[TYPED BRIDGE ENTER]"
            << " Requested Domain: " << NodeKindHelper::toString(D)
            << " Requested Range: " << NodeKindHelper::toString(R)
            << " Actual Node Kind: "
            << (node ? NodeKindHelper::toString(node->getKind()) : "NULL")
            << std::endl;
    }
    if (!node || !node->getDefinition())
        return std::nullopt;

    // Keep the forwarding through OperatorNode: BaseOpDefinition may be
    // incomplete at some template declaration sites.
    if (node->getStructuralDomain() != D) {
        if (Config::DEBUG_MODE) {
            std::cerr << "Typed operator bridge rejected '" << node->getName()
                      << "': domain mismatch (expected "
                      << NodeKindHelper::toString(D) << ", got "
                      << NodeKindHelper::toString(node->getStructuralDomain()) << ").\n";
        }
        return std::nullopt;
    }

    if (node->getStructuralRange() != R) {
        if (Config::DEBUG_MODE) {
            std::cerr << "Typed operator bridge rejected '" << node->getName()
                      << "': range mismatch (expected "
                      << NodeKindHelper::toString(R) << ", got "
                      << NodeKindHelper::toString(node->getStructuralRange()) << ").\n";
        }
        return std::nullopt;
    }

    auto arguments = tryGetTypedArguments<D>(ArgRange<NodeKind::Any>{node->getArguments()});
    if (!arguments) {
        if (Config::DEBUG_MODE) {
            std::cerr << "Typed operator bridge rejected '" << node->getName()
                      << "': one or more arguments are null or do not match domain "
                      << NodeKindHelper::toString(D) << ".\n";
        }
        return std::nullopt;
    }

    if (Config::DEBUG_MODE) {
        std::cerr << "[TYPED BRIDGE SUCCESS]" << std::endl;
    }
    return OpPtrOf<D, R>{node.get()};
}

} // namespace detail

class BaseMappingRule {
protected:
    vector<OpProperty> properties;

public:
    virtual ~BaseMappingRule() = default;

    enum class Format {
        NONE = -1,
        INFIX = 0,
        PREFIX = 1,
        POSTFIX = 2,
        EXPLICIT_FUNCTION = 3
    };

    enum class SortingFormat {
        ASCEND,
        DESCEND,
        LEX_PRESERVING_DESCEND
    };

    BaseMappingRule() = default;
    BaseMappingRule(const vector<OpProperty>& properties) : properties(properties) {}
    BaseMappingRule(const BaseMappingRule& other) : properties(other.properties) {}

    bool hasProperty(const OpProperty& property) const;
    void addProperty(const OpProperty& property);
    void removeProperty(const OpProperty& property);

    virtual std::string toString(const ArgRange<NodeKind::Any>& args) const = 0;
    virtual std::string toLaTeX(const ArgRange<NodeKind::Any>& args,
                                const LaTeXSettings& settings) const;

    virtual std::string_view getName() const = 0;
    virtual Format getFormat() const = 0;
    virtual size_t getPrecedence() const = 0;
    virtual size_t getCanonArgumentCount() const = 0;
    virtual std::string_view getRuleType() const = 0;
    virtual SortingFormat getSortingFormat() const { return SortingFormat::ASCEND; }

    virtual NodeKind getStructuralDomain() const { return NodeKind::Any; }
    virtual NodeKind getStructuralRange() const { return NodeKind::Any; }
};

template <NodeKind D = NodeKind::Unspecified, NodeKind R = D>
class MappingRule : public BaseMappingRule {
    static_assert(D != NodeKind::Unspecified, "MappingRule must specify a valid Domain!");
    static_assert(D != NodeKind::Any, "Use an erased BaseMappingRule for an Any domain");
    static_assert(R != NodeKind::Unspecified, "MappingRule must specify a valid Range!");

public:
    static constexpr NodeKind Domain = D;
    static constexpr NodeKind Range = R;

    using BaseMappingRule::BaseMappingRule;
    using BaseMappingRule::toString;
    using BaseMappingRule::toLaTeX;

    virtual std::string toString(const ArgRange<D>& args) const = 0;
    virtual std::string toLaTeX(const ArgRange<D>& args,
                                const LaTeXSettings& settings) const {
        return BaseMappingRule::toLaTeX(ArgRange<NodeKind::Any>{args}, settings);
    }

    std::string toString(const ArgRange<NodeKind::Any>& args) const final {
        auto typed = detail::tryGetTypedArguments<D>(args);
        if (!typed)
            throw std::invalid_argument("MappingRule received arguments outside its declared domain");
        return toString(*typed);
    }

    std::string toLaTeX(const ArgRange<NodeKind::Any>& args,
                        const LaTeXSettings& settings) const final {
        auto typed = detail::tryGetTypedArguments<D>(args);
        if (!typed)
            throw std::invalid_argument("MappingRule received arguments outside its declared domain");
        return toLaTeX(*typed, settings);
    }

    NodeKind getStructuralDomain() const override { return D; }
    NodeKind getStructuralRange() const override { return R; }
};

// An erased-domain rule implements the BaseMappingRule interface directly.
template <NodeKind R>
class MappingRule<NodeKind::Any, R> : public BaseMappingRule {
public:
    using BaseMappingRule::BaseMappingRule;
    NodeKind getStructuralRange() const override { return R; }
};

struct SubstitutionRule {
    NodePtr prerequisteTemplate;
    NodePtr newStructure;
};

class BaseOpDefinition : public BaseMappingRule {
public:
    using BaseMappingRule::BaseMappingRule;
    virtual ~BaseOpDefinition() = default;

    virtual std::shared_ptr<BaseOpDefinition> cloneBase() const = 0;

    virtual NodePtrOf<NodeKind::Any> simplify(OpPtrOf<NodeKind::Any> opNode,
                                               const NodeContext& context) const = 0;
    virtual NodePtrOf<NodeKind::Any> expand(OpPtrOf<NodeKind::Any> opNode,
                                             const NodeContext& context) const = 0;
    virtual NodePtrOf<NodeKind::Any> localCollapseStructure(OpPtrOf<NodeKind::Any> opNode,
                                                              const NodeContext& context) const = 0;

    NodePtrOf<NodeKind::Any> factorize(OpPtrOf<NodeKind::Any> opNode,
                                        const NodeContext& context) const {
        return factorize(opNode, context, Config::FactoringSettings());
    }

    virtual NodePtrOf<NodeKind::Any> factorize(OpPtrOf<NodeKind::Any> opNode,
                                                const NodeContext& context,
                                                Config::FactoringSettings settings) const {
        return opNode;
    }

    virtual InfFloat approximate(const vector<InfFloat>& operands,
                                 const NodeContext& context) const = 0;

    virtual OpPtrOf<NodeKind::Any> buildInverseOf(OpPtrOf<NodeKind::Any> opToInvert,
                                                   const NodeContext& context) const {
        return nullptr;
    }

    template <NodeKind D, NodeKind R = D>
    OpPtrOf<R,D> buildInverseOf(OpPtrOf<D,R> opToInvert,
                                                   const NodeContext& context) const {
        return nullptr;
    }

    std::string_view getRuleType() const override { return "Operator"; }
    virtual bool isAtomic() const { return false; }
};

template <NodeKind D, NodeKind R>
class OpDefinition : public BaseOpDefinition {
    static_assert(D != NodeKind::Unspecified, "OpDefinition must specify a valid Domain!");
    static_assert(D != NodeKind::Any, "Use a BaseOpDefinition for an 'Any' domain");
    static_assert(R != NodeKind::Unspecified, "OpDefinition must specify a valid Range!");

public:
    using BaseOpDefinition::BaseOpDefinition;

    virtual std::shared_ptr<OpDefinition<D, R>> clone() const = 0;
    std::shared_ptr<BaseOpDefinition> cloneBase() const final { return clone(); }

    virtual std::string toString(const ArgRange<D>& args) const = 0;
    virtual std::string toLaTeX(const ArgRange<D>& args,
                                const LaTeXSettings& settings) const {
        return BaseMappingRule::toLaTeX(ArgRange<NodeKind::Any>{args}, settings);
    }

    virtual NodePtrOf<R> simplify(OpPtrOf<D, R> opNode,
                                  const NodeContext& context) const = 0;
    virtual NodePtrOf<R> expand(OpPtrOf<D, R> opNode,
                                const NodeContext& context) const = 0;
    virtual NodePtrOf<R> localCollapseStructure(OpPtrOf<D, R> opNode,
                                                 const NodeContext& context) const = 0;

    NodePtrOf<R> factorize(OpPtrOf<D, R> opNode, const NodeContext& context) const {
        return factorize(opNode, context, Config::FactoringSettings());
    }

    virtual NodePtrOf<R> factorize(OpPtrOf<D, R> opNode,
                                   const NodeContext& context,
                                   Config::FactoringSettings settings) const {
        return opNode;
    }

    virtual OpPtrOf<R, D> buildInverseOf(OpPtrOf<D, R> opToInvert,
                                          const NodeContext& context) const {
        return nullptr;
    }

    // These are the explicit runtime-to-static bridges. A typed operator pointer
    // is produced only after its definition and every argument have been checked.
    NodePtrOf<NodeKind::Any> simplify(OpPtrOf<NodeKind::Any> node,
                                      const NodeContext& context) const override final {
        auto typed = detail::tryGetTypedOperator<D, R>(node);
        if (!typed)
            return nullptr;
        auto result = simplify(*typed, context);
        return NodePtrOf<NodeKind::Any>{result.get()};
    }

    NodePtrOf<NodeKind::Any> expand(OpPtrOf<NodeKind::Any> node,
                                    const NodeContext& context) const override final {
        auto typed = detail::tryGetTypedOperator<D, R>(node);
        if (!typed)
            return nullptr;
        auto result = expand(*typed, context);
        return NodePtrOf<NodeKind::Any>{result.get()};
    }

    NodePtrOf<NodeKind::Any> localCollapseStructure(OpPtrOf<NodeKind::Any> node,
                                                     const NodeContext& context) const override final {
        auto typed = detail::tryGetTypedOperator<D, R>(node);
        if (!typed)
            return nullptr;
        auto result = localCollapseStructure(*typed, context);
        return NodePtrOf<NodeKind::Any>{result.get()};
    }

    NodePtrOf<NodeKind::Any> factorize(OpPtrOf<NodeKind::Any> node,
                                       const NodeContext& context,
                                       Config::FactoringSettings settings) const override final {
        auto typed = detail::tryGetTypedOperator<D, R>(node);
        if (!typed)
            return node;
        return NodePtrOf<NodeKind::Any>{factorize(*typed, context, settings).get()};
    }

    OpPtrOf<NodeKind::Any> buildInverseOf(OpPtrOf<NodeKind::Any> node,
                                           const NodeContext& context) const override final {
        auto typed = detail::tryGetTypedOperator<D, R>(node);
        if (!typed)
            return nullptr;
        auto result = buildInverseOf(*typed, context);
        return OpPtrOf<NodeKind::Any>{result.get()};
    }

    static vector<NodePtrOf<D>> reduceToSymbols(const OpPtrOf<D, R>& op) {
        vector<NodePtrOf<D>> symbols;
        if (!op || !op->getDefinition() ||
            op->getDefinition()->getStructuralDomain() != D ||
            op->getDefinition()->getStructuralRange() != R)
            return symbols;

        auto typed = detail::tryGetTypedArguments<D>(ArgRange<NodeKind::Any>{op->getArguments()});
        if (!typed)
            return symbols;

        for (NodePtrOf<D> argument : *typed)
            if (SoftCasting::toSymbol(argument))
                symbols.push_back(argument);
        return symbols;
    }

    std::string toString(const ArgRange<NodeKind::Any>& args) const final {
        auto typed = detail::tryGetTypedArguments<D>(args);
        if (!typed)
            throw std::invalid_argument("OpDefinition received arguments outside its declared domain");
        return toString(*typed);
    }

    std::string toLaTeX(const ArgRange<NodeKind::Any>& args,
                        const LaTeXSettings& settings) const final {
        auto typed = detail::tryGetTypedArguments<D>(args);
        if (!typed)
            throw std::invalid_argument("OpDefinition received arguments outside its declared domain");
        return toLaTeX(*typed, settings);
    }

    NodeKind getStructuralDomain() const override { return D; }
    NodeKind getStructuralRange() const override { return R; }
};

// Fully erased definitions use the runtime BaseOpDefinition contract directly.
template <>
class OpDefinition<NodeKind::Any, NodeKind::Any> : public BaseOpDefinition {
public:
    using BaseOpDefinition::BaseOpDefinition;

    virtual std::shared_ptr<OpDefinition<NodeKind::Any, NodeKind::Any>> clone() const = 0;
    std::shared_ptr<BaseOpDefinition> cloneBase() const final { return clone(); }

    static vector<NodePtrOf<NodeKind::Any>> reduceToSymbols(
        const OpPtrOf<NodeKind::Any>& op);
};

class BaseSyntaxFluff : public BaseMappingRule {
public:
    using BaseMappingRule::BaseMappingRule;
    virtual ~BaseSyntaxFluff() = default;

    virtual OpPtrOf<NodeKind::Any> clean(const ArgRange<NodeKind::Any>& args,
                                         NodeFactory& factory) const = 0;
    std::string_view getRuleType() const override { return "Fluff"; }
};

template <NodeKind D = NodeKind::Unspecified, NodeKind R = D>
class SyntaxFluff : public BaseSyntaxFluff {
    static_assert(D != NodeKind::Unspecified, "SyntaxFluff must specify a valid Domain!");
    static_assert(D != NodeKind::Any, "Use an erased BaseSyntaxFluff for an Any domain");
    static_assert(R != NodeKind::Unspecified, "SyntaxFluff must specify a valid Range!");

public:
    using BaseSyntaxFluff::BaseSyntaxFluff;

    virtual std::string toString(const ArgRange<D>& args) const = 0;
    virtual std::string toLaTeX(const ArgRange<D>& args,
                                const LaTeXSettings& settings) const {
        return BaseMappingRule::toLaTeX(ArgRange<NodeKind::Any>{args}, settings);
    }
    virtual OpPtrOf<D, R> clean(const ArgRange<D>& args, NodeFactory& factory) const = 0;

    std::string toString(const ArgRange<NodeKind::Any>& args) const final {
        auto typed = detail::tryGetTypedArguments<D>(args);
        if (!typed)
            throw std::invalid_argument("SyntaxFluff received arguments outside its declared domain");
        return toString(*typed);
    }

    std::string toLaTeX(const ArgRange<NodeKind::Any>& args,
                        const LaTeXSettings& settings) const final {
        auto typed = detail::tryGetTypedArguments<D>(args);
        if (!typed)
            throw std::invalid_argument("SyntaxFluff received arguments outside its declared domain");
        return toLaTeX(*typed, settings);
    }

    OpPtrOf<NodeKind::Any> clean(const ArgRange<NodeKind::Any>& args,
                                  NodeFactory& factory) const final {
        auto typed = detail::tryGetTypedArguments<D>(args);
        if (!typed)
            return nullptr;
        return OpPtrOf<NodeKind::Any>{clean(*typed, factory).get()};
    }

    NodeKind getStructuralDomain() const override { return D; }
    NodeKind getStructuralRange() const override { return R; }
};

template <>
class SyntaxFluff<NodeKind::Any, NodeKind::Any> : public BaseSyntaxFluff {
public:
    using BaseSyntaxFluff::BaseSyntaxFluff;
};

template <typename OpT>
inline bool OperatorNode::is() const noexcept {
    return typeid(*op) == typeid(OpT);
}

class SymbolDataAccumulator {
public:
    struct SymbolData {
        ScalarSymbolPtr originalNode;
        InfRational coeff = 0;
        InfRational degree = 0;
    };

private:
    std::map<std::string, SymbolData> map;
    InfRational constant = 0;

public:
    SymbolDataAccumulator() = default;

    SymbolData* getSymbol(const std::string& symbolName);
    const SymbolData* getSymbol(const std::string& symbolName) const;
    void insertOrAccumulate(const std::string& symbolName, ScalarSymbolPtr node,
                            std::function<void(InfRational&, InfRational&)> transformation,
                            InfRational originalCoeff, InfRational originalExp);
    void set(const std::string& symbolName, InfRational coeff, InfRational degree);
    const std::map<std::string, SymbolData>& get() const { return map; }
    InfRational getConstant() const { return constant; }
    InfRational& getConstantRef() { return constant; }
    void setConstant(InfRational value) { constant = value; }
};

} // namespace AST
