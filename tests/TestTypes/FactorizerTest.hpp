#pragma once
#include "../Test.hpp"
#include "../../include/AlgebraSyntaxTree.hpp"

class FactorizerTest : public Test
{
    AST::Config::FactoringSettings settings;

    virtual TestResult performTest(const std::string& input, const std::string& expected) const override
    {
        AST::AlgebraExpression t1(input);
        AST::AlgebraExpression t2(expected);

        t2.compress();
        // make t2 as simple as possible to strip out syntax fluff and alike

        t1.factorize(settings);
        // factorize

        return {t1.equals(t2),t1.toString(),t2.toString()};
    }

public:
    virtual std::string getName() const override {return "Factorizer Test";}

    void setFactoringSettings(const AST::Config::FactoringSettings settings){this->settings = settings;};

};