#pragma once
#include "../../Structure/OperatorDefinitions.hpp" 

namespace AST
{
class Exponentiate : public OpDefinition
{
public:
    Exponentiate();

    virtual NodePtr simplify(OpPtr opNode, const NodeContext& context) const override;
    virtual NodePtr expand(OpPtr opNode, const NodeContext& context) const override;
        
    virtual InfFloat approximate(const vector<InfFloat>& operands, const NodeContext& context) const override;
    virtual NodePtr localCollapseStructure(OpPtr opNode, const NodeContext& context) const override;

    virtual std::string toString(const vector<NodePtr>& args) const override;
    virtual std::string toLaTeX(const vector<NodePtr>& args, const LaTeXSettings& settings) const override;
    virtual std::string getName() const override {return "^";}
    virtual Format getFormat() const override {return OpDefinition::Format::INFIX;}
    virtual size_t getPrecedence() const override {return 5;}
    virtual size_t getCanonArgumentCount() const override {return 2;}
    virtual std::shared_ptr<OpDefinition> clone() const override{return std::make_shared<Exponentiate>(*this);};

};
}