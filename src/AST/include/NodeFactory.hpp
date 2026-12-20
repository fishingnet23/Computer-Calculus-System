#pragma once
#include "Config.hpp"
#include "Operations.hpp"
#include "../Structure/Environment.hpp"
#include "../Structure/OperatorDefinitions.hpp"
#include <variant>
#include <vector>
#include <string>
#include <unordered_map>
#include <functional>
#include <memory_resource>
#include <type_traits>
#include <iostream>
#include <unordered_set>
#include <string_view>
#include <memory>
#include <new>
#include <stdexcept>

namespace AST
{

class NodeFactory
{
public:

    template <typename T>
    struct RegistryKey
    {
        NodeStructuralType type;
        std::size_t cached_hash;
        T value;
        NodeKind k = NodeKind::Any;
        // Registry keys outlive the caller's argument view, so they own the
        // erased pointer sequence rather than retaining a non-owning ArgRange.
        std::vector<NodePtr> arguments;

        // Operator constructor (enabled only for string_view)
        template <typename U = T, std::enable_if_t<std::is_same_v<U, std::string_view>, int> = 0>
        RegistryKey(std::string_view opName, const ArgRange<>& arguments)
            : type(NodeStructuralType::Operator), value(opName),
              arguments(arguments.begin(), arguments.end())
        {
            computeHash();
        }

        // Variable / Symbol constructor (only string_view)
        template <typename U = T, std::enable_if_t<std::is_same_v<U, std::string_view>, int> = 0>
        RegistryKey(NodeStructuralType nodeType, std::string_view val, const NodeKind& k)
            : type(nodeType), value(val), arguments({}), k(k)
        {
            computeHash();
        }

        // Number constructor (enabled only when T is std::reference_wrapper<const InfRational>)
        template <typename U = T, std::enable_if_t<std::is_same_v<U, std::reference_wrapper<const InfRational>>, int> = 0>
        RegistryKey(const InfRational& val)
            : type(NodeStructuralType::ConcreteValue), value(std::cref(val)), arguments({})
        {
            computeHash();
        }

    private:
        static const auto& unwrap(const T& v) {
            if constexpr (std::is_same_v<T, std::reference_wrapper<const InfRational>>) {
                return v.get();
            } else {
                return v;
            }
        }

        static std::size_t computeHash(const NodeStructuralType& type, const T& value,
                                       const std::vector<NodePtr>& arguments, const NodeKind& k) {
            using RawT = std::decay_t<decltype(unwrap(value))>;
            std::size_t h = std::hash<int>{}(static_cast<int>(type));
            if(k!=NodeKind::Any)
                h ^= std::hash<int>{}(static_cast<int>(k)); // shove in NodeKind

            h ^= std::hash<RawT>{}(unwrap(value)) + 0x9e3779b97f4a7c15 + (h << 6) + (h >> 2);

            for (const auto& arg : arguments)
                h ^= std::hash<NodePtr>{}(arg) + 0x9e3779b97f4a7c15 + (h << 6) + (h >> 2);
            return h;
        }

        void computeHash() {
            cached_hash = computeHash(type, value, arguments,k);
        }

    public:
        bool operator==(const RegistryKey& other) const {
            return cached_hash == other.cached_hash
                && type == other.type
                && k == other.k
                && unwrap(value) == unwrap(other.value)
                && arguments == other.arguments;
        }
    };

    template <typename T>
    struct RegistryHashFunction {
        std::size_t operator()(const RegistryKey<T>& key) const
        {
            return key.cached_hash;
        }
    };

    using NumberKey = RegistryKey<std::reference_wrapper<const InfRational>>;
    using NumberHash = RegistryHashFunction<std::reference_wrapper<const InfRational>>;

    struct Stats
    {
        uint64_t lookups = 0;
        uint64_t cacheHits = 0;
        uint64_t cacheMisses = 0;

        uint64_t nodeAllocations = 0;
        uint64_t bytesUsed = 0;
        uint64_t bytesInBuffer = 0;

        uint64_t stateChecks = 0;
        uint64_t stateHits = 0;
        uint64_t stateMisses = 0;
    };

private:
    Stats stats;

    std::vector<std::byte> buffer;
    std::pmr::monotonic_buffer_resource astArena;

    std::pmr::polymorphic_allocator<std::byte> alloc_{&astArena};

    std::pmr::unordered_set<OpPtr> unifiedOpMap;
    std::pmr::unordered_map<RegistryKey<std::string_view>, OpPtr, RegistryHashFunction<std::string_view>> opMap;
    std::pmr::unordered_map<RegistryKey<std::string_view>, SymbolPtr, RegistryHashFunction<std::string_view>> symbolMap;
    std::pmr::unordered_map<NumberKey, RationalPtr, NumberHash> numberMap;

    std::vector<std::function<void()>> destructors;

    template <typename T, typename... Args>
    T* createInArena(Args&&... args)
    {
        stats.nodeAllocations++;

        std::pmr::polymorphic_allocator<T> alloc{&astArena};
        T* mem = alloc.allocate(1);
        alloc.construct(mem, std::forward<Args>(args)...);

        if constexpr (!std::is_trivially_destructible_v<T>) {
            destructors.emplace_back([mem]() {
                mem->~T();
            });
        }

        stats.bytesUsed += sizeof(T);
        stats.bytesInBuffer = buffer.capacity();
        return mem;
    }

    void markUnified(OpPtr op);
    bool autoUnify = true;

    friend class OperatorNode;

public:
    NodeFactory(const NodeFactory&) = delete;
    ~NodeFactory() { clear(); }

    static const std::pmr::unordered_map<RegistryKey<std::string_view>, std::unique_ptr<Symbol>, RegistryHashFunction<std::string_view>>* getNamedConstants();
    static const std::pmr::unordered_map<NumberKey, std::unique_ptr<NumberNode>, NumberHash>* getNumericConstants();

    explicit NodeFactory(std::size_t bufferSize = 1024 * 1024) // 1 MiB
        : buffer(bufferSize),
          astArena(buffer.data(), buffer.size()),
          alloc_(&astArena),
          unifiedOpMap(&astArena),
          opMap(&astArena),
          symbolMap(&astArena),
          numberMap(&astArena)
    {}

    Stats getStats() { return stats; }

    std::stringstream& formatStats(std::stringstream& in) const;

    void clear()
    {
        using UnifiedOpMap = decltype(unifiedOpMap);
        using OpMap = decltype(opMap);
        using SymbolMap = decltype(symbolMap);
        using NumberMap = decltype(numberMap);

        unifiedOpMap.~UnifiedOpMap();
        opMap.~OpMap();
        symbolMap.~SymbolMap();
        numberMap.~NumberMap();

        for (auto it = destructors.rbegin(); it != destructors.rend(); ++it)
            (*it)();

        destructors.clear();

        astArena.release();

        new (&unifiedOpMap) decltype(unifiedOpMap)(&astArena);
        new (&opMap) decltype(opMap)(&astArena);
        new (&symbolMap) decltype(symbolMap)(&astArena);
        new (&numberMap) decltype(numberMap)(&astArena);
    }

    NodePtr copyFrom(NodeFactory& other, NodePtr originalRoot);

    void setAutoUnify(bool val) { autoUnify = val; }
    bool getAutoUnify() { return autoUnify; }

    static NodePtr getConstant(std::string_view key, const NodeKind& k)
    {
        RegistryKey<std::string_view> rKey(NodeStructuralType::SymbolicConstant, key,k);
        return getConstant(rKey);
    }

    static NumberPtr getConstant(const InfRational& key)
    {
        NumberKey rKey(key);
        return getConstant(rKey);
    }

    static NodePtr getConstant(const RegistryKey<std::string_view>& key)
    {
        auto constants = getNamedConstants();
        auto it = constants->find(key);
        if (it == constants->end())
            return nullptr;

        return it->second.get();
    }

    static NumberPtr getConstant(const NumberKey& key)
    {
        auto constants = getNumericConstants();
        auto it = constants->find(key);
        if (it == constants->end())
            return nullptr;

        return it->second.get();
    }

    // Unified entry points
    RationalPtr makeNumber(double val);
    RationalPtr makeNumber(const InfFloat& val);
    RationalPtr makeNumber(const InfRational& fraction);
    RationalPtr makeNumber(long long num, long long den);
    NumberPtr makeNumberFromLiteral(std::string_view literal);

    // doesn't handle operators, will treat the literal as one token (either a value type or a variable)
    NodePtr resolveNodeFromLiteral(std::string_view literal);

    static BoolPtr makeBoolean(bool val);

private:
    VarPtr _makeVariable(std::string_view name, const NodeKind& k);
    OpPtr makeOperator(std::string_view name, const ArgRange<>& children, bool assumeUnified, const NodeKind& K);

public:
    template <NodeKind K, typename std::enable_if<K != NodeKind::Any, int>::type = 0>
    VarPtrOf<K> makeVariable(std::string_view name) { return _makeVariable(name, K).get(); }
    VarPtr makeVariable(std::string_view name, const NodeKind& k) { return _makeVariable(name, k); }

    // Typed convenience: the one-kind form remains shorthand for K -> K.
    template <NodeKind D, NodeKind R = D,
              typename std::enable_if<D != NodeKind::Any, int>::type = 0>
    OpPtrOf<D, R> getWithArguments(const OpPtrOf<D, R>& op, const ArgRange<D>& children) {
        return makeOperator<D, R>(op->getName(), children);
    }

    OpPtr getWithArguments(const OpPtr& op, const ArgRange<>& children, const NodeKind& k) {
        return makeOperator(op->getName(), children, false, k);
    }

    // Runtime-erased entry point. ArgRange is already a view, so preserve it
    // directly rather than attempting to reconstruct it from a data pointer.
    OpPtr makeOperator(std::string_view name, const ArgRange<>& children, const NodeKind& k) {
        return makeOperator(name, children, false, k).get();
    }

    // The factory creates a runtime OperatorNode. Only expose a typed mapping
    // pointer after checking both mapping dimensions and every argument.
    template <NodeKind D, NodeKind R = D,
              typename std::enable_if<D != NodeKind::Any, int>::type = 0>
    OpPtrOf<D, R> makeOperator(std::string_view name, const ArgRange<D>& children) {
        for (NodePtr argument : children) {
            if (!argument)
                return nullptr;
            if (argument->getKind() != D)
                return nullptr;
        }

        OpPtr created = makeOperator(name, ArgRange<>(children), false, R);
        if (!created || !created->getDefinition())
            return nullptr;

        const BaseOpDefinition* definition = created->getDefinition();
        if (definition->getStructuralDomain() != D ||
            definition->getStructuralRange() != R)
            return nullptr;

        return OpPtrOf<D, R>{created.get()};
    }

    template <NodeKind D, NodeKind R = D,
              typename std::enable_if<D != NodeKind::Any, int>::type = 0>
    OpPtrOf<D, R> makeOperator(std::string_view name, const vector<NodePtrOf<D>>& children) {
        return makeOperator<D, R>(name, ArgRange<D>{children});
    }

    template <NodeKind D, NodeKind R = D,
              typename std::enable_if<D != NodeKind::Any, int>::type = 0>
    OpPtrOf<D, R> makeOperator(std::string_view name, std::initializer_list<NodePtrOf<D>> children) {
        return makeOperator<D, R>(name, ArgRange<D>{children});
    }

    NodePtr substitute(NodePtr treeRoot, const NodeContext& templateContext, const BaseEnvironment& replacementMap, const NodeKind& K);

    template <NodeKind K, typename std::enable_if<K != NodeKind::Any, int>::type = 0>
    NodePtrOf<K> substitute(NodePtrOf<K> treeRoot, const NodeContext& templateContext, const Environment<K>& replacementMap)
    {
        return substitute(treeRoot,templateContext,replacementMap,K).get();
    }
    bool isUnified(OpPtr op);
    // number constants
    static NumberPtr One() {
        static const NumberPtr one = getConstant(InfRational(1));
        return one;
    }
    static NumberPtr Zero() {
        static const NumberPtr zero = getConstant(InfRational(0));
        return zero;
    }
    static NumberPtr NegOne() {
        static const NumberPtr negOne = getConstant(InfRational(-1));
        return negOne;
    }
    // bool constants for comparison
    static BoolPtr False()
    {
        return SoftCasting::toBoolean(getConstant("F", NodeKind::Bool));
    }
    static BoolPtr True()
    {
        return SoftCasting::toBoolean(getConstant("T", NodeKind::Bool));
    }
    inline bool operator == (const NodeFactory& other) const noexcept { return this == &other; }
    inline bool operator != (const NodeFactory& other) const noexcept { return this != &other; }
    };

    class NodeContext
    {
    public:
        NodeFactory& nodeFactory;
        Config::FactoringSettings factoringSettings;
        NodeContext(NodeFactory& factory) : nodeFactory(factory) {}
    };
}