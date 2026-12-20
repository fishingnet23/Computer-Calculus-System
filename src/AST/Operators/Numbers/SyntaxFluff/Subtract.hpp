#pragma once
#include "../../../Structure/OperatorDefinitions.hpp" 

namespace AST
{
class Subtract : public SyntaxFluff<NodeKind::Number>
{
public:
    Subtract():SyntaxFluff({OpProperty::LEFT_ASSOCIATIVE}){}


    virtual ScalarOpPtr clean(const ArgRange<NodeKind::Number>& args, NodeFactory& factory) const override;

    virtual std::string toString(const ArgRange<NodeKind::Number>& args) const override
    {
        if(args.size()!=2)
            throw std::runtime_error("Malformed subtraction!");
        return args[0]->toString() + "-" + args[1]->toString();
    }

    virtual std::string toLaTeX(const ArgRange<NodeKind::Number>& args, const LaTeXSettings& settings) const override;

    virtual std::string_view getName() const override {return "-";}
    virtual Format getFormat() const override {return BaseMappingRule::Format::INFIX;}
    virtual size_t getPrecedence() const override {return 1;}
    virtual size_t getCanonArgumentCount() const override {return 2;}



};
}