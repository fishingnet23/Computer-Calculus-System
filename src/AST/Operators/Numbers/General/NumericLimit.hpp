#pragma once
#include "../../../Structure/OperatorDefinitions.hpp" 

namespace AST
{
class NumericLimit : public OpDefinition<NodeKind::Number>
{
public:
    NumericLimit():OpDefinition({OpProperty::TRUE_ASSOCIATIVE, OpProperty::COMMUTATIVE}){}

    virtual NumberPtr evaluationFn(NumberPtr n1,NumberPtr n2) const = 0;
    virtual InfFloat approximationFn(const InfFloat& n1,const InfFloat& n2) const = 0;

    virtual ScalarNodePtr simplify(ScalarOpPtr opNode, const NodeContext& context) const override;
    virtual ScalarNodePtr expand(ScalarOpPtr opNode, const NodeContext& context) const override;
    
    virtual ScalarNodePtr localCollapseStructure(ScalarOpPtr opNode, const NodeContext& context) const override;
    virtual InfFloat approximate(const vector<InfFloat>& operands, const NodeContext& context) const override;

    virtual std::string toString(const ArgRange<NodeKind::Number>& args) const override;
    virtual std::string toLaTeX(const ArgRange<NodeKind::Number>& args, const LaTeXSettings& settings) const override;

    virtual Format getFormat() const override {return OpDefinition::Format::EXPLICIT_FUNCTION;}
    virtual size_t getPrecedence() const override {return 4;}
    virtual size_t getCanonArgumentCount() const override {return 2;}


};
}