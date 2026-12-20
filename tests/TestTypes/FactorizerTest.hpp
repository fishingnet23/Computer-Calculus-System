#pragma once
#include "../ASTTest.hpp"
#include "../../include/AlgebraSyntaxTree.hpp"
#include "../../src/AST/include/Utilities.hpp"
class FactorizerTest : public ASTTest
{

    virtual TestResult performTest(const std::string& input, const std::string& expected) const override
    {
        
        AST::StepTimer st{"parse t1"};
        AST::AlgebraExpression t1(input,context);
        st.lap("parse t2");
        AST::AlgebraExpression t2(expected,context);
        st.lap("compress t2");
        t2.compress();
        // make t2 as simple as possible to strip out syntax fluff and alike
        st.lap("factor t1");
        t1.factorize(context.factoringSettings);
        // factorize
        st.lap("build res");
        TestResult res = {t1.identical(t2),std::move(t1.toString()),std::move(t2.toString())};
        return res;
    }

public:
    virtual std::string getName() const override {return "Factorizer Test";}

    FactorizerTest(const AST::NodeContext& context):ASTTest(context){}
};