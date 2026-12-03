#include "../../include/Equation.hpp"
namespace AST
{   

void Equation::isolateVariable(const std::string& variableName)
{
    auto variableSubtree1 = lhs.findVariableNode(variableName);
    auto variableSubtree2 = rhs.findVariableNode(variableName);
    NodePtr variableSubtree = nullptr;
    if (variableSubtree1)
        variableSubtree = variableSubtree1;
    else if (variableSubtree2)
    {
        variableSubtree = variableSubtree2;
        swapSides(*this); // move the variable to the left side
    }
    else
        return; // variable not found
    
    isolateSubTree(variableSubtree);
}

void Equation::applyOperationToBothSides(const std::string& operation, const vector<NodePtr>& otherArgs, size_t treeNewIndex)
{

    // mutatble copies of the otherArgs for each side
    vector<NodePtr> lhsArgs = otherArgs;
    vector<NodePtr> rhsArgs = otherArgs;

    // insert the current side of the equation into the specified index of the arguments for both sides
    lhsArgs.insert(lhsArgs.begin() + treeNewIndex, lhs.getRoot());
    rhsArgs.insert(rhsArgs.begin() + treeNewIndex, rhs.getRoot());

    // create new operator nodes for both sides with the updated arguments
    NodePtr newLHS = context.nodeFactory.makeOperator(operation, lhsArgs);
    NodePtr newRHS = context.nodeFactory.makeOperator(operation, rhsArgs);

    // update the equation with the new sides
    lhs.setRoot(newLHS,context);
    rhs.setRoot(newRHS,context);
}

void Equation::isolateSubTree(NodePtr subtreeRoot)
{
    if (!subtreeRoot)
        return;

    // move all instances of the subtree to the left side
    auto leftRoot = lhs.getRoot();
    auto rightRoot = rhs.getRoot();




}


}
