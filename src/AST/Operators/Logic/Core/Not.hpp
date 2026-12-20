#pragma once
#include "../../../Structure/OperatorDefinitions.hpp" 

namespace AST
{
class Not : public OpDefinition<NodeKind::Bool>
{
public:
    Not():OpDefinition({OpProperty::RIGHT_ASSOCIATIVE}){};

    virtual BoolNodePtr simplify(BoolOpPtr opNode, const NodeContext& context)const override;
    virtual BoolNodePtr expand(BoolOpPtr opNode, const NodeContext& context) const override;
    
    virtual BoolNodePtr localCollapseStructure(BoolOpPtr opNode,const NodeContext& context) const override;
    virtual InfFloat approximate(const vector<InfFloat>& operands,const NodeContext& context) const override;

    virtual std::string toString(const ArgRange<NodeKind::Bool>& args) const override;
    virtual std::string toLaTeX(const ArgRange<NodeKind::Bool>& args, const LaTeXSettings& settings) const override;
    virtual std::string_view getName() const override {return "not";}
    virtual Format getFormat() const override {return OpDefinition::Format::PREFIX;}
    virtual size_t getPrecedence() const override {return 3;} // highest for bools
    virtual size_t getCanonArgumentCount() const override {return 1;}
    virtual bool isAtomic() const override {return true;} // massively important for ensuring contradicting terms sit next to eachother when ordering
    virtual std::shared_ptr<OpDefinition> clone() const override{return std::make_shared<Not>(*this);};

    virtual BoolOpPtr buildInverseOf(BoolOpPtr opToInvert,const NodeContext& context) const override;
};
}