# pragma once
#include "NodePointers.hpp"
#include "BaseNode.hpp"

namespace AST
{

class Symbol: public virtual Node
{
protected:
    std::pmr::string name;
    
public:
    virtual Symbol* asSymbol()override {return this;}
    virtual const Symbol* asSymbol() const override {return this;}

    Symbol():name("NONE"){}
    explicit Symbol(std::string_view name,allocator_type alloc = {}):name(name,alloc){}
    explicit Symbol(const NodeKind& k):name("NONE"),Node(k){}
    explicit Symbol(std::string_view name,const NodeKind& k,allocator_type alloc = {}):name(name,alloc),Node(k){}
    explicit Symbol(const Symbol& other,allocator_type alloc = {}):name(other.name,alloc),Node(other){}
    ~Symbol() = default;
    std::string_view getName() const{return name;}

    void setName(std::string_view name){this->name = name;}

    virtual const std::string getPostFix() const override {return toString();}
    virtual const std::string getPreFix() const override {return toString();}
    virtual const std::string toLaTeX(const LaTeXSettings& settings) const override
    {
        if (name.size() <= 1)
            return (std::string)name;

        std::stringstream ss((std::string)name);
        std::string token;
        vector<std::string> split;
        while (std::getline(ss, token, '_'))
        {
            if (!token.empty())
                split.push_back(token);
        }

        if (split.empty())
            return "";

        auto formatPart = [](const std::string&  part) -> std::string {
            return (part.size() == 1) ? part : "\\textrm{" + part + "}";
        };

        std::string res = formatPart(split[0]);

        for (size_t i = 1; i < split.size(); ++i)
        {
            res += "_{" + formatPart(split[i]);
        }
        res += std::string(split.size() - 1, '}');

        return res;
    }


    virtual bool isConstant() const = 0;

    virtual VariableNode* asVariable(){return nullptr;}
    virtual const VariableNode* asVariable()const{return nullptr;}

    virtual OperatorNode* asOperator(){return nullptr;}
    virtual const OperatorNode* asOperator()const{return nullptr;}


};

// proper variable, stateless 
class VariableNode: public Symbol
{
public:
    VariableNode(){}
    explicit VariableNode(std::string_view name,allocator_type alloc = {}):Symbol(name,alloc){}
    VariableNode(const NodeKind& k):Symbol(k),Node(k){}
    explicit VariableNode(std::string_view name,const NodeKind& k,allocator_type alloc = {}):Symbol(name,k,alloc),Node(k){}
    VariableNode(const VariableNode& other,allocator_type alloc = {}):Symbol(other,alloc),Node(other){}
    
    virtual const std::string toString() const override {return (std::string)name;}

    virtual VariableNode* asVariable() override {return this;}
    virtual const VariableNode* asVariable()const override{return this;}

    virtual NodeStructuralType type() const override {return NodeStructuralType::Variable;}

    virtual bool isConstant() const override {return false;}
};

}