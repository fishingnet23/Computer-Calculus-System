#pragma once
#include "../../../Structure/OperatorDefinitions.hpp" 

namespace AST
{
class Cos : public OpDefinition<NodeKind::Number>
{
public:
    Cos();

    virtual ScalarNodePtr simplify(ScalarOpPtr opNode, const NodeContext& context) const override;
    virtual ScalarNodePtr expand(ScalarOpPtr opNode, const NodeContext& context) const override;
    
    virtual ScalarNodePtr localCollapseStructure(ScalarOpPtr opNode, const NodeContext& context) const override;
    virtual InfFloat approximate(const vector<InfFloat>& operands, const NodeContext& context) const override;

    virtual std::string toString(const ArgRange<NodeKind::Number>& args) const override;
    virtual std::string toLaTeX(const ArgRange<NodeKind::Number>& args, const LaTeXSettings& settings) const override;

    virtual std::string_view getName() const override {return "cos";}
    virtual Format getFormat() const override {return OpDefinition::Format::EXPLICIT_FUNCTION;}
    virtual size_t getPrecedence() const override {return 4;}
    virtual size_t getCanonArgumentCount() const override {return 1;}
    virtual std::shared_ptr<OpDefinition> clone() const override{return std::make_shared<Cos>(*this);};


};
}