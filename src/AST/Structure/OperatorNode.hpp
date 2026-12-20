#pragma once
#include "NodePointers.hpp"
#include "VariableNode.hpp"
#include <iterator>
#include <initializer_list>
#include <type_traits>
#include <memory>
#include <stdexcept>

namespace AST
{
// A non-owning view over a vector of typed node pointers.
// A typed view may be erased to Any, but an erased view cannot be narrowed.
template <NodeKind K = NodeKind::Any>
class ArgRange {
    template <NodeKind>
    friend class ArgRange;

    using RawGetter = const Node* (*)(const void*, size_t) noexcept;

    const void* storage_ = nullptr;
    size_t count_ = 0;
    RawGetter get_ = nullptr;

    template <NodeKind SourceK>
    static const Node* getVectorElement(const void* storage, size_t index) noexcept {
        const auto& values = *static_cast<const vector<NodePtrOf<SourceK>>*>(storage);
        return values[index].get();
    }

    template <NodeKind SourceK>
    static const Node* getArrayElement(const void* storage, size_t index) noexcept {
        return static_cast<const NodePtrOf<SourceK>*>(storage)[index].get();
    }

    template <NodeKind ViewK>
    static const Node* getErasedVectorElement(const void* storage, size_t index) noexcept {
        const auto& values = *static_cast<const vector<NodePtr>*>(storage);
        return values[index].get();
    }

public:
    class Iterator {
        const ArgRange* range_ = nullptr;
        size_t index_ = 0;

    public:
        using iterator_category = std::random_access_iterator_tag;
        using value_type = NodePtrOf<K>;
        using difference_type = std::ptrdiff_t;
        using pointer = void;
        using reference = value_type;

        Iterator() = default;
        Iterator(const ArgRange* range, size_t index) noexcept : range_(range), index_(index) {}

        value_type operator*() const noexcept { return (*range_)[index_]; }
        value_type operator[](difference_type offset) const noexcept { return (*range_)[index_ + offset]; }
        Iterator& operator++() noexcept { ++index_; return *this; }
        Iterator operator++(int) noexcept { auto copy = *this; ++*this; return copy; }
        Iterator& operator--() noexcept { --index_; return *this; }
        Iterator operator--(int) noexcept { auto copy = *this; --*this; return copy; }
        Iterator& operator+=(difference_type offset) noexcept { index_ += offset; return *this; }
        Iterator& operator-=(difference_type offset) noexcept { index_ -= offset; return *this; }
        friend Iterator operator+(Iterator it, difference_type offset) noexcept { it += offset; return it; }
        friend Iterator operator+(difference_type offset, Iterator it) noexcept { it += offset; return it; }
        friend Iterator operator-(Iterator it, difference_type offset) noexcept { it -= offset; return it; }
        friend difference_type operator-(const Iterator& a, const Iterator& b) noexcept {
            return static_cast<difference_type>(a.index_) - static_cast<difference_type>(b.index_);
        }
        friend bool operator==(const Iterator& a, const Iterator& b) noexcept {
            return a.range_ == b.range_ && a.index_ == b.index_;
        }
        friend bool operator!=(const Iterator& a, const Iterator& b) noexcept { return !(a == b); }
        friend bool operator<(const Iterator& a, const Iterator& b) noexcept { return a.index_ < b.index_; }
        friend bool operator>(const Iterator& a, const Iterator& b) noexcept { return b < a; }
        friend bool operator<=(const Iterator& a, const Iterator& b) noexcept { return !(b < a); }
        friend bool operator>=(const Iterator& a, const Iterator& b) noexcept { return !(a < b); }
    };

    ArgRange() noexcept = default;

    // A same-kind view, or an erased view over any typed vector.
    template <NodeKind SourceK,
              std::enable_if_t<K == NodeKind::Any || K == SourceK, int> = 0>
    ArgRange(const vector<NodePtrOf<SourceK>>& values) noexcept
        : storage_(&values), count_(values.size()), get_(&getVectorElement<SourceK>) {}

    // Initializer-list views are useful for immediate calls; the list's backing
    // array remains valid only for the lifetime of the full expression.
    ArgRange(std::initializer_list<NodePtrOf<K>> values) noexcept
        : storage_(values.begin()), count_(values.size()), get_(&getArrayElement<K>) {}

    // Erasing a typed view is safe because it only widens the exposed pointer type.
    template <NodeKind OtherK,
              std::enable_if_t<K == NodeKind::Any && OtherK != NodeKind::Any, int> = 0>
    ArgRange(const ArgRange<OtherK>& other) noexcept
        : storage_(other.storage_), count_(other.count_), get_(other.get_) {}

    // Explicitly narrow an erased view after validating every element. The
    // resulting view aliases the same storage and performs no allocation.
    // Null entries are rejected because they cannot satisfy a concrete kind.
    static ArgRange checked(const ArgRange<NodeKind::Any>& values) {
        for (NodePtr value : values) {
            if (!value)
                throw std::invalid_argument("Cannot create a typed ArgRange from a null argument");
            if constexpr (K != NodeKind::Any) {
                if (value->getKind() != K)
                    throw std::invalid_argument("Argument kind does not match requested ArgRange kind");
            }
        }

        ArgRange result;
        result.storage_ = values.storage_;
        result.count_ = values.count_;
        result.get_ = values.get_;
        return result;
    }

    // Convenience overload for the common erased-vector case.
    static ArgRange checked(const vector<NodePtr>& values) {
        return checked(ArgRange<NodeKind::Any>{values});
    }

    size_t size() const noexcept { return count_; }
    bool empty() const noexcept { return count_ == 0; }

    NodePtrOf<K> operator[](size_t index) const noexcept {
        return NodePtrOf<K>{get_(storage_, index)};
    }
    NodePtrOf<K> front() const noexcept { return (*this)[0]; }
    NodePtrOf<K> back() const noexcept { return (*this)[count_ - 1]; }

    Iterator begin() const noexcept { return Iterator(this, 0); }
    Iterator end() const noexcept { return Iterator(this, count_); }

    vector<NodePtrOf<K>> toVector() const { return vector<NodePtrOf<K>>(begin(), end()); }
    explicit operator vector<NodePtrOf<K>>() const { return toVector(); }

    bool operator==(const ArgRange& other) const noexcept {
        if (count_ != other.count_)
            return false;
        if (storage_ == other.storage_ && get_ == other.get_)
            return true;
        for (size_t i = 0; i < count_; ++i)
            if ((*this)[i] != other[i])
                return false;
        return true;
    }
};

class OperatorNode : public Symbol
{
private:
    bool constant; // whether or not it has a descendant that is purely symbolic, like a variable that represents an unknown
    const BaseOpDefinition* op; // pointer to the definition of what the operator does
    vector<NodePtr> arguments; // list of the arguments of this operator
    template <NodeKind K>
    void collectDescendants(vector<NodePtrOf<K>>* out, std::set<NodePtrOf<K>>& visited, bool(*predicate)(NodePtrOf<K>) = nullptr) const
    {
        for (const auto& arg : getArguments<K>())
        {
            if (!visited.insert(arg).second)
                continue; // visited this node
            const auto* symArg = arg->asSymbol();
            
            if (const auto* opArg = symArg? symArg->asOperator() : nullptr)
                opArg->collectDescendants(out, visited, predicate);
                
            if (predicate!=nullptr && predicate(arg) && out || predicate == nullptr && out)
                out->push_back(arg);
        }
    }
public:
    OperatorNode(const ArgRange<>& args, const BaseOpDefinition* op, allocator_type alloc = {});
    OperatorNode(const OperatorNode& other, allocator_type alloc = {});

    virtual bool isConstant() const override {return constant;}
    
    vector<NodePtr>& getArguments(){return arguments;}
    const vector<NodePtr>& getArguments() const {return arguments;}

    template <NodeKind K>
    ArgRange<K> getArguments() const {
        if constexpr (K == NodeKind::Any)
            return ArgRange<K>{arguments};
        else
            return ArgRange<K>::checked(arguments);
    }

    template <NodeKind K>
    vector<NodePtrOf<K>> getArgumentsCopy() const {return getArguments<K>().toVector();}

    template <NodeKind K>
    NodePtrOf<K> getArgument(size_t index) const {
        if (index >= arguments.size())
            throw std::runtime_error("Argument index out of bounds error!");
        return NodePtrOf<K>{arguments[index].get()};
    }
    template <NodeKind K>
    vector<NodePtrOf<K>> getDescendants(bool(*predicate)(NodePtrOf<K>) = nullptr) const
    {
        vector<NodePtrOf<K>> descendants;
        std::set<NodePtrOf<K>> visited;
        
        collectDescendants<K>(&descendants, visited,predicate);
        
        std::sort(descendants.begin(),descendants.end(),canonicalLess);

        return descendants;
    }

    template <NodeKind K>
    std::set<NodePtrOf<K>> getDescendantsAsSet(bool(*predicate)(NodePtrOf<K>) = nullptr) const
    {
        std::set<NodePtrOf<K>> visited;
        
        collectDescendants<K>(nullptr, visited,predicate);
        
        if(predicate != nullptr)
        {
           for (auto it = visited.begin(); it != visited.end(); ) {
                if (!predicate(*it)) {
                    it = visited.erase(it); // if it doesn't satisfy the predicate, remove it
                } else {
                    ++it;
                }
            }
        }
        return visited;
    }

    NodePtr getArgument(size_t index)
    {
        if(index >= arguments.size() || index < 0)
            throw std::runtime_error("Argument index out of bounds error!");
        return arguments[index];
    }

    const NodePtr getArgument(size_t index) const
    {
        if(index >= arguments.size() || index < 0)
            throw std::runtime_error("Argument index out of bounds error!");
        return arguments[index];
    }

    NodePtr remakeWithArgsFromInterval(size_t start, size_t end,const NodeContext& context) const;
    NodePtr remakeWithoutArgument(size_t element,const NodeContext& context) const;

    const BaseOpDefinition* getDefinition() const {return op;}
    
    template <typename OpT>
    // function to check what OpDefinition is used
    bool is() const noexcept;

    void acquireArguments(const vector<NodePtr>& args)
    {
        this->arguments = std::move(args);
    }
    void setArguments(const vector<NodePtr>& args)
    {
        this->arguments = args;
    }
    //canonicallize the operator's arguments for easy comparisons

    virtual const std::string toString() const override;
    virtual const std::string toLaTeX(const LaTeXSettings& settings) const override;

    // const std::string& getName() const = delete;

    virtual OperatorNode* asOperator() override{return this;}
    virtual const OperatorNode* asOperator()const override{return this;}

    // sameOperator(OperatorNode a,OperatorNode b) if and only if its name is identical
    virtual bool sameOperator(const NodePtr other) const;
    
    virtual NodeStructuralType type() const override {return NodeStructuralType::Operator;}
    NodeKind getStructuralDomain() const;
    NodeKind getStructuralRange() const;

    virtual const std::string getPostFix() const override 
    {
        std::string str = "(";
        if(arguments.size() < 1)
        {
            return str +(std::string) name +")";
        }
        str+= arguments[0]->getPostFix();
        for(size_t i=1;i<arguments.size();i++)
        {
            str+= ", " +arguments[i]->getPostFix();
        }
        str+= ", "+ (std::string)name +")";
        return str;
    }

    virtual const std::string getPreFix() const override 
    {

          
        std::string str = (std::string)name+"(";
        if(arguments.size() < 1)
        {
            return str + ")";
        }
        str+= arguments[0]->getPreFix();
        for(size_t i=1;i<arguments.size();i++)
        {
            str+= ", " +arguments[i]->getPreFix();
        }
        str+= ")";
        return str;
    }

    virtual bool owns(const NodePtr other, bool direct = false) const override;
    virtual bool isSubstitutable() const override;


private:
    static OpPtr _unify(OpPtr opToSimplify,const NodeContext& context, bool recurse);
    static NodePtr _simplify(OpPtr opToSimplify,const NodeContext& context);
    static NodePtr _localSimplify(OpPtr opToSimplify,const NodeContext& context);
    static NodePtr _expand(OpPtr opToExpand,const NodeContext& context);
    static NodePtr _canonicalize(OpPtr opToSimplify,const NodeContext& context);
    static NodePtr _factorize(OpPtr opToFactorize,const NodeContext& context, Config::FactoringSettings settings);
public:
    template <NodeKind D = NodeKind::Any, NodeKind R = D>
    static OpPtrOf<D,R> unify(OpPtrOf<D,R> opToSimplify, const NodeContext& context) {
        auto result = _unify(OpPtr{opToSimplify.get()}, context, true);
        if (!result || !result->getDefinition() ||
            result->getStructuralDomain() != D ||
            result->getStructuralRange() != R)
            return nullptr;
        return OpPtrOf<D,R>{result.get()};
    }

    template <NodeKind R>
    static NodePtrOf<R> checkedResult(NodePtr result) {
        if (!result) return nullptr;
        if constexpr (R != NodeKind::Any)
            if (result->getKind() != R) return nullptr;
        return NodePtrOf<R>{result.get()};
    }

    template <NodeKind D = NodeKind::Any, NodeKind R = D>
    static NodePtrOf<R> simplify(OpPtrOf<D,R> opToSimplify,const NodeContext& context){ if (Config::DEBUG_MODE)
    std::cout << "[PUBLIC SIMPLIFY ENTERED]" << std::endl;return checkedResult<R>(_simplify(OpPtr{opToSimplify.get()},context)); }
    template <NodeKind D = NodeKind::Any, NodeKind R = D>
    static NodePtrOf<R> localSimplify(OpPtrOf<D,R> opToSimplify,const NodeContext& context){ return checkedResult<R>(_localSimplify(OpPtr{opToSimplify.get()},context)); }
    template <NodeKind D = NodeKind::Any, NodeKind R = D>
    static NodePtrOf<R> expand(OpPtrOf<D,R> opToExpand,const NodeContext& context){ return checkedResult<R>(_expand(OpPtr{opToExpand.get()},context)); }
    template <NodeKind D = NodeKind::Any, NodeKind R = D>
    static NodePtrOf<R> canonicalize(OpPtrOf<D,R> opToSimplify,const NodeContext& context){ return checkedResult<R>(_canonicalize(OpPtr{opToSimplify.get()},context)); }
    template <NodeKind D = NodeKind::Any, NodeKind R = D>
    static NodePtrOf<R> factorize(OpPtrOf<D,R> opToFactorize,const NodeContext& context){return factorize(opToFactorize,context,Config::FactoringSettings());}
    template <NodeKind D = NodeKind::Any, NodeKind R = D>
    static NodePtrOf<R> factorize(OpPtrOf<D,R> opToFactorize,const NodeContext& context, Config::FactoringSettings settings){ return checkedResult<R>(_factorize(OpPtr{opToFactorize.get()},context,settings)); }

    // Preconditions: opToApproximate must not contain any unsubstituted variables
    // It can only accept an operator with constant approximatables inside.
    // Will substitute 0 if it encounters a variable node.
    static InfFloat approximate(OpPtr opToApproximate,const NodeContext& context);
};

}