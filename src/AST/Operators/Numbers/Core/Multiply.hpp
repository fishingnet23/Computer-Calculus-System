#pragma once
#include "../../../Structure/OperatorDefinitions.hpp" 

namespace AST
{
class Multiply : public OpDefinition<NodeKind::Number>
{
public:
    Multiply();

    virtual ScalarNodePtr simplify(ScalarOpPtr opNode, const NodeContext& context) const override;
    virtual ScalarNodePtr expand(ScalarOpPtr opNode, const NodeContext& context) const override;
    
    virtual ScalarNodePtr localCollapseStructure(ScalarOpPtr opNode, const NodeContext& context) const override;
    virtual InfFloat approximate(const vector<InfFloat>& operands, const NodeContext& context) const override;

    virtual std::string toString(const ArgRange<NodeKind::Number>& args) const override;
    virtual std::string toLaTeX(const ArgRange<NodeKind::Number>& args, const LaTeXSettings& settings) const override;
    virtual std::string_view getName() const override {return "*";}
    virtual Format getFormat() const override {return OpDefinition::Format::INFIX;}
    virtual size_t getPrecedence() const override { return 2;}
    virtual size_t getCanonArgumentCount() const override {return 2;}
    virtual std::shared_ptr<OpDefinition> clone() const override{return std::static_pointer_cast<OpDefinition>(std::make_shared<Multiply>(*this));};

    virtual ScalarOpPtr buildInverseOf(ScalarOpPtr opToInvert, const NodeContext& context) const override;
};
}