#include "../../include/NodeFactory.hpp"
#include "Negate.hpp"
namespace AST
{
OpPtr AST::Negate::clean(const vector<NodePtr> &args)
{
    if(args.size()!=1)
        throw std::runtime_error("Malformed negation!");
    auto neg1 = NodeFactory::makeNumber(-1);
    return NodeFactory::makeOperator("*",{neg1,args[0]});
}
std::string Negate::toLaTeX(const vector<NodePtr> &args, const LaTeXSettings &settings) const
{
    if(args.size()!=1)
        throw std::runtime_error("Malformed negation!");
    return "{-}" + args[0]->toLaTeX(settings);
}
}