#include "../../include/Equation.hpp"
#include "../../src/AST/include/Utilities.hpp"
namespace AST
{
void NumberEquation::peelLayerFor(ScalarNodePtr node, bool leftSide)
{
    auto& side = leftSide? lhs:rhs;
    auto& otherSide = leftSide? rhs:lhs;
    
    auto root = side.getRoot();
    
    if(!root->owns(node))
        return; // nothing to do

    if(root == node)
        return; // finished

    auto op = SoftCasting::toOperator<NodeKind::Number>(root);
    if(!op)
        return; // hit a symbol that isn't an operator, though this shouldnt happen since root owns node and is not node itself

    static auto extractOwned = [](ScalarNodePtr toFind, vector<ScalarNodePtr>& out) -> ScalarNodePtr
    {
        ScalarNodePtr found = nullptr;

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


    ScalarNodePtr found = nullptr;

    auto argCopy = op->getArgumentsCopy<NodeKind::Number>();
    found = extractOwned(node,argCopy);
    if(!found) return;

    ScalarOpPtr inverse = op->getDefinition()->buildInverseOf<NodeKind::Number>(context.nodeFactory.getWithArguments<NodeKind::Number>(op,argCopy),context);
    if(!inverse)
        return; // can't invert this operation

    side.setRoot(found,context);
    ScalarOpPtr newRoot = context.nodeFactory.getWithArguments<NodeKind::Number>(op,{otherSide.getRoot(),inverse});
    otherSide.setRoot(newRoot,context);

    side.compress();
    otherSide.compress();
}

std::set<NumberEquation> NumberEquation::solveStep(ScalarNodePtr node, NumberEquation& equation)
{
    std::set<NumberEquation> solutionSet;
    
    ScalarNodePtr lhsSnapshot = equation.lhs.getRoot();
    auto op = SoftCasting::toOperator(lhsSnapshot);

    // base case: root operation is exponentiation, try to root both sides
    if(op && op->is<Exponentiate>())
    {
        if(auto ratExp = SoftCasting::toRational(op->getArgument(1)))
        {
            InfInt numerator = ratExp->getNumerator();
            auto inverseNode = equation.context.nodeFactory.makeNumber(InfRational(1,numerator));
            auto rhsRaisedToInverse = equation.context.nodeFactory.makeOperator<NodeKind::Number>("^",{equation.rhs.getRoot(),inverseNode});

            if(ratExp->isInteger())
            {
                //principal root branch
                solutionSet.insert(NumberEquation(op->getArgument<NodeKind::Number>(0),OperatorNode::simplify(rhsRaisedToInverse,equation.context),equation.context));
        
                // if the numerator is 2, solve the negative branch too
                if(numerator == 2)
                {
                    auto negated = equation.context.nodeFactory.makeOperator<NodeKind::Number>("*",{NodeFactory::NegOne(),rhsRaisedToInverse});
                    solutionSet.insert(NumberEquation(op->getArgument<NodeKind::Number>(0),OperatorNode::simplify(negated,equation.context),equation.context));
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
    auto inverse = equation.context.nodeFactory.makeOperator<NodeKind::Number>("*",{NodeFactory::NegOne(),equation.rhs.getRoot()});

    equation.rhs.setRoot(NodeFactory::Zero(),equation.context);
    equation.lhs.setRoot(equation.context.nodeFactory.makeOperator<NodeKind::Number>("+",{equation.lhs.getRoot(),inverse}),equation.context);

    // force both sides into cannonical expanded form
    
    equation.lhs.compress();
    equation.rhs.cannonize(); // rhs is now zero
    
    // try to abuse the zero product property
    equation.lhs.factorize();
    
    lhsSnapshot = equation.lhs.getRoot();
    op = SoftCasting::toOperator(lhsSnapshot);

    if(op && op->is<Multiply>())
    {
        for(const auto& term:op->getArguments<NodeKind::Number>())
        {
            NumberEquation eq(term,equation.rhs.getRoot(),equation.context);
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

    return solutionSet;
}

std::set<NumberEquation> NumberEquation::solveFor(ScalarNodePtr node, const NodeContext &origin, NumberEquation equation)
{

    if(origin.nodeFactory != equation.context.nodeFactory)
        node = (ScalarNodePtr)(equation.context.nodeFactory.copyFrom(origin.nodeFactory,node).get());
    
    // normalize the input
    equation.lhs.cannonize();
    equation.rhs.cannonize();

    std::set<NumberEquation> res = solveStep(node,equation);
    int count = 0;
    do
    {
        auto snapshot = res;
        res.clear();
        for(auto subEquation:snapshot)
        {
            std::set<NumberEquation> subset = solveStep(node,subEquation);
            res.merge(subset);
        }

        if(res == snapshot)
            break;
        count++;
    } while (count < Config::MAX_FIXED_POINT_ITERATIONS);
    
    return res;
}

}
