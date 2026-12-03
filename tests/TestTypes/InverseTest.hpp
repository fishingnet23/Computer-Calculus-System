#pragma once
#include "../ASTTest.hpp"
#include "../../include/AlgebraSyntaxTree.hpp"


class InverseTest : public ASTTest
{
    

    virtual TestResult performTest(const std::string& input, const std::string& expected) const override
    {
        AST::AlgebraExpression inputExpr(input,context);
        
        // Deliberately don't cannonize the original expression, 
        // as we want to test the inverse of the original expression itself

        if(expected == "NULL")
        {
            auto rootOp = AST::SoftCasting::toOperator(inputExpr.getRoot());
            if(!rootOp)
                return {false,inputExpr.toString(),"Expected an operator at the root!"};
            auto inverseOp = rootOp->getDefinition()->buildInverseOf(rootOp,context);
            if(inverseOp)
                return {false,inputExpr.toString(),"Expected no inverse operator, but one was found!"};
            else
                return {true,"NULL","NULL"};
        }

        AST::AlgebraExpression expectedExpr(expected,context);
        expectedExpr.cannonize(); // cannonize expected

        auto rootOp = AST::SoftCasting::toOperator(inputExpr.getRoot());
        if(!rootOp)
            return {false,inputExpr.toString(),"Expected an operator at the root!"};
        auto inverseOp = rootOp->getDefinition()->buildInverseOf(rootOp,context);
        if(!inverseOp)
            return {false,inputExpr.toString(),"Expected an inverse operator, but none was found!"};

        AST::AlgebraExpression inverseExpr(inverseOp,context);
        inverseExpr.cannonize(); // cannonize inverse
        // test inverse of inverse is original
        auto inverseOfInverseOp = inverseOp->getDefinition()->buildInverseOf(inverseOp,context);
        if(!inverseOfInverseOp)
            return {false,inverseExpr.toString(),"Expected an inverse operator of the inverse, but none was found!"};
            
        AST::AlgebraExpression inverseOfInverseExpr(inverseOfInverseOp,context);
        inverseOfInverseExpr.cannonize();

        // clone original and cannonize it for comparison
        AST::AlgebraExpression inputExprCanonicalized = inputExpr; 
        inputExprCanonicalized.cannonize();

        if(!inverseOfInverseExpr.identical(inputExprCanonicalized))
            return {false,inverseOfInverseExpr.toString(),"Expected the inverse of the inverse to be the original expression, but it was not!"};


        return {inverseExpr.identical(expectedExpr),inverseExpr.toString(),expectedExpr.toString()};
        
    }
public:
    InverseTest(const AST::NodeContext& context):ASTTest(context){}
    virtual std::string getName() const override {return "Inverse Test";}
};