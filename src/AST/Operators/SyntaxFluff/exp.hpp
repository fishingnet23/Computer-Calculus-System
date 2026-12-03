#pragma once
#include "../../Structure/OperatorDefinitions.hpp" 

namespace AST
{
class Exp : public SyntaxFluff
{
public:
    Exp():SyntaxFluff({OpProperty::RIGHT_ASSOCIATIVE}){}


    virtual OpPtr clean(const vector<NodePtr>& args, NodeFactory& factory) const override;

    virtual std::string toString(const vector<NodePtr>& args) const override
    {
        if(args.size()!=1)
            throw std::runtime_error("Malformed exp!");
        return "exp("+ args[0]->toString() + ")";
    }
    virtual std::string toLaTeX(const vector<NodePtr>& args, const LaTeXSettings& settings) const override;


    virtual std::string getName() const override {return "[implicit*]";}
    virtual Format getFormat() const override {return OpDefinition::Format::EXPLICIT_FUNCTION;}
    virtual size_t getPrecedence() const override {return 4;}
    virtual size_t getCanonArgumentCount() const override {return 1;}



};
}