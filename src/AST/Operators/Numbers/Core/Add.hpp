#pragma once
#include "../../../Structure/OperatorDefinitions.hpp" 

namespace AST
{
class Add : public OpDefinition<NodeKind::Number>
{
public:
    Add();

    virtual ScalarNodePtr simplify(ScalarOpPtr opNode, const NodeContext& context)const override;
    virtual ScalarNodePtr expand(ScalarOpPtr opNode, const NodeContext& context) const override;
    
    virtual ScalarNodePtr localCollapseStructure(ScalarOpPtr opNode,const NodeContext& context) const override;
    virtual InfFloat approximate(const vector<InfFloat>& operands,const NodeContext& context) const override;

    virtual std::string toString(const ArgRange<NodeKind::Number>& args) const override;
    virtual std::string toLaTeX(const ArgRange<NodeKind::Number>& args, const LaTeXSettings& settings) const override;
    virtual std::string_view getName() const override {return "+";}
    virtual Format getFormat() const override {return OpDefinition::Format::INFIX;}
    virtual size_t getPrecedence() const override {return 1;}
    virtual size_t getCanonArgumentCount() const override {return 2;}
    virtual BaseMappingRule::SortingFormat getSortingFormat() const override {return BaseMappingRule::SortingFormat::LEX_PRESERVING_DESCEND;}
    virtual std::shared_ptr<OpDefinition> clone() const override{return std::make_shared<Add>(*this);};

    // the factorizer for addition, it employs techniques like gcd to turn this addition into multiplication
    virtual ScalarNodePtr factorize(ScalarOpPtr opNode,const NodeContext& context, Config::FactoringSettings settings) const override;

    virtual ScalarOpPtr buildInverseOf(ScalarOpPtr opToInvert,const NodeContext& context) const override;
};
}