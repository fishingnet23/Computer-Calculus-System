#pragma once
#include "AlgebraSyntaxTree.hpp"
#include <set>
namespace AST
{

template <NodeKind K = NodeKind::Number>

// The equation baseclass cannot be used by external callers, use a concrete implementation
class Equation {
protected:
    const NodeContext& context;

    AlgebraExpression<K> lhs;
    AlgebraExpression<K> rhs;
    
public:
    Equation(const AlgebraExpression<K>& lhs, const AlgebraExpression<K>& rhs, const NodeContext& context) :context(context), lhs(lhs), rhs(rhs) {}
    Equation(const NodePtrOf<K>& lhs, const NodePtrOf<K>& rhs, const NodeContext& context) :context(context), lhs(lhs,context), rhs(rhs,context) {}

    Equation(const std::string& lhs, const std::string& rhs, const NodeContext& context) :context(context), lhs(AlgebraExpression(lhs,context)), rhs(AlgebraExpression(rhs,context)) {}
    Equation(const vector<Token>& lhs, const vector<Token>& rhs, const NodeContext& context):context(context), lhs(AlgebraExpression(lhs,context)), rhs(AlgebraExpression(rhs,context)) {}
    Equation(const std::string& equation, const NodeContext& context):context(context),lhs(NodePtrOf<K>(nullptr),context),rhs(NodePtrOf<K>(nullptr),context)
    {
        size_t index = equation.find('=');

        if(index == std::string::npos)
            throw std::runtime_error("Malformed equation! ");

        std::string left = equation.substr(0,index);
        std::string right = equation.substr(index+1,equation.size());
        
        lhs.rebuildFrom(left);
        rhs.rebuildFrom(right);
    }

    Equation(const Equation&) = default;

    const AlgebraExpression<K>& getLHS() const { return lhs; }
    const AlgebraExpression<K>& getRHS() const { return rhs; }
    AlgebraExpression<K>& getLHS() { return lhs; }
    AlgebraExpression<K>& getRHS() { return rhs; }
    AlgebraExpression<K> getLHSCopy() const { return lhs; }
    AlgebraExpression<K> getRHSCopy() const { return rhs; }

    void setLHS(const AlgebraExpression<K>& newLHS) { lhs.setRoot(newLHS.getRoot(), newLHS.getContext()); }
    void setRHS(const AlgebraExpression<K>& newRHS) { rhs.setRoot(newRHS.getRoot(), newRHS.getContext()); }

    std::string toString() const {return lhs.toString() + " = " + rhs.toString();}
    std::string toLaTeX(const AST::LaTeXSettings &settings = {}) const {return lhs.toLaTeX(settings) + " = " + rhs.toLaTeX(settings);}

    static void swapSides(Equation& eq)
    {
        auto lhs = eq.lhs;
        auto rhs = eq.rhs;

        eq.setLHS(rhs);
        eq.setRHS(lhs);
    }

    inline static bool cannonicalEquationLess(const Equation& a, const Equation& b)
    {
        NodePtrOf<K> aLhs = a.lhs.getRoot();
        NodePtrOf<K> bLhs = b.lhs.getRoot();

        if (Node::canonicalLess(aLhs, bLhs)) return true;
        if (Node::canonicalLess(bLhs, aLhs)) return false;

        return Node::canonicalLess(a.rhs.getRoot(), b.rhs.getRoot());
    }
    inline bool operator< (const Equation& other) const
    {
        return cannonicalEquationLess(*this,other);
    }

    inline bool operator ==(const Equation& other) const
    {
        return this->lhs == other.lhs && this->rhs == other.rhs;
    }
    inline bool operator !=(const Equation& other) const
    {
        return !(*this == other);
    }
};

class NumberEquation : public Equation<NodeKind::Number>
{
void peelLayerFor(ScalarNodePtr node,bool leftSide = true);
static std::set<NumberEquation> solveStep(ScalarNodePtr node, NumberEquation& equation);

public:
    using Equation<NodeKind::Number>::Equation;

    static std::set<NumberEquation> solveFor(ScalarNodePtr node, const NodeContext& origin, NumberEquation equation);

};

}

