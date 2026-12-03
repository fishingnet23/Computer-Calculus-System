#include "../../include/NodeFactory.hpp"
#include "Derivative.hpp"
#include <algorithm>
#include <set>

namespace AST
{

static void retrieveArguments(const OpPtr& derivative ,NodePtr& outFunction, SymbolPtr& outRespectTo)
{
    const auto& arguments = derivative->getArguments();
    if(arguments.size() != 2)
        throw std::runtime_error("Malformed differentiation! Cannot differentiate without both an operand and a function to differentiate with respect to!");

    outFunction = arguments[0];
    outRespectTo = SoftCasting::toSymbol(arguments[1]);

    if(!outRespectTo || outRespectTo->isConstant())
        throw std::runtime_error("Malformed differentiation! Cannot differentiate with respect to a constant!");


}

Derivative::Derivative():mode(DiffMode::IMPLICIT),OpDefinition({OpProperty::RIGHT_ASSOCIATIVE, OpProperty::FUNCTIONAL_MAPPING}){}

Derivative::Derivative(DiffMode mode):mode(mode),OpDefinition({OpProperty::RIGHT_ASSOCIATIVE, OpProperty::FUNCTIONAL_MAPPING}){}

NodePtr AST::Derivative::simplify(OpPtr opNode,const NodeContext& context) const
{
    auto& arguments = opNode->getArguments();

    NodePtr function;
    SymbolPtr withRespectTo;
    retrieveArguments(opNode,function,withRespectTo);


    return opNode;
}

NodePtr AST::Derivative::expand(OpPtr opNode,const NodeContext& context) const
{

    NodePtr operand;
    SymbolPtr withRespectTo;
    retrieveArguments(opNode,operand,withRespectTo);

    OpPtr function = SoftCasting::toOperator(operand);

    if(!function || !withRespectTo) // there is nothing to expand, or the operator is just malformed
        return opNode;

    if(function->getName() == "+") // first property of linearity, d/dx(u+w) = d/dx(x) + d/dx(y)
    {
        auto& innerArgs = function->getArguments();
        vector<NodePtr> newArgs;
        newArgs.reserve(innerArgs.size());
        for(const auto& arg:innerArgs)
        {
            newArgs.push_back(context.nodeFactory.makeOperator(getName(),vector<NodePtr>{arg,withRespectTo})); 
        }
        function = context.nodeFactory.getWithArguments(function,newArgs);
        return OperatorNode::expand(function,context); // keep expanding
    }

    if(function->getName() == "^")
    // general exponent rule, I didn't learn this one in school
    // I wondered if there was a rule for a general exponentiation u^v, where u and v are both functions of x,
    // and it is: d/dx(u^v) = v * u^(v-1) * d/dx(u) + u^v * ln(u) * d/dx(v)
    {
        auto base = function->getArgument(0);
        auto exp = function->getArgument(1);

        auto exponentMinusOne = context.nodeFactory.makeOperator("+",{context.nodeFactory.makeNumber(-1),exp}); // exp-1
        
        auto powerRule = context.nodeFactory.makeOperator("*", // d/dx(u^n) = n * x^(n-1) * d/dx(u), the power rule where n is a constant and u is a function of x
            {
            exp, 
            context.nodeFactory.makeOperator("^",{base,exponentMinusOne}),
            context.nodeFactory.makeOperator(getName(),{base,withRespectTo})
            });
        
        auto exponentiationRule = context.nodeFactory.makeOperator("*", { // d/dx(n^v) = n^v * ln(n) * d/dx(v), the exponentiation rule where n is a constant and v is a function of x
            function,
            context.nodeFactory.makeOperator("ln", {base}),
            context.nodeFactory.makeOperator(getName(),{exp,withRespectTo}) 
        });

        auto combined = context.nodeFactory.makeOperator("+",vector<NodePtr>{powerRule,exponentiationRule});
        return OperatorNode::expand(combined,context); // keep expanding
    }
    else if(function->getName() == "*") 
    // good old product rule, unlike what I learned in school, it can be applied even on something like 5x
    // but since multiplication is flattened, I use the n-ary product rule
    // d/dx(u*v*w...) = d/dx(u)*v*w + u*d/dx(v)*w + u*v*d/dx(u) ...
    {
        auto& innerArgs = function->getArguments();
        vector<NodePtr> termsToAdd;
        termsToAdd.reserve(innerArgs.size());


        for(size_t i=0;i<innerArgs.size();i++)
        {
            auto newArgs = function->getArguments(); // not the original function's args, a temp copy of the vector itself

            auto i_thTerm = function->getArgument(i);
            newArgs[i] = context.nodeFactory.makeOperator(getName(), {i_thTerm,withRespectTo});
            auto newMulOp = context.nodeFactory.getWithArguments(function,newArgs); // don't overrite the old function reference
            termsToAdd.push_back(newMulOp);
        }

        auto addition = context.nodeFactory.makeOperator("+",termsToAdd);
        return OperatorNode::expand(addition,context);
    }



    // general chain rule for when applicable
    NodePtr outerDerivative = nullptr;
    NodePtr innerArgument = nullptr;

    if(function->getArguments().size() == 1)
    {
        innerArgument = function->getArgument(0);
        const std::string& opName = function->getName();

        if(opName == "sin")
        {
            // d/du(sin(u)) = cos(u)
            outerDerivative = context.nodeFactory.makeOperator("cos", {innerArgument});
        }
        else if(opName == "cos")
        {
            // d/du(cos(u)) = -1 * sin(u)
            auto sinNode = context.nodeFactory.makeOperator("sin", {innerArgument});
            outerDerivative = context.nodeFactory.makeOperator("*", {context.nodeFactory.makeNumber(-1), sinNode});
        }
    }

    if(function->getName() == "log") // d/dx(log(x,u)) = d/dx(ln(x)/ln(u))
    {
        innerArgument = function->getArgument(0);
        auto baseNode = function->getArgument(1); 
        
        if(baseNode == context.nodeFactory.makeNumberFromLiteral("e"))
        {
            // base case, d/dx(ln(x)) = 1/x
            outerDerivative = context.nodeFactory.makeOperator("^", {innerArgument, context.nodeFactory.makeNumber(-1)});
        }
        else
        {
            // change of base, log(x,u) = ln(x)/ln(u)
            auto lnArg = context.nodeFactory.makeOperator("ln", {innerArgument});
            auto lnBaseInv = context.nodeFactory.makeOperator("^", {
                context.nodeFactory.makeOperator("ln", {baseNode}),
                context.nodeFactory.makeNumber(-1)
            });

            auto rewritten = context.nodeFactory.makeOperator("*", {lnArg, lnBaseInv});
            auto newDeriv = context.nodeFactory.makeOperator(getName(), {rewritten, withRespectTo});
            return OperatorNode::expand(newDeriv,context); // branch out from regular chain rule since this step is just a rewrite
        }
    }

    if(outerDerivative && innerArgument) // automatic chain rule when applicable
    {
        auto innerDerivative = context.nodeFactory.makeOperator(getName(), {innerArgument, withRespectTo});

        // f'(u) * d/dx(u)
        auto fullChainRuleTree = context.nodeFactory.makeOperator("*", {outerDerivative, innerDerivative});

        // keep expanding
        return OperatorNode::expand(fullChainRuleTree,context);
    }


    return opNode; // fallback
}

NodePtr AST::Derivative::localCollapseStructure(OpPtr opNode,const NodeContext& context) const
{
    auto& arguments = opNode->getArguments();

    if(arguments.size() != 2)
        throw std::runtime_error("Malformed differentiation! Cannot differentiate without both an operand and a variable to differentiate with respect to!");

    auto& function = arguments[0];
    auto withRespectTo = SoftCasting::toSymbol(arguments[1]);

    if(!withRespectTo)
        throw std::runtime_error("Malformed differentiation! Cannot differentiate to a non function! ");
    auto constant = SoftCasting::toNumber(function);
    // d/dx(c) = 0, for all c which are complex numbers
    if(constant)
        return context.nodeFactory.Zero();
    
    if(auto variable = SoftCasting::toSymbol(function)) // d/dx(x) = 1, for all x
    {
        if(variable == withRespectTo)
            return context.nodeFactory.One();
        // ∂/∂x(u) = 0, for all atomic variables u
        else if(mode == DiffMode::PARTIAL && !SoftCasting::toOperator(withRespectTo) && !variable->owns(withRespectTo))
            return context.nodeFactory.Zero();
    }
    
    if(auto g = SoftCasting::toOperator(withRespectTo)) //  employ the chain rule: df/dg = (df/dx)/(dg/dx)
    {
        auto g_dependencies = g->getDescendantsAsSet([](NodePtr node){auto var = SoftCasting::toVariable(node);return var != nullptr && !var->isConstant();});
        
        if(g_dependencies.size() > 1 && mode == DiffMode::PARTIAL)
            throw std::runtime_error("Partial differentiation must not have a multivariate expression in the denominator!");
        
        if(auto x = SoftCasting::toVariable(function); x && g->owns(x)) // differentiate with respect to the variable specifically
        {
            auto dxdx = NodeFactory::One();
            auto dgdx = context.nodeFactory.makeOperator(getName(), {g, x});
            return context.nodeFactory.makeOperator("/", {dxdx, dgdx});
        }
        else if(auto f = SoftCasting::toOperator(function))
        {
            // check if f contains g directly, if it does, don't collapse anything, let the rest of the pipeline handle it
            if(f->owns(g))
                return opNode;
            
            // otherwise, collect all the variables inside both functions and intersect the sets
            auto f_dependencies = f->getDescendantsAsSet([](NodePtr node){auto var = SoftCasting::toVariable(node); return var!=nullptr && !var->isConstant();});

            std::set<NodePtr> res;
            std::set_intersection(f_dependencies.begin(),f_dependencies.end(),g_dependencies.begin(),g_dependencies.end(), std::inserter(res,res.begin()),Node::canonicalLess);

            if(res.empty())
            {
                if(mode == DiffMode::PARTIAL)
                    return NodeFactory::Zero();
                else
                    return opNode; // cannot decompose further
            }


            auto x = *res.begin(); // doesnt have to literally be an x node

            auto dfdx = context.nodeFactory.makeOperator(getName(),{f,x});
            auto dgdx = context.nodeFactory.makeOperator(getName(),{g,x});

            return context.nodeFactory.makeOperator("/",{dfdx,dgdx});
        }
    }

    return opNode;
}

std::string AST::Derivative::toString(const vector<NodePtr> &args) const
{
    if(args.size() != 2)
        throw std::runtime_error("Malformed differentiation! ");

    return getName() + "(" + args[0]->toString()+","+args[1]->toString()+")";   
}

std::string Derivative::toLaTeX(const vector<NodePtr> &args, const LaTeXSettings &settings) const
{
    if(args.size() != 2)
        throw std::runtime_error("Malformed differentiation! ");

    auto opFunc = SoftCasting::toOperator(args[0
    ]);
    auto opRespectTo = SoftCasting::toOperator(args[1]);

    auto funcLatex = args[0]->toLaTeX(settings);
    auto respectLatex = args[1]->toLaTeX(settings);

    std::string symbol = mode == DiffMode::PARTIAL? "\\partial" : "d";

    if(opFunc && opRespectTo)
        return "\\frac{"+symbol+"}{"+symbol+"\\left(" + respectLatex + "\\right)}\\left("+funcLatex + "\\right)";
    else if(opFunc)
        return "\\frac{"+symbol+"}{"+symbol+" " + respectLatex + "}\\left("+funcLatex + "\\right)";
    else if(opRespectTo)
        return "\\frac{"+symbol+"}{"+symbol+"\\left(" + respectLatex + "\\right)}{"+funcLatex+"}";
    else
        return "\\frac{"+symbol+" "+funcLatex+"}{"+symbol+" "+ respectLatex + "}";
    
}
}