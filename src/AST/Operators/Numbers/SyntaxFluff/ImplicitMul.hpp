#pragma once
#include "../../../Structure/OperatorDefinitions.hpp" 

namespace AST
{
class ImplicitMul : public SyntaxFluff<NodeKind::Number>
{
public:
    ImplicitMul():SyntaxFluff({OpProperty::TRUE_ASSOCIATIVE, OpProperty::COMMUTATIVE}){}

    virtual ScalarOpPtr clean(const ArgRange<NodeKind::Number>& args, NodeFactory& factory) const override;

    virtual std::string toString(const ArgRange<NodeKind::Number>& args) const override{return "";}
    virtual std::string toLaTeX(const ArgRange<NodeKind::Number>& args, const LaTeXSettings& settings) const override{return "";};

    virtual std::string_view getName() const override {return "[implicit*]";}
    virtual Format getFormat() const override {return BaseMappingRule::Format::INFIX;}
    virtual size_t getPrecedence() const override {return 3;}
    virtual size_t getCanonArgumentCount() const override {return 2;}



};
}