#pragma once
#include "NodePointers.hpp"


namespace AST
{

enum class NodeStructuralType
{
    ConcreteValue,
    SymbolicConstant,
    Variable,
    Operator
};

class Node
{
protected:  
    NodeKind kind;
    void setKind(const NodeKind& k){kind = k;}
        
    friend class NodeFactory;
public:
    // compiler flag for arena allocating that can be used by inherited members
    using allocator_type = std::pmr::polymorphic_allocator<std::byte>;

    Node():kind(NodeKind::Any){};
    Node(const NodeKind& k):kind(k){};
    Node(const Node& other):kind(other.kind){};

    virtual ~Node() = default;

    const NodeKind& getKind() const {return kind;} 

    virtual const std::string toString() const = 0;
    virtual const std::string getPostFix() const = 0;
    virtual const std::string getPreFix() const = 0;
    virtual const std::string toLaTeX(const LaTeXSettings& settings) const = 0;

    virtual NodeStructuralType type() const = 0;

    // virtual const std::string& getIdentifier() const = 0;

    virtual Symbol* asSymbol(){return nullptr;}
    virtual const Symbol* asSymbol() const {return nullptr;}
    
    virtual NumberNode* asNumber(){return nullptr;}
    virtual const NumberNode* asNumber() const {return nullptr;}

    virtual BooleanNode* asBool(){return nullptr;}
    virtual const BooleanNode* asBool() const {return nullptr;}

    // helper method to check if a node is a child of another node
    // only relevant for certain types of nodes like OperatorNodes, this is a hook
    // all nodes "own" themselves by default
    virtual bool owns(const NodePtr other, bool direct = false) const {return other == this;}
    // By default, only raw variables are substituteable
    virtual bool isSubstitutable() const {return type() == NodeStructuralType::Variable;}
    
    struct PolynomialView
    {
        ScalarNodePtr node;
        NumberPtr degree;
        NumberPtr coeff;
    };

    static int nodeRank(NodePtr node);
    static PolynomialView extractMetadata(ScalarNodePtr node);

    static int compare(NodePtr a,NodePtr b,bool reverseAlphabet = false)
    {
        // debug prints
        // std::cout << a->toString() << " Kind: " << NodeKindHelper::toString(a->getKind()) <<std::endl;
        // std::cout << b->toString() <<  "Kind: " << NodeKindHelper::toString(b->getKind()) << std::endl;

        if (a->getKind() != b->getKind())
            return a->getKind() < b->getKind() ? -1 : 1;

        if(a->getKind() == NodeKind::Number)
            return compare(static_cast<ScalarNodePtr>(a.get()),static_cast<ScalarNodePtr>(b.get()),reverseAlphabet);
        else if(a->getKind() == NodeKind::Bool)
            return compare(static_cast<BoolNodePtr>(a.get()),static_cast<BoolNodePtr>(b.get()),reverseAlphabet);

        return a->toString().compare(b->toString());
    }
    static int compare(ScalarNodePtr a,ScalarNodePtr b,bool reverseAlphabet = false);
    static int compare(BoolNodePtr a,BoolNodePtr b,bool reverseAlphabet = false);

    template <NodeKind K> static bool _canonicalLess(NodePtrOf<K> a,NodePtrOf<K> b){return compare(a,b,false) < 0;}
    template <NodeKind K> static bool _canonicalMore(NodePtrOf<K> a,NodePtrOf<K> b){return compare(a,b,false) > 0;}
    template <NodeKind K> static bool _canonicalLessReverseAlphabet(NodePtrOf<K> a,NodePtrOf<K> b){return compare(a,b,true) < 0;}
    template <NodeKind K> static bool _canonicalMoreReverseAlphabet(NodePtrOf<K> a,NodePtrOf<K> b){return compare(a,b,true) > 0;}

    static bool canonicalLess(NodePtr a, NodePtr b)
    {
        if (!a || !b)
            return a.get() < b.get();

        if (a->getKind() == NodeKind::Number)
            return _canonicalLess<NodeKind::Number>(a.get(), b.get());

        if (a->getKind() == NodeKind::Bool)
            return _canonicalLess<NodeKind::Bool>(a.get(), b.get());

        return _canonicalLess<NodeKind::Any>(a.get(), b.get());
    }

    static bool canonicalMore(NodePtr a, NodePtr b)
    {
        if (!a || !b)
            return b.get() < a.get();

        if (a->getKind() == NodeKind::Number)
            return _canonicalMore<NodeKind::Number>(a.get(), b.get());

        if (a->getKind() == NodeKind::Bool)
            return _canonicalMore<NodeKind::Bool>(a.get(), b.get());

        return _canonicalMore<NodeKind::Any>(a.get(), b.get());
    }

    static bool canonicalLessReverseAlphabet(NodePtr a, NodePtr b)
    {
        if (!a || !b)
            return a.get() < b.get();

        if (a->getKind() == NodeKind::Number)
            return _canonicalLessReverseAlphabet<NodeKind::Number>(a.get(), b.get());

        if (a->getKind() == NodeKind::Bool)
            return _canonicalLessReverseAlphabet<NodeKind::Bool>(a.get(), b.get());

        return _canonicalLessReverseAlphabet<NodeKind::Any>(a.get(), b.get());
    }

    static bool canonicalMoreReverseAlphabet(NodePtr a, NodePtr b)
    {
        if (!a || !b)
            return b.get() < a.get();

        if (a->getKind() == NodeKind::Number)
            return _canonicalMoreReverseAlphabet<NodeKind::Number>(a.get(), b.get());

        if (a->getKind() == NodeKind::Bool)
            return _canonicalMoreReverseAlphabet<NodeKind::Bool>(a.get(), b.get());

        return _canonicalMoreReverseAlphabet<NodeKind::Any>(a.get(), b.get());
    }

    static size_t nodeDepth(NodePtr a);

    static bool moreComplexStructure(ScalarNodePtr a, ScalarNodePtr b);
};



}
