#pragma once
#include "../include/Config.hpp"
#include <string>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <type_traits>

namespace AST
{

class Node;
class NumberNode;
class RationalNode;
class SymbolicConstant;
class BooleanNode;
class Symbol;
class VariableNode;
class OperatorNode;

//NodeKind
enum class NodeKind : uint8_t {
    Unspecified,
    Any,
    Number,
    Bool,
};

struct NodeKindHelper
{
    static std::string toString(const NodeKind& k)
    {
        switch (k)
        {
        case NodeKind::Any:         return "Any";
        case NodeKind::Number:      return "Number";
        case NodeKind::Bool:        return "Bool";
        case NodeKind::Unspecified: return "Unspecified";
        default:                    return "Unknown";
        }
    }
};

class BaseOpDefinition;
template <NodeKind D = NodeKind::Unspecified, NodeKind R = D>
class OpDefinition;

template <typename PtrT, NodeKind K = NodeKind::Any>
struct TypedPtr {
    static_assert(std::is_pointer_v<PtrT>, "TypedPtr requires a raw pointer type");
    static constexpr NodeKind Kind = K;

    PtrT ptr = nullptr;

    constexpr TypedPtr() noexcept = default;
    constexpr TypedPtr(std::nullptr_t) noexcept : ptr(nullptr) {}
    constexpr TypedPtr& operator=(std::nullptr_t) noexcept { ptr = nullptr; return *this; }

    // construct from raw pointer
    template <typename RawPtrT,
              std::enable_if_t<std::is_pointer_v<RawPtrT> && std::is_convertible_v<RawPtrT, PtrT>, int> = 0>
    constexpr TypedPtr(RawPtrT p) noexcept : ptr(p) {}

    // derrived to base pointer conversion within the same NodeKind
    template <typename OtherPtrT,
              std::enable_if_t<!std::is_same_v<PtrT, OtherPtrT> &&
                               std::is_pointer_v<OtherPtrT> &&
                               std::is_convertible_v<OtherPtrT, PtrT>, int> = 0>
    constexpr TypedPtr(const TypedPtr<OtherPtrT, K>& other) noexcept : ptr(other.ptr) {}

    // implicit upcast from any specific NodeKind to NodeKind::Any
    template <typename OtherPtrT, NodeKind OtherK,
              NodeKind CurK = K,
              std::enable_if_t<CurK == NodeKind::Any &&
                               OtherK != NodeKind::Any &&
                               std::is_pointer_v<OtherPtrT> &&
                               std::is_convertible_v<OtherPtrT, PtrT>, int> = 0>
    constexpr TypedPtr(const TypedPtr<OtherPtrT, OtherK>& other) noexcept : ptr(other.ptr) {}

    // accessors
    constexpr PtrT get() const noexcept { return ptr; }
    constexpr PtrT operator->() const noexcept { return ptr; }
    constexpr auto& operator*() const noexcept { return *ptr; }
    constexpr explicit operator bool() const noexcept { return ptr != nullptr; }

    // same type comparisons
    constexpr bool operator==(const TypedPtr& other) const noexcept { return ptr == other.ptr; }
    constexpr bool operator!=(const TypedPtr& other) const noexcept { return ptr != other.ptr; }
    constexpr bool operator<(const TypedPtr& other) const noexcept { return ptr < other.ptr; }
};

// Domain and range aware pointer
template <typename PtrT, NodeKind Domain = NodeKind::Any, NodeKind Range = Domain>
struct MappingPtr : public TypedPtr<PtrT, Range> {
    static constexpr NodeKind DomainKind = Domain;
    static constexpr NodeKind RangeKind  = Range;

    using Base = TypedPtr<PtrT, Range>;
    using Base::Base;
    using Base::operator=;

    // A mapping may be generalized independently in either dimension.
    // A concrete dimension can never be narrowed implicitly from Any.
    template <typename OtherPtrT, NodeKind OtherD, NodeKind OtherR,
              std::enable_if_t<
                  std::is_pointer_v<OtherPtrT> &&
                  std::is_convertible_v<OtherPtrT, PtrT> &&
                  (Domain == NodeKind::Any || Domain == OtherD) &&
                  (Range == NodeKind::Any || Range == OtherR), int> = 0>
    constexpr MappingPtr(const MappingPtr<OtherPtrT, OtherD, OtherR>& other) noexcept
        : Base(other.get()) {}
};

template <typename PtrA, NodeKind KA, typename PtrB, NodeKind KB>
constexpr bool operator==(const TypedPtr<PtrA, KA>& a, const TypedPtr<PtrB, KB>& b) noexcept { return a.ptr == b.ptr; }

template <typename PtrA, NodeKind KA, typename PtrB, NodeKind KB>
constexpr bool operator!=(const TypedPtr<PtrA, KA>& a, const TypedPtr<PtrB, KB>& b) noexcept { return a.ptr != b.ptr; }

template <typename PtrT, NodeKind K>
constexpr bool operator==(const TypedPtr<PtrT, K>& a, std::nullptr_t) noexcept { return a.ptr == nullptr; }

template <typename PtrT, NodeKind K>
constexpr bool operator==(std::nullptr_t, const TypedPtr<PtrT, K>& b) noexcept { return nullptr == b.ptr; }

template <typename PtrT, NodeKind K>
constexpr bool operator!=(const TypedPtr<PtrT, K>& a, std::nullptr_t) noexcept { return a.ptr != nullptr; }

template <typename PtrT, NodeKind K>
constexpr bool operator!=(std::nullptr_t, const TypedPtr<PtrT, K>& b) noexcept { return nullptr != b.ptr; }

template <NodeKind K> using NodePtrOf   = TypedPtr<const Node*, K>;
template <NodeKind K> using SymbolPtrOf = TypedPtr<const Symbol*, K>;
template <NodeKind K> using VarPtrOf    = TypedPtr<const VariableNode*, K>;
template <NodeKind D, NodeKind R = D> using OpPtrOf = MappingPtr<const OperatorNode*, D, R>;

using NodePtr   = NodePtrOf<NodeKind::Any>;
using SymbolPtr = SymbolPtrOf<NodeKind::Any>;
using VarPtr    = VarPtrOf<NodeKind::Any>;
using OpPtr     = OpPtrOf<NodeKind::Any>;

using NumberPtr   = TypedPtr<const NumberNode*, NodeKind::Number>;
using RationalPtr = TypedPtr<const RationalNode*, NodeKind::Number>;
using BoolPtr     = TypedPtr<const BooleanNode*, NodeKind::Bool>;

using ScalarNodePtr   = NodePtrOf<NodeKind::Number>;
using ScalarSymbolPtr = SymbolPtrOf<NodeKind::Number>;
using ScalarOpPtr     = OpPtrOf<NodeKind::Number>;
using ScalarVarPtr    = VarPtrOf<NodeKind::Number>;

using BoolNodePtr   = NodePtrOf<NodeKind::Bool>;
using BoolSymbolPtr = SymbolPtrOf<NodeKind::Bool>;
using BoolOpPtr     = OpPtrOf<NodeKind::Bool>;
using BoolVarPtr    = VarPtrOf<NodeKind::Bool>;

// Concrete node kinds implicitly widen to Any. Operator mappings widen each
// dimension independently, without permitting an implicit narrowing.
static_assert(std::is_convertible_v<ScalarNodePtr, NodePtr>);
static_assert(std::is_convertible_v<BoolNodePtr, NodePtr>);
static_assert(std::is_convertible_v<OpPtrOf<NodeKind::Number, NodeKind::Bool>,
                                     OpPtrOf<NodeKind::Any, NodeKind::Bool>>);
static_assert(std::is_convertible_v<OpPtrOf<NodeKind::Number, NodeKind::Bool>,
                                     OpPtrOf<NodeKind::Number, NodeKind::Any>>);
static_assert(std::is_convertible_v<OpPtrOf<NodeKind::Number, NodeKind::Bool>,
                                     OpPtrOf<NodeKind::Any, NodeKind::Any>>);
static_assert(!std::is_convertible_v<OpPtrOf<NodeKind::Number, NodeKind::Bool>,
                                      OpPtrOf<NodeKind::Bool, NodeKind::Bool>>);
static_assert(!std::is_convertible_v<OpPtrOf<NodeKind::Number, NodeKind::Bool>,
                                      OpPtrOf<NodeKind::Number, NodeKind::Number>>);

class NodeFactory;
class NodeContext;

} // namespace AST

namespace std {
template <typename PtrT, AST::NodeKind K>
struct hash<AST::TypedPtr<PtrT, K>> {
    size_t operator()(const AST::TypedPtr<PtrT, K>& p) const noexcept {
        return std::hash<PtrT>{}(p.get());
    }
};

template <typename PtrT, AST::NodeKind Domain, AST::NodeKind Range>
struct hash<AST::MappingPtr<PtrT, Domain, Range>> {
    size_t operator()(const AST::MappingPtr<PtrT, Domain, Range>& p) const noexcept {
        return std::hash<PtrT>{}(p.get());
    }
};
}
