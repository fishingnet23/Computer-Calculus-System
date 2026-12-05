#pragma once
#include "../ASTTest.hpp"
#include "../../include/AlgebraSyntaxTree.hpp"

class FactorizerTest : public ASTTest
{

    virtual TestResult performTest(const std::string& input, const std::string& expected) const override
    {
        AST::AlgebraExpression t1(input,context);
        AST::AlgebraExpression t2(expected,context);

        t2.compress();
        // make t2 as simple as possible to strip out syntax fluff and alike
        
        t1.factorize(context.factoringSettings);
        // factorize

        return {t1.identical(t2),t1.toString(),t2.toString()};
    }

public:
    virtual std::string getName() const override {return "Factorizer Test";}

    FactorizerTest(const AST::NodeContext& context):ASTTest(context){}
};