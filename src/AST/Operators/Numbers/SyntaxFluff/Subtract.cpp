#include "../../../include/NodeFactory.hpp"
#include "Subtract.hpp"
namespace AST
{
ScalarOpPtr Subtract::clean(const ArgRange<NodeKind::Number> &args, NodeFactory& factory) const
{
    // a-b = a+(-1*b)
    if(args.size()!=2)
        throw std::runtime_error("Malformed subtraction!");
    ScalarNodePtr neg1 = NodeFactory::NegOne();
    auto innerMul = factory.makeOperator("*",{neg1,args[1]});
    return factory.makeOperator<NodeKind::Number>("+",{args[0],innerMul});
}
std::string Subtract::toLaTeX(const ArgRange<NodeKind::Number> &args, const LaTeXSettings &settings) const
{
    if(args.size()!=2)
        throw std::runtime_error("Malformed subtraction!");
    return args[0]->toLaTeX(settings) + "-" + args[1]->toLaTeX(settings);
}
}