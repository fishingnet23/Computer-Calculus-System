#include "NaturalLog.hpp"
#include "../../../include/NodeFactory.hpp"

namespace AST
{
ScalarOpPtr AST::NaturalLog::clean(const ArgRange<NodeKind::Number> &args, NodeFactory& factory) const
{
    if(args.size()!=1)
        throw std::runtime_error("Malformed ln!");
    return factory.makeOperator<NodeKind::Number>("log",{args[0],factory.makeNumberFromLiteral("e")});
}
std::string NaturalLog::toLaTeX(const ArgRange<NodeKind::Number> &args, const LaTeXSettings &settings) const
{
    if(args.size()!=1)
        throw std::runtime_error("Malformed ln!");
    return "\\ln\\left("+ args[0]->toLaTeX(settings) + "\\right)";
}
}