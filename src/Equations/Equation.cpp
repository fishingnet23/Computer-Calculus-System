#include "../../include/Equation.hpp"
#include "../../src/AST/include/Utilities.hpp"
namespace AST
{
void Equation::peelLayerFor(NodePtr node, bool leftSide)
{
    auto& side = leftSide? lhs:rhs;
    auto& otherSide = leftSide? rhs:lhs;
    
    auto root = side.getRoot();
    
    if(!root->owns(node))
        return; // nothing to do

    if(root == node)
        return; // finished

    auto op = SoftCasting::toOperator(root);
    if(!op)
        return; // hit a symbol that isn't an operator, though this shouldnt happen since root owns node and is not node itself

    static auto extractOwned = [](NodePtr toFind, vector<NodePtr>& out) -> NodePtr
    {
        NodePtr found = nullptr;

        for (auto it = out.begin(); it != out.end(); )
        {
            if ((*it)->owns(toFind))
            {
                if (found != nullptr)
                    return nullptr;

                found = *it;
                it = out.erase(it);
            }
            else
            {
                ++it;
            }
        }
        return found;
    };


    NodePtr found = nullptr;

    auto argCopy = op->getArguments();
    found = extractOwned(node,argCopy);
    if(!found) return;

    auto inverse = op->getDefinition()->buildInverseOf(context.nodeFactory.getWithArguments(op,argCopy),context);
    if(!inverse)
        return; // can't invert this operation

    side.setRoot(found,context);
    otherSide.setRoot(context.nodeFactory.getWithArguments(op,{otherSide.getRoot(),inverse}),context);

    side.compress();
    otherSide.compress();
}

std::set<Equation> Equation::solveStep(NodePtr node, Equation& equation)
{
    std::set<Equation> solutionSet;
    std::cout << "START STEP: " << equation.toString() << std::endl;
    
    NodePtr lhsSnapshot = equation.lhs.getRoot();
    auto op = SoftCasting::toOperator(lhsSnapshot);

    // base case: root operation is exponentiation, try to root both sides
    if(op && op->getName() == "^")
    {
        if(auto ratExp = SoftCasting::toRational(op->getArgument(1)))
        {
            InfInt numerator = ratExp->getNumerator();
            auto inverseNode = equation.context.nodeFactory.makeNumber(InfRational(1,numerator));
            auto rhsRaisedToInverse = equation.context.nodeFactory.makeOperator("^",{equation.rhs.getRoot(),inverseNode});

            if(ratExp->isInteger())
            {
                //principal root branch
                solutionSet.insert(Equation(op->getArgument(0),OperatorNode::simplify(rhsRaisedToInverse,equation.context),equation.context));
        
                // if the numerator is 2, solve the negative branch too
                if(numerator == 2)
                {
                    auto negated = equation.context.nodeFactory.makeOperator("*",{NodeFactory::NegOne(),rhsRaisedToInverse});
                    solutionSet.insert(Equation(op->getArgument(0),OperatorNode::simplify(negated,equation.context),equation.context));
                }

                // handle complex branches later
            }
        }
        return solutionSet;
    }

    if(equation.lhs.getRoot() == node)
    {
        solutionSet.insert(equation);
        return solutionSet;
    }

    // get it in = 0  form
    auto inverse = equation.context.nodeFactory.makeOperator("*",{NodeFactory::NegOne(),equation.rhs.getRoot()});

    equation.rhs.setRoot(NodeFactory::Zero(),equation.context);
    equation.lhs.setRoot(equation.context.nodeFactory.makeOperator("+",{equation.lhs.getRoot(),inverse}),equation.context);

    // force both sides into cannonical expanded form
    
    equation.lhs.compress();
    equation.rhs.cannonize(); // rhs is now zero
    
    // try to abuse the zero product property
    equation.lhs.factorize();
    
    lhsSnapshot = equation.lhs.getRoot();
    op = SoftCasting::toOperator(lhsSnapshot);

    if(op && op->getName() == "*")
    {
        for(const auto& term:op->getArguments())
        {
            Equation eq(term,equation.rhs.getRoot(),equation.context);
            if(term->owns(node))
                solutionSet.insert(eq);
        }
    
    }
    else
    { // final base case after everything didn't work, peel away linear layers
        int count = 0;
        do
        {
            lhsSnapshot = equation.lhs.getRoot();
            equation.peelLayerFor(node);
            count++;
        }
        while(equation.lhs.getRoot() != lhsSnapshot && Config::MAX_FIXED_POINT_ITERATIONS > count);
        
        solutionSet.insert(equation);
    }
   

    for(const auto& branch:solutionSet)
        std::cout << "BRANCH STEP: " << branch.toString() << std::endl;


    return solutionSet;
}

Equation::Equation(const std::string &equation, const NodeContext &context):context(context),lhs(context),rhs(context)
{
    size_t index = equation.find('=');

    if(index == std::string::npos)
        throw std::runtime_error("Malformed equation! ");

    std::string left = equation.substr(0,index);
    std::string right = equation.substr(index+1,equation.size());
    
    lhs.rebuildFrom(left);
    rhs.rebuildFrom(right);
}

std::set<Equation> Equation::solveFor(NodePtr node, const NodeContext &origin, Equation equation)
{

    if(origin.nodeFactory != equation.context.nodeFactory)
        node = equation.context.nodeFactory.copyFrom(origin.nodeFactory,node);
    
    // normalize the input
    equation.lhs.cannonize();
    equation.rhs.cannonize();

    std::set<Equation> snapshot;
    std::set<Equation> res = solveStep(node,equation);
    int count = 0;
    do
    {
        snapshot = res;
        res.clear();
        for(auto subEquation:snapshot)
        {
            std::set<Equation> subset = solveStep(node,subEquation);
            res.merge(subset);
        }

        count++;
    } while (res!=snapshot && count < Config::MAX_FIXED_POINT_ITERATIONS);
    
    return res;
}

}
