#include "../../include/NodeFactory.hpp"
#include "Subtract.hpp"
namespace AST
{
OpPtr Subtract::clean(const vector<NodePtr> &args)
{
    // a-b = a+(-1*b)
    if(args.size()!=2)
        throw std::runtime_error("Malformed subtraction!");
    auto neg1 = NodeFactory::makeNumber(-1);
    auto innerMul = NodeFactory::makeOperator("*",{neg1,args[1]});
    return NodeFactory::makeOperator("+",{args[0],innerMul});
}
std::string Subtract::toLaTeX(const vector<NodePtr> &args, const LaTeXSettings &settings) const
{
    if(args.size()!=2)
        throw std::runtime_error("Malformed subtraction!");
    return args[0]->toLaTeX(settings) + "-" + args[1]->toLaTeX(settings);
}
}