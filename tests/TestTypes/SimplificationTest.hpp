#pragma once
#include "../ASTTest.hpp"
#include "../../include/AlgebraSyntaxTree.hpp"


class SimplificationTest : public ASTTest
{

    virtual TestResult performTest(const std::string& input, const std::string& expected) const override
    {
        
        AST::AlgebraExpression t1(input,context);
        AST::AlgebraExpression t2(expected,context);

        t1.compress();
        // normalize t2, it's reliant on the thing we are testing, but the key is that the two expressions represent the same thing.
        t2.compress();
 
        
        return {t1.identical(t2),t1.toString(),t2.toString()};
    }
public:
    virtual std::string getName() const override {return "Simplification Test";}
    SimplificationTest(const AST::NodeContext& context):ASTTest(context){}
};