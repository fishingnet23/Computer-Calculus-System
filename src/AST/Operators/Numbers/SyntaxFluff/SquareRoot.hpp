#pragma once
#include "../../../Structure/OperatorDefinitions.hpp" 

namespace AST
{
class SquareRoot : public SyntaxFluff<NodeKind::Number>
{
public:
    SquareRoot():SyntaxFluff({OpProperty::RIGHT_ASSOCIATIVE}){}


    virtual ScalarOpPtr clean(const ArgRange<NodeKind::Number>& args, NodeFactory& factory) const override;

    virtual std::string toString(const ArgRange<NodeKind::Number>& args) const override
    {
        if(args.size()!=1)
            throw std::runtime_error("Malformed sqrt!");
        return "sqrt("+ args[0]->toString() + ")";
    }

    virtual std::string toLaTeX(const ArgRange<NodeKind::Number>& args, const LaTeXSettings& settings) const override;

    virtual std::string_view getName() const override {return "sqrt";}
    virtual Format getFormat() const override {return BaseMappingRule::Format::EXPLICIT_FUNCTION;}
    virtual size_t getPrecedence() const override {return 4;}
    virtual size_t getCanonArgumentCount() const override {return 1;}



};
}