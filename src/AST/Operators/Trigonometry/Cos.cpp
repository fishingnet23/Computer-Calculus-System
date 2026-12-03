#include "../../include/NodeFactory.hpp"
#include "Cos.hpp"
#include "TrigHelper.hpp"


namespace AST
{
Cos::Cos():
    OpDefinition(vector<OpProperty>{OpProperty::RIGHT_ASSOCIATIVE}){}

NodePtr Cos::localCollapseStructure(OpPtr opNode,const NodeContext& context) const
{
    return opNode;
}

InfFloat Cos::approximate(const vector<InfFloat>& operands,const NodeContext& context) const
{
    if(operands.size()<1)
        return 0;
    return cos(operands[0]);
}

std::string Cos::toString(const vector<NodePtr> &args) const
{
    return getName() + "(" + args[0]->toString() + ")";
}

std::string Cos::toLaTeX(const vector<NodePtr> &args, const LaTeXSettings &settings) const
{
    return "\\"+getName() + "\\left(" + args[0]->toLaTeX(settings) + "\\right)";
}

NodePtr Cos::simplify(OpPtr opNode,const NodeContext& context) const
{
    auto child = opNode->getArgument(0);
    auto childOp = SoftCasting::toOperator(child);
    
    PiRational angle;
    extractPiAngle(child, angle);

    if(angle.isValid && angle.denominator != 0)
    { // try to use the unit circle to evaluate exactly
        InfInt N = angle.numerator;
        InfInt D = angle.denominator;

        int sign = 1;
        InfInt lookupN = N;

        if(N == 0 || N == 2 * D) // 0*pi, 2*pi
            return context.nodeFactory.makeNumber(1);
        if(N == D) // 1/1*pi
            return context.nodeFactory.makeNumber(-1);
        // if in quadrant 1 already, do nothing
        // [0,pi/2]

        // quadrant 2, (pi/2,pi]
        if (N * 2 > D && N < D) {
            // -cos(pi-theta)
            lookupN = D - N;
            sign = -1;
        }
        // quadrant 3 (pi,3pi/2]
        else if (N >= D && N * 2 <= 3 * D) {
            // -cos(theta - pi)
            lookupN = N - D;
            sign = -1;
        }
        // quadrant 4, (3pi/2,2pi)
        else if (N * 2 > 3 * D && N < 2 * D) {
            // cos(2pi - theta)
            lookupN = (2 * D) - N;
            sign = 1;
        }

        // reduce to bare minimal coeffecients
        InfInt finalG = gcd(lookupN, D);
        lookupN /= finalG;
        D /= finalG;

         // map to exact unit circle nodes based on the reduced denominator
        if (D == 2 && lookupN == 1) {       // cos(pi/2) = 0
            return context.nodeFactory.makeNumber(0);
        }
        if (D == 6 && lookupN == 1) {       // cos(pi/6) = sqrt(3)/2

            auto sqrt3 = context.nodeFactory.makeOperator("sqrt", {context.nodeFactory.makeNumber(3)});
            auto expr = context.nodeFactory.makeOperator("/", {sqrt3, context.nodeFactory.makeNumber(2)});
            if (sign == -1) {
                return context.nodeFactory.makeOperator("*", {context.nodeFactory.makeNumber(-1), expr});
            }
            return expr;
        }
        if (D == 4 && lookupN == 1) {       // cos(pi/4) = sqrt(2)/2
            auto sqrt2 = context.nodeFactory.makeOperator("sqrt", {context.nodeFactory.makeNumber(2)});
            auto expr = context.nodeFactory.makeOperator("/", {sqrt2, context.nodeFactory.makeNumber(2)});
            if (sign == -1) {
                return context.nodeFactory.makeOperator("*", {context.nodeFactory.makeNumber(-1), expr});
            }
            return expr;
        }
        if (D == 3 && lookupN == 1) {       // cos(pi/3) = 1/2
            return context.nodeFactory.makeNumber(0.5 * sign); 
        }

    }

    if (!childOp) return opNode;
   // cos(-x) = cos(x)
    if (childOp->getName() == "*")
    {
        auto coeff = childOp->getArgument(0);
        if(auto numeric = SoftCasting::toRational(coeff))
            if(numeric->getFraction() < 0)
            {
                auto positiveCoeff = context.nodeFactory.makeNumber(-numeric->getFraction());
                
                vector<NodePtr> remainingArgs = childOp->getArguments();
                remainingArgs[0] = positiveCoeff;
                
                auto newInternalMul = OperatorNode::simplify(context.nodeFactory.makeOperator("*", remainingArgs),context);
                opNode = context.nodeFactory.getWithArguments(opNode,vector<NodePtr>{newInternalMul});
            }
    }
    return opNode;
}

NodePtr Cos::expand(OpPtr opNode,const NodeContext& context) const
{
    return opNode;
}
}
