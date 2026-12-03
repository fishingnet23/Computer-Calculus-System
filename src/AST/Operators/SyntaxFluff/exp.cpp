#include "exp.hpp"
#include "../../include/NodeFactory.hpp"

namespace AST
{
OpPtr AST::Exp::clean(const vector<NodePtr> &args, NodeFactory& factory) const
{
    if(args.size()!=1)
        throw std::runtime_error("Malformed exp!");
    return factory.makeOperator("^",{factory.makeNumberFromLiteral("e"),args[0]});
}
std::string Exp::toLaTeX(const vector<NodePtr> &args, const LaTeXSettings &settings) const
{
    if(args.size()!=1)
        throw std::runtime_error("Malformed exp!");
    return "\\operatorname{exp}\\left("+ args[0]->toLaTeX(settings) + "\\right)";
}
}