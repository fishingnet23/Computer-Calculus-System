#include "exp.hpp"
#include "../../include/NodeFactory.hpp"

namespace AST
{
OpPtr AST::Exp::clean(const vector<NodePtr> &args)
{
    if(args.size()!=1)
        throw std::runtime_error("Malformed exp!");
    return NodeFactory::makeOperator("^",{NodeFactory::makeNumberFromLiteral("e"),args[0]});
}
std::string Exp::toLaTeX(const vector<NodePtr> &args, const LaTeXSettings &settings) const
{
    if(args.size()!=1)
        throw std::runtime_error("Malformed exp!");
    return "\\operatorname{exp}\\left("+ args[0]->toLaTeX(settings) + "\\right)";
}
}