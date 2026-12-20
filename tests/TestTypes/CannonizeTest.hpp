#pragma once
#include "../ASTTest.hpp"
#include "../../include/AlgebraSyntaxTree.hpp"


template <AST::NodeKind K>
class CanonizeTest : public ASTTest
{
    bool strict = false;


    virtual TestResult performTest(const std::string& input, const std::string& expected) const override
    {
        AST::AlgebraExpression<K> t1(input,context);
        AST::AlgebraExpression<K> t2(expected,context);

        t1.cannonize();
        
        if(strict)
            t2.unify(); // only force it into a standard form
        else
            t2.cannonize(); // normalize t2, it's reliant on the thing we are testing, but the key is that the two expressions represent the same thing.
        
        return {t1.identical(t2),std::move(t1.toString()),std::move(t2.toString())};
    }
public:
    virtual std::string getName() const override {return "Cannonize Test {Kind: " + AST::NodeKindHelper::toString(K) + "}";}
    CanonizeTest(const AST::NodeContext& context,bool strict = false):ASTTest(context),strict(strict){}
};