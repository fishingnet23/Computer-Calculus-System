#pragma once
#include "AlgebraSyntaxTree.hpp"
#include "Equation.hpp"

namespace CAS
{
static std::string getRawParsed(const std::string& expression, bool returnLatex = false, AST::LaTeXSettings settings = {})
{
    try
    {
        AST::NodeFactory factory;
        AST::NodeContext context{factory};
        AST::AlgebraExpression expr(expression, context);

        if(returnLatex)
            return expr.toLaTeX(settings);
        else
            return expr.toString();
    }
    catch (const std::runtime_error& e)
    {   
        if(returnLatex)
            return "\\textrm{"+std::string(e.what())+"}"; 
        else
            return e.what();
    }
}

static std::string cannonicalize(const std::string& expression, bool returnLatex = false, AST::LaTeXSettings settings = {})
{
    try
    {
        AST::NodeFactory factory;
        AST::NodeContext context{factory};
        AST::AlgebraExpression expr(expression, context);

        expr.cannonize();

        if(returnLatex)
            return expr.toLaTeX(settings);
        else
            return expr.toString();
    }
    catch (const std::runtime_error& e)
    {   
        if(returnLatex)
            return "\\textrm{"+std::string(e.what())+"}"; 
        else
            return e.what();
    }
}

static std::string factor(const std::string& expression, bool returnLatex = false, AST::LaTeXSettings settings = {})
{ 
    try
    {
        AST::NodeFactory factory;
        AST::NodeContext context{factory};
        AST::AlgebraExpression expr(expression, context);

        expr.cannonize();
        expr.factorize({true,false});

        if(returnLatex)
            return expr.toLaTeX(settings);
        else
            return expr.toString();
    }
    catch (const std::runtime_error& e)
    {   
        if(returnLatex)
            return "\\textrm{"+std::string(e.what())+"}"; 
        else
            return e.what();
    }
}

}