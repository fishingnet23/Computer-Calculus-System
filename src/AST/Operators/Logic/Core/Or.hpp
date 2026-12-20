#pragma once
#include "../../../Structure/OperatorDefinitions.hpp" 

namespace AST
{
class Or : public OpDefinition<NodeKind::Bool>
{
public:
    Or():OpDefinition({OpProperty::TRUE_ASSOCIATIVE,OpProperty::COMMUTATIVE}){};

    virtual BoolNodePtr simplify(BoolOpPtr opNode, const NodeContext& context)const override;
    virtual BoolNodePtr expand(BoolOpPtr opNode, const NodeContext& context) const override;
    
    virtual BoolNodePtr localCollapseStructure(BoolOpPtr opNode,const NodeContext& context) const override;
    virtual InfFloat approximate(const vector<InfFloat>& operands,const NodeContext& context) const override;

    virtual std::string toString(const ArgRange<NodeKind::Bool>& args) const override;
    virtual std::string toLaTeX(const ArgRange<NodeKind::Bool>& args, const LaTeXSettings& settings) const override;
    virtual std::string_view getName() const override {return "or";}
    virtual Format getFormat() const override {return OpDefinition::Format::INFIX;}
    virtual size_t getPrecedence() const override {return 1;} // lowest for bools
    virtual size_t getCanonArgumentCount() const override {return 2;}
    virtual std::shared_ptr<OpDefinition> clone() const override{return std::make_shared<Or>(*this);};

};
}