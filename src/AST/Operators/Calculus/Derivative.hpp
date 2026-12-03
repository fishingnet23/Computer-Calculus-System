#pragma once
#include "../../Structure/OperatorDefinitions.hpp" 

namespace AST
{
class Derivative : public OpDefinition
{
public:
    enum class DiffMode
    {
        PARTIAL,
        IMPLICIT
    };
    Derivative();
    Derivative(DiffMode mode);

    virtual NodePtr simplify(OpPtr opNode, const NodeContext& context) const override;
    virtual NodePtr expand(OpPtr opNode, const NodeContext& context) const override;
    
    virtual NodePtr localCollapseStructure(OpPtr opNode,const NodeContext& context) const override;
    virtual InfFloat approximate(const vector<InfFloat>& operands,const NodeContext& context) const override {throw std::runtime_error(getName()+": Higher order operation cannot be approximated!");};

    virtual std::string toString(const vector<NodePtr>& args) const override;
    virtual std::string toLaTeX(const vector<NodePtr>& args, const LaTeXSettings& settings) const override;

    virtual std::string getName() const override {return mode == DiffMode::PARTIAL? "p_derivative": "derivative";}
    virtual Format getFormat() const override {return OpDefinition::Format::EXPLICIT_FUNCTION;}
    virtual size_t getPrecedence() const override {return 4;}
    virtual size_t getCanonArgumentCount() const override {return 2;}
    virtual std::shared_ptr<OpDefinition> clone() const override{return std::make_shared<Derivative>(*this);};

private:
    DiffMode mode;
};
}