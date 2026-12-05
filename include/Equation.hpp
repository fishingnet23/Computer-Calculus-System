#pragma once
#include "AlgebraSyntaxTree.hpp"
#include <set>
namespace AST
{
class Equation {
    const NodeContext& context;

    AlgebraExpression lhs;
    AlgebraExpression rhs;

void peelLayerFor(NodePtr node,bool leftSide = true);
static std::set<Equation> solveStep(NodePtr node, Equation& equation);

public:
    Equation(const AlgebraExpression& lhs, const AlgebraExpression& rhs, const NodeContext& context) :context(context), lhs(lhs), rhs(rhs) {}
    Equation(const NodePtr& lhs, const NodePtr& rhs, const NodeContext& context) :context(context), lhs(lhs,context), rhs(rhs,context) {}

    Equation(const std::string& lhs, const std::string& rhs, const NodeContext& context) :context(context), lhs(AlgebraExpression(lhs,context)), rhs(AlgebraExpression(rhs,context)) {}
    Equation(const vector<Token>& lhs, const vector<Token>& rhs, const NodeContext& context):context(context), lhs(AlgebraExpression(lhs,context)), rhs(AlgebraExpression(rhs,context)) {}
    Equation(const std::string& equation, const NodeContext& context);

    const AlgebraExpression& getLHS() const { return lhs; }
    const AlgebraExpression& getRHS() const { return rhs; }
    AlgebraExpression& getLHS() { return lhs; }
    AlgebraExpression& getRHS() { return rhs; }
    AlgebraExpression getLHSCopy() const { return lhs; }
    AlgebraExpression getRHSCopy() const { return rhs; }

    void setLHS(const AlgebraExpression& newLHS) { lhs.setRoot(newLHS.getRoot(), newLHS.getContext()); }
    void setRHS(const AlgebraExpression& newRHS) { rhs.setRoot(newRHS.getRoot(), newRHS.getContext()); }

    std::string toString() const {return lhs.toString() + " = " + rhs.toString();}
    std::string toLaTeX(const AST::LaTeXSettings &settings = {}) const {return lhs.toLaTeX(settings) + " = " + rhs.toLaTeX(settings);}


    static std::set<Equation> solveFor(NodePtr node, const NodeContext& origin, Equation equation);

    static void swapSides(Equation& eq)
    {
        auto lhs = eq.lhs;
        auto rhs = eq.rhs;

        eq.setLHS(rhs);
        eq.setRHS(lhs);
    }

    inline static bool cannonicalEquationLess(const Equation& a, const Equation& b)
    {
        NodePtr aLhs = a.lhs.getRoot();
        NodePtr bLhs = b.lhs.getRoot();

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
}