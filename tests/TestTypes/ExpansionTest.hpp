#pragma once
#include "../ASTTest.hpp"
#include "../../include/AlgebraSyntaxTree.hpp"


class ExpansionTest : public ASTTest
{
    
    virtual TestResult performTest(const std::string& input, const std::string& expected) const override
    {
        AST::AlgebraExpression t1(input,context);
        AST::AlgebraExpression t2(expected,context);

        t1.expand();
        // normalize t2, it's reliant on the thing we are testing, but the key is that the two expressions represent the same thing.
        t2.expand();
 
        
        return {t1.identical(t2),std::move(t1.toString()),std::move(t2.toString())};
    }
public:
    virtual std::string getName() const override {return "Expansion Test";}
    ExpansionTest(const AST::NodeContext& context):ASTTest(context){}

};