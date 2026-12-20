#include "../../../include/NodeFactory.hpp"
#include "Divide.hpp"
namespace AST
{
ScalarOpPtr AST::Divide::clean(const ArgRange<NodeKind::Number> &args, NodeFactory& factory) const
{
    // a/b = a*b^-1
    if(args.size()!=2)
        throw std::runtime_error("Malformed division!");
        
    auto neg1 = NodeFactory::NegOne();
    auto innerMul = factory.makeOperator<NodeKind::Number>("^",{args[1],neg1});
    return factory.makeOperator<NodeKind::Number>("*",{args[0],innerMul});
}
std::string Divide::toLaTeX(const ArgRange<NodeKind::Number> &args, const LaTeXSettings &settings) const
{
    if(args.size()!=2)
        throw std::runtime_error("Malformed division!");

    if(settings.fracForDivision)
        return "\\frac{"+args[0]->toLaTeX(settings) + "}{" + args[1]->toLaTeX(settings)+"}";
    else
        return args[0]->toLaTeX(settings) + "/" + args[1]->toLaTeX(settings);
}
}