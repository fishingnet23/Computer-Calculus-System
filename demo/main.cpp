#include <iostream>
#include "../include/Equation.hpp"
#include "../src/AST/include/Utilities.hpp"

#include <sstream>


// good test cases
// 7/3*x^5 - 11*x^4 + 1/2*x^5 + 13*x^2 - 4/5*x^3 + 9*x^4 - 22/7*x + 15*x^2 - 6*x^5 + 1/8*x^3 - 14*x + 19
// (x^2 - x^2) + 3x^2(x^0 + 4) - 15x^2
// 1 / 2x / 3x^2 / (1 / 4x)
// sin(x) / cos(x) -x ^ 0 * sin(x) / cos(x)
// x - -2x^2 - (3x^2 - -x)

AST::AlgebraExpression<> promptUserForExpression(const AST::NodeContext& context)
{
    std::cout<<"Enter a math expression in calculator language (example: 5x^2 + cos(x) + 5) : "<<std::endl;
    std::string expression;
    std::getline(std::cin, expression);
    std::cout <<"raw input: " << expression<<std::endl;
    AST::AlgebraExpression<> tree(context);
    try
    {   
        tree.rebuildFrom(expression);
        std::cout << "raw AST: " << tree.postfixNotation() << std::endl;
        tree.cannonize();
    }
    catch(const std::exception& e)
    {
        std::cout << "Error when building AST from text: " << e.what() << std::endl;
        return AST::AlgebraExpression<>("0",context); // default
    }

    return tree;
}





void factorize(AST::AlgebraExpression<>& tree)
{
    std::cout << "PRE FACTORIZATION: " << tree.toString() << std::endl;

    tree.factorize({true,false});

    std::cout << "FACTORED: " << tree.toString() << std::endl;
    std::cout << "FACTORED PREFIX: " << tree.prefixNotation() << std::endl;
    std::cout << "FACTORED POSTFIX: " << tree.postfixNotation() << std::endl;
    std::cout << "FACTORED LATEX: " << tree.toLaTeX() << std::endl;

}

void cannonicalize(AST::AlgebraExpression<>& tree)
{
    std::cout << "PRE STANDARDIZATION: " << tree.toString() << std::endl;

    tree.cannonize();

    std::cout << "STANDARDIZED FORM: " << tree.toString() << std::endl;
}

void keepEvaluating(const AST::AlgebraExpression<>& tree)
{    
    std::cout << "Expression to evaluate: " << tree.toString() << std::endl;
    std::cout << "Enter variables and values separated by '=' and ';' (or 'exit' to quit): " << std::endl;
    
    do
    {
        std::string vars;
        std::getline(std::cin, vars);
        
        vars = AST::Utilities::stripWhitespace(vars);
        if(vars == "exit")
            break;
        if(vars.empty())
            continue;
        
        AST::vector<std::string> tokens;
        std::stringstream ss(vars);
        std::string token;

        
        while (std::getline(ss, token, '=')) {
            tokens.push_back( AST::Utilities::stripWhitespace(token));
            
            if (std::getline(ss, token, ';')) {
                tokens.push_back(AST::Utilities::stripWhitespace(token));
            }
        }
        try
        {
            AST::Environment env(tokens,tree.getContext());
            auto subbed = tree.substituteEnvironment(env);
            std::cout << tree.toString() << "=> " << subbed.toString() << std::endl;
            std::cout << "Floating Point: " << subbed.approximate().str() << std::endl;
        }
        catch(const std::exception& e)
        {
            std::cout << "Error when evaluating AST with the environment given: " << e.what() << std::endl;
        }
        std::cout << "\n\n Next: ";
    } while(true);
}


int promptForOption()
{
    
    std::cout << "\n\n";
    std::cout << "What would you like to do? " << std::endl;
    std::cout << "0 - Exit" << std::endl;
    std::cout << "1 - Enter a new expression" << std::endl;
    std::cout << "2 - Evaluate the current expression" << std::endl;
    std::cout << "3 - Factorize the current expression" << std::endl;
    std::cout << "4 - Defactorize the current expression" << std::endl;
    std::cout << "5 - Solve an equation" << std::endl;
    std::cout << "Enter your choice: ";
    int option;

    std::cin >> option;
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::cout << "\n"<<std::endl;
    return option;
}

void keepSolving(AST::NodeContext& context)
{
    std::cout << "Enter an equation: (expression seperated by an '=' sign)"<<std::endl;

    try
    {
        std::string eqString;
        std::getline(std::cin,eqString);
        AST::NumberEquation equation(eqString,context);
        std::cout << "Parsed equation: " << equation.toString() << std::endl;
        std::cout << "Solve for: ";

        std::string solveForString;
        std::getline(std::cin,solveForString);

        AST::ScalarNodePtr x = AST::Parser<AST::NodeKind::Number>(solveForString).buildAST(context);

        std::set<AST::NumberEquation> results = AST::NumberEquation::solveFor(x,context,equation);

        int count = 1;
        for(const auto& eq:results)
        {
            std::cout << "Solution #" + std::to_string(count) + " to the equation: " << eq.toString() << std::endl;
            count++;
        }
    }
    catch(const std::exception& e)
    {
        std::cerr << e.what() << '\n';
    }
    
}

int main() 
{
    #ifdef NDEBUG
        std::cout << "BUILD: RELEASE (NDEBUG defined)\n";
    #else
        std::cout << "BUILD: DEBUG (no optimizations)\n";
    #endif

    AST::NodeFactory factory; // demo wide NodeFactory

    AST::NodeContext context
    {
        factory
    };

    context.factoringSettings = {true,false};


    AST::AlgebraExpression<> tree(context);
    do
    {
        int option = promptForOption();
        if(option == 0)
            break;
        else if(option == 1)
        {
            auto res = promptUserForExpression(context);
            tree.setRoot(res.getRoot(),res.getContext());
            std::cout <<"FINAL OUTPUT IN POSTFIX: " <<tree.postfixNotation() << std::endl;
            std::cout <<"FINAL OUTPUT IN PREFIX: " <<tree.prefixNotation() << std::endl;
            std::cout <<"FINAL OUTPUT IN LATEX: " << tree.toLaTeX() << std::endl;
            std::cout <<"FINAL OUTPUT: " << tree.toString() << std::endl;

        }
        else if(option == 2)
        {
            keepEvaluating(tree);
        }
        else if(option == 3)
        {
            factorize(tree);
        }
        else if(option == 4)
        {
            cannonicalize(tree);
        }
        else if(option == 5)
        {
            keepSolving(context);
        }
    }
    while(true);

    std::cout << "Thank you for testing the program!" << std::endl;

    return 0;
}



