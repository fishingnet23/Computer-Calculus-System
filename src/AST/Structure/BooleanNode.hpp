#pragma once
#include "NodePointers.hpp"
#include "BaseNode.hpp"
#include "VariableNode.hpp"

namespace AST
{

// wrapper for a boolean value, true or false
// represented as T or F in string form for compactness
class BooleanNode: public virtual Symbol
{
private:
    bool val;
public:
    BooleanNode():val(false),Symbol("F"),Node(NodeKind::Bool){};
    BooleanNode(bool val):val(val),Symbol(val? "T" : "F"),Node(NodeKind::Bool){};

    ~BooleanNode() = default;
    virtual BooleanNode* asBool() override{return this;}
    virtual const BooleanNode* asBool() const override{return this;}

    virtual bool get() const{return val;}
    
    // can be "approximated" as an InfFloat which will always be 0 or 1
    // this is expensive as it allocates an InfFloat
    virtual InfFloat approximate() const {
        return val? InfFloat("1") : InfFloat("0");
    }

    virtual int compare(const BoolPtr& other) const {
        auto val1 = get();
        auto val2 = other.get();
        if (!val1 && val2) return -1;
        if (val1 && !val2) return 1;

        return 0;
    }
    virtual NodeStructuralType type() const override {return NodeStructuralType::ConcreteValue;}

    virtual const std::string toString() const override {return (std::string)getName();}
    virtual const std::string getPostFix() const override {return "(" + toString() + ",BooleanNode)";}
    virtual const std::string getPreFix() const override {return "BooleanNode(" + toString() + ")";}
    virtual const std::string toLaTeX(const LaTeXSettings& settings) const override {return toString();}

    virtual bool isConstant() const override {return true;}

};
}