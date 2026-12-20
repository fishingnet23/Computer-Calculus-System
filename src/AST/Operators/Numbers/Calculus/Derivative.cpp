#include "../../../include/NodeFactory.hpp"
#include "Derivative.hpp"
#include "../Core/Add.hpp"
#include "../Core/Multiply.hpp"
#include "../Core/Exponentiate.hpp"
#include "../Trigonometry/Sin.hpp"
#include "../Trigonometry/Cos.hpp"

#include <algorithm>
#include <set>

namespace AST
{

static void retrieveArguments(const ScalarOpPtr& derivative ,ScalarNodePtr& outFunction, ScalarSymbolPtr& outRespectTo)
{
    const auto& arguments = derivative->getArguments<NodeKind::Number>();
    if(arguments.size() != 2)
        throw std::runtime_error("Malformed differentiation! Cannot differentiate without both an operand and a function to differentiate with respect to!");

    outFunction = arguments[0];
    outRespectTo = SoftCasting::toSymbol<NodeKind::Number>(arguments[1]);

    if(!outRespectTo || outRespectTo->isConstant())
        throw std::runtime_error("Malformed differentiation! Cannot differentiate with respect to a constant!");


}

Derivative::Derivative():mode(DiffMode::IMPLICIT),OpDefinition({OpProperty::RIGHT_ASSOCIATIVE, OpProperty::FUNCTIONAL_MAPPING}){}

Derivative::Derivative(DiffMode mode):mode(mode),OpDefinition({OpProperty::RIGHT_ASSOCIATIVE, OpProperty::FUNCTIONAL_MAPPING}){}

ScalarNodePtr AST::Derivative::simplify(ScalarOpPtr opNode,const NodeContext& context) const
{
    const auto& arguments = opNode->getArguments();

    ScalarNodePtr function;
    ScalarSymbolPtr withRespectTo;
    retrieveArguments(opNode,function,withRespectTo);


    return opNode;
}

ScalarNodePtr AST::Derivative::expand(ScalarOpPtr opNode,const NodeContext& context) const
{

    ScalarNodePtr operand;
    ScalarSymbolPtr withRespectTo;
    retrieveArguments(opNode,operand,withRespectTo);

    ScalarOpPtr function = SoftCasting::toOperator<NodeKind::Number>(operand);

    if(!function || !withRespectTo) // there is nothing to expand, or the operator is just malformed
        return opNode;

    if(function->is<Add>()) // first property of linearity, d/dx(u+w) = d/dx(x) + d/dx(y)
    {
        const auto& innerArgs = function->getArguments<NodeKind::Number>();
        vector<ScalarNodePtr> newArgs;
        newArgs.reserve(innerArgs.size());
        for(const auto& arg:innerArgs)
        {
            newArgs.push_back(context.nodeFactory.makeOperator<NodeKind::Number>(getName(),{arg,withRespectTo})); 
        }
        function = context.nodeFactory.getWithArguments<NodeKind::Number>(function,newArgs);
        return OperatorNode::expand<NodeKind::Number>(function,context); // keep expanding
    }

    if(function->is<Exponentiate>())
    // general exponent rule, I didn't learn this one in school
    // I wondered if there was a rule for a general exponentiation u^v, where u and v are both functions of x,
    // and it is: d/dx(u^v) = v * u^(v-1) * d/dx(u) + u^v * ln(u) * d/dx(v)
    {
        auto base = function->getArgument<NodeKind::Number>(0);
        auto exp = function->getArgument<NodeKind::Number>(1);

        auto exponentMinusOne = context.nodeFactory.makeOperator<NodeKind::Number>("+",{context.nodeFactory.makeNumber(-1),exp}); // exp-1
        
        auto powerRule = context.nodeFactory.makeOperator<NodeKind::Number>("*", // d/dx(u^n) = n * x^(n-1) * d/dx(u), the power rule where n is a constant and u is a function of x
            {
            exp, 
            context.nodeFactory.makeOperator<NodeKind::Number>("^",{base,exponentMinusOne}),
            context.nodeFactory.makeOperator<NodeKind::Number>(getName(),{base,withRespectTo})
            });
        
        auto exponentiationRule = context.nodeFactory.makeOperator<NodeKind::Number>("*", { // d/dx(n^v) = n^v * ln(n) * d/dx(v), the exponentiation rule where n is a constant and v is a function of x
            function,
            context.nodeFactory.makeOperator<NodeKind::Number>("ln", {base}),
            context.nodeFactory.makeOperator<NodeKind::Number>(getName(),{exp,withRespectTo}) 
        });

        auto combined = context.nodeFactory.makeOperator<NodeKind::Number>("+",vector<ScalarNodePtr>{powerRule,exponentiationRule});
        return OperatorNode::expand<NodeKind::Number>(combined,context); // keep expanding
    }
    else if(function->is<Multiply>()) 
    // good old product rule, unlike what I learned in school, it can be applied even on something like 5x
    // but since multiplication is flattened, I use the n-ary product rule
    // d/dx(u*v*w...) = d/dx(u)*v*w + u*d/dx(v)*w + u*v*d/dx(u) ...
    {
        const auto& innerArgs = function->getArguments<NodeKind::Number>();
        vector<ScalarNodePtr> termsToAdd;
        termsToAdd.reserve(innerArgs.size());


        for(size_t i=0;i<innerArgs.size();i++)
        {
            auto newArgs = function->getArgumentsCopy<NodeKind::Number>(); // not the original function's args, a temp copy of the vector itself

            auto i_thTerm = function->getArgument<NodeKind::Number>(i);
            newArgs[i] = context.nodeFactory.makeOperator<NodeKind::Number>(getName(), {i_thTerm,withRespectTo});
            auto newMulOp = context.nodeFactory.getWithArguments<NodeKind::Number>(function,newArgs); // don't overrite the old function reference
            termsToAdd.push_back(newMulOp);
        }

        auto addition = context.nodeFactory.makeOperator<NodeKind::Number>("+",termsToAdd);
        return OperatorNode::expand<NodeKind::Number>(addition,context);
    }



    // general chain rule for when applicable
    ScalarNodePtr outerDerivative = nullptr;
    ScalarNodePtr innerArgument = nullptr;

    if(function->getArguments<NodeKind::Number>().size() == 1)
    {
        innerArgument = function->getArgument<NodeKind::Number>(0);

        if(function->is<Sin>())
        {
            // d/du(sin(u)) = cos(u)
            outerDerivative = context.nodeFactory.makeOperator<NodeKind::Number>("cos", {innerArgument});
        }
        else if(function->is<Cos>())
        {
            // d/du(cos(u)) = -1 * sin(u)
            auto sinNode = context.nodeFactory.makeOperator<NodeKind::Number>("sin", {innerArgument});
            outerDerivative = context.nodeFactory.makeOperator<NodeKind::Number>("*", {context.nodeFactory.makeNumber(-1), sinNode});
        }
    }

    if(function->is<Logarithm>()) // d/dx(log(x,u)) = d/dx(ln(x)/ln(u))
    {
        innerArgument = function->getArgument<NodeKind::Number>(0);
        auto baseNode = function->getArgument<NodeKind::Number>(1); 
        
        if(baseNode == context.nodeFactory.makeNumberFromLiteral("e"))
        {
            // base case, d/dx(ln(x)) = 1/x
            outerDerivative = context.nodeFactory.makeOperator<NodeKind::Number>("^", {innerArgument, context.nodeFactory.makeNumber(-1)});
        }
        else
        {
            // change of base, log(x,u) = ln(x)/ln(u)
            auto lnArg = context.nodeFactory.makeOperator<NodeKind::Number>("ln", {innerArgument});
            auto lnBaseInv = context.nodeFactory.makeOperator<NodeKind::Number>("^", {
                context.nodeFactory.makeOperator<NodeKind::Number>("ln", {baseNode}),
                context.nodeFactory.makeNumber(-1)
            });

            auto rewritten = context.nodeFactory.makeOperator<NodeKind::Number>("*", {lnArg, lnBaseInv});
            auto newDeriv = context.nodeFactory.makeOperator<NodeKind::Number>(getName(), {rewritten, withRespectTo});
            return OperatorNode::expand<NodeKind::Number>(newDeriv,context); // branch out from regular chain rule since this step is just a rewrite
        }
    }

    if(outerDerivative && innerArgument) // automatic chain rule when applicable
    {
        auto innerDerivative = context.nodeFactory.makeOperator<NodeKind::Number>(getName(), {innerArgument, withRespectTo});

        // f'(u) * d/dx(u)
        auto fullChainRuleTree = context.nodeFactory.makeOperator<NodeKind::Number>("*", {outerDerivative, innerDerivative});

        // keep expanding
        return OperatorNode::expand<NodeKind::Number>(fullChainRuleTree,context);
    }


    return opNode; // fallback
}

ScalarNodePtr AST::Derivative::localCollapseStructure(ScalarOpPtr opNode,const NodeContext& context) const
{
    const auto& arguments = opNode->getArguments<NodeKind::Number>();

    if(arguments.size() != 2)
        throw std::runtime_error("Malformed differentiation! Cannot differentiate without both an operand and a variable to differentiate with respect to!");

    const auto& function = arguments[0];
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
        else if(mode == DiffMode::PARTIAL && !SoftCasting::toOperator<NodeKind::Number>(withRespectTo) && !variable->owns(withRespectTo))
            return context.nodeFactory.Zero();
    }
    
    if(auto g = SoftCasting::toOperator<NodeKind::Number>(withRespectTo)) //  employ the chain rule: df/dg = (df/dx)/(dg/dx)
    {
        auto g_dependencies = g->getDescendantsAsSet<NodeKind::Number>([](ScalarNodePtr node){auto var = SoftCasting::toVariable(node);return var != nullptr && !var->isConstant();});
        
        if(g_dependencies.size() > 1 && mode == DiffMode::PARTIAL)
            throw std::runtime_error("Partial differentiation must not have a multivariate expression in the denominator!");
        
        if(auto x = SoftCasting::toVariable(function); x && g->owns(x)) // differentiate with respect to the variable specifically
        {
            auto dxdx = NodeFactory::One();
            auto dgdx = context.nodeFactory.makeOperator<NodeKind::Number>(getName(), {g, x});
            return context.nodeFactory.makeOperator<NodeKind::Number>("/", {dxdx, dgdx});
        }
        else if(auto f = SoftCasting::toOperator<NodeKind::Number>(function))
        {
            // check if f contains g directly, if it does, don't collapse anything, let the rest of the pipeline handle it
            if(f->owns(g))
                return opNode;
            
            // otherwise, collect all the variables inside both functions and intersect the sets
            auto f_dependencies = f->getDescendantsAsSet<NodeKind::Number>([](ScalarNodePtr node){auto var = SoftCasting::toVariable(node); return var!=nullptr && !var->isConstant();});

            std::set<ScalarNodePtr> res;
            std::set_intersection(f_dependencies.begin(),f_dependencies.end(),g_dependencies.begin(),g_dependencies.end(), std::inserter(res,res.begin()),Node::canonicalLess);

            if(res.empty())
            {
                if(mode == DiffMode::PARTIAL)
                    return NodeFactory::Zero();
                else
                    return opNode; // cannot decompose further
            }


            ScalarNodePtr x = *res.begin(); // doesnt have to literally be an x node

            auto dfdx = context.nodeFactory.makeOperator<NodeKind::Number>(getName(),{f,x});
            auto dgdx = context.nodeFactory.makeOperator<NodeKind::Number>(getName(),{g,x});

            return context.nodeFactory.makeOperator<NodeKind::Number>("/",{dfdx,dgdx});
        }
    }

    return opNode;
}

std::string AST::Derivative::toString(const ArgRange<NodeKind::Number> &args) const
{
    if(args.size() != 2)
        throw std::runtime_error("Malformed differentiation! ");

    return (std::string)getName() + "(" + args[0]->toString()+","+args[1]->toString()+")";   
}

std::string Derivative::toLaTeX(const ArgRange<NodeKind::Number> &args, const LaTeXSettings &settings) const
{
    if(args.size() != 2)
        throw std::runtime_error("Malformed differentiation! ");

    auto opFunc = SoftCasting::toOperator<NodeKind::Number>(args[0
    ]);
    auto opRespectTo = SoftCasting::toOperator<NodeKind::Number>(args[1]);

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