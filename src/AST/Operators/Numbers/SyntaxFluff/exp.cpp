#include "exp.hpp"
#include "../../../include/NodeFactory.hpp"

namespace AST
{
ScalarOpPtr AST::Exp::clean(const ArgRange<NodeKind::Number> &args, NodeFactory& factory) const
{
    if(args.size()!=1)
        throw std::runtime_error("Malformed exp!");
    return factory.makeOperator<NodeKind::Number>("^",{factory.makeNumberFromLiteral("e"),args[0]});
}
std::string Exp::toLaTeX(const ArgRange<NodeKind::Number> &args, const LaTeXSettings &settings) const
{
    if(args.size()!=1)
        throw std::runtime_error("Malformed exp!");
    return "\\operatorname{exp}\\left("+ args[0]->toLaTeX(settings) + "\\right)";
}
}