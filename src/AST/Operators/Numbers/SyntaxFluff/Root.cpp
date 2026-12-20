#include "Root.hpp"
#include "../../../include/NodeFactory.hpp"

namespace AST
{
ScalarOpPtr AST::Root::clean(const ArgRange<NodeKind::Number> &args, NodeFactory& factory) const
{
    if(args.size()!=2)
        throw std::runtime_error("Malformed sqrt!");

    ScalarNodePtr powArg;
    if(auto rat = SoftCasting::toRational(args[1]))    
        powArg = factory.makeNumber(1/rat->getFraction()); // p/qth root is x^(q/p)
    else
        powArg = factory.makeOperator<NodeKind::Number>("/",{NodeFactory::One(),args[1]});
    
    return factory.makeOperator<NodeKind::Number>("^",{args[0], powArg});
}
std::string Root::toLaTeX(const ArgRange<NodeKind::Number> &args, const LaTeXSettings &settings) const
{
    if(args.size()!=1)
        throw std::runtime_error("Malformed root!");
    return "\\sqrt["+args[1]->toLaTeX(settings)+"]{" + args[0]->toLaTeX(settings)+"}";
}
}