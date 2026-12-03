#pragma once
#include "Test.hpp"
#include "../include/AlgebraSyntaxTree.hpp"


class ASTTest : public Test
{
protected:
    const AST::NodeContext& context;

public:

    ASTTest(const AST::NodeContext& context):context(context){}
};
