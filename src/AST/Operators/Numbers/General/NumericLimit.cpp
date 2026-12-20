#include "../../../include/NodeFactory.hpp"
#include "NumericLimit.hpp"

namespace AST
{

ScalarNodePtr NumericLimit::localCollapseStructure(ScalarOpPtr opNode, const NodeContext& context) const
{
    const auto& args = opNode->getArguments();
    
    // If the children have collapsed to all numbers
    size_t numbers = 0;
    for(const auto& arg:args)
        if( const auto& numeric = SoftCasting::toNumber(arg))
            numbers++;
    if(numbers == args.size())
    {
        NumberPtr newVal = SoftCasting::toNumber(args[0]);
        for(const auto& val:args)
            newVal = evaluationFn(newVal,SoftCasting::toNumber(val)); //explicitly safe 
        return newVal;
    }
    return opNode;
}

InfFloat NumericLimit::approximate(const vector<InfFloat> &operands, const NodeContext& context) const
{
    auto newVal = operands[0];
    for(const auto& val:operands)
        newVal = approximationFn(newVal,val); //explicitly safe 
    return newVal;
}

std::string NumericLimit::toString(const ArgRange<NodeKind::Number> &args) const
{
    if(args.size() < 2)
        throw std::runtime_error("Malformed " + std::string(getName()) + "! Can't build a string!");
    std::string str =  std::string(getName()) + "(" + args[0]->toString();

    for(size_t i=1;i<args.size();i++)
    {
        str+= "," + args[i]->toString();
    }
    return str + ")";
}

std::string NumericLimit::toLaTeX(const ArgRange<NodeKind::Number> &args, const LaTeXSettings &settings) const
{
    if(args.size() < 2)
        throw std::runtime_error("Malformed " + (std::string)getName() + "! Can't build a string!");
    std::string str =  "\\operatorname{"+(std::string)getName() +"}"+ "\\left(" + args[0]->toLaTeX(settings);

    for(size_t i=1;i<args.size();i++)
    {
        str+= "," + args[i]->toLaTeX(settings);
    }
    return str + "\\right)";
}

ScalarNodePtr NumericLimit::simplify(ScalarOpPtr opNode,const NodeContext& context) const
{
    return opNode;
}

ScalarNodePtr NumericLimit::expand(ScalarOpPtr opNode,const NodeContext& context) const
{
    return opNode;
}
}
