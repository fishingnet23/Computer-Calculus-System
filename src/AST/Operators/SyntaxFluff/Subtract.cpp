#include "../../include/NodeFactory.hpp"
#include "Subtract.hpp"
namespace AST
{
OpPtr Subtract::clean(const vector<NodePtr> &args, NodeFactory& factory) const
{
    // a-b = a+(-1*b)
    if(args.size()!=2)
        throw std::runtime_error("Malformed subtraction!");
    auto neg1 = NodeFactory::NegOne();
    auto innerMul = factory.makeOperator("*",{neg1,args[1]});
    return factory.makeOperator("+",{args[0],innerMul});
}
std::string Subtract::toLaTeX(const vector<NodePtr> &args, const LaTeXSettings &settings) const
{
    if(args.size()!=2)
        throw std::runtime_error("Malformed subtraction!");
    return args[0]->toLaTeX(settings) + "-" + args[1]->toLaTeX(settings);
}
}