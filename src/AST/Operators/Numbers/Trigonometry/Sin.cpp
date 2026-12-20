#include "../../../include/NodeFactory.hpp"
#include "Sin.hpp"
#include "TrigHelper.hpp"
namespace AST
{

Sin::Sin():
    OpDefinition(vector<OpProperty>{OpProperty::RIGHT_ASSOCIATIVE}){}

ScalarNodePtr Sin::localCollapseStructure(ScalarOpPtr opNode, const NodeContext& context) const
{
    const auto& args = opNode->getArguments();
    return opNode;
}

InfFloat Sin::approximate(const vector<InfFloat>& operands,const NodeContext& context) const
{
    if(operands.size()<1)
        return 0;
    return sin(operands[0]);
}

std::string Sin::toString(const ArgRange<NodeKind::Number> &args) const
{
    return (std::string)getName() + "(" + args[0]->toString() + ")";
}

std::string Sin::toLaTeX(const ArgRange<NodeKind::Number> &args, const LaTeXSettings &settings) const
{
    return "\\"+(std::string)getName() + "\\left(" + args[0]->toLaTeX(settings) + "\\right)";
}

ScalarNodePtr Sin::simplify(ScalarOpPtr opNode,const NodeContext& context) const
{
    auto child = opNode->getArgument<NodeKind::Number>(0);
    auto childOp = SoftCasting::toOperator(child);
    
   

    PiRational angle;
    extractPiAngle(child, angle);

    if(angle.isValid && angle.denominator != 0)
    { // try to use the unit circle to evaluate exactly
        InfInt N = angle.numerator;
        InfInt D = angle.denominator;

        if (N == 0 || N == D || N == 2 * D) {
            return context.nodeFactory.makeNumber(0);
        }

        int sign = 1;
        InfInt lookupN = N;

        // if in quadrant 1 already, do nothing
        // [0,pi/2]

        // quadrant 2, (pi/2,pi]
        if (N * 2 > D && N < D) {
            // sin(pi - theta)
            lookupN = D - N;
        }
        // quadrant 3 (pi,3pi/2]
        else if (N >= D && N * 2 <= 3 * D) {
            // -sin(theta - pi)
            lookupN = N - D;
            sign = -1;
        }
        // quadrant 4, (3pi/2,2pi)
        else if (N * 2 > 3 * D && N < 2 * D) {
            // -sin(2pi - theta)
            lookupN = (2 * D) - N;
            sign = -1;
        }

        // reduce to bare minimal coeffecients
        InfInt finalG = gcd(lookupN, D);
        lookupN /= finalG;
        D /= finalG;

         // map to exact unit circle nodes based on the reduced denominator
        if (D == 2 && lookupN == 1) {       // sin(pi/2) = 1
            return context.nodeFactory.makeNumber(1 * sign);
        }
        if (D == 6 && lookupN == 1) {       // sin(pi/6) = 1/2
            return context.nodeFactory.makeNumber(0.5 * sign); 
        }
        if (D == 4 && lookupN == 1) {       // sin(pi/4) = sqrt(2)/2
            auto sqrt2 = context.nodeFactory.makeOperator<NodeKind::Number>("sqrt", {context.nodeFactory.makeNumber(2)});
            auto expr = context.nodeFactory.makeOperator<NodeKind::Number>("/", {sqrt2, context.nodeFactory.makeNumber(2)});
            if (sign == -1) {
                return context.nodeFactory.makeOperator<NodeKind::Number>("*", {context.nodeFactory.makeNumber(-1), expr});
            }
            return expr;
        }
        if (D == 3 && lookupN == 1) {       // sin(pi/3) = sqrt(3)/2
            auto sqrt3 = context.nodeFactory.makeOperator<NodeKind::Number>("sqrt", {context.nodeFactory.makeNumber(3)});
            auto expr = context.nodeFactory.makeOperator<NodeKind::Number>("/", {sqrt3, context.nodeFactory.makeNumber(2)});
            if (sign == -1) {
                return context.nodeFactory.makeOperator<NodeKind::Number>("*", {context.nodeFactory.makeNumber(-1), expr});
            }
            return expr;
        }

    }

    if (!childOp) return opNode;
   // sin(-x) = -sin(x)
    if (childOp->is<Multiply>())
    {
        auto coeff = childOp->getArgument(0);
        if(auto numeric = SoftCasting::toRational(coeff))
            if(numeric->getFraction() < 0)
            {
                auto positiveCoeff = context.nodeFactory.makeNumber(-numeric->getFraction());
                
                auto remainingArgs = childOp->getArgumentsCopy<NodeKind::Number>();
                remainingArgs[0] = positiveCoeff;
                
                auto newInternalMul = OperatorNode::simplify(context.nodeFactory.makeOperator<NodeKind::Number>("*", remainingArgs),context);
                opNode = context.nodeFactory.getWithArguments<NodeKind::Number>(opNode,vector<ScalarNodePtr>{newInternalMul});
                auto neg1 = context.nodeFactory.makeNumber(-1);
                return context.nodeFactory.makeOperator<NodeKind::Number>("*", {neg1, opNode});
            }
    }
    return opNode;
}

ScalarNodePtr Sin::expand(ScalarOpPtr opNode,const NodeContext& context) const
{
    return opNode;
}
}
