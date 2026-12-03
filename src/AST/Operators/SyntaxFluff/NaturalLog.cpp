#include "NaturalLog.hpp"
#include "../../include/NodeFactory.hpp"

namespace AST
{
OpPtr AST::NaturalLog::clean(const vector<NodePtr> &args, NodeFactory& factory) const
{
    if(args.size()!=1)
        throw std::runtime_error("Malformed ln!");
    return factory.makeOperator("log",{args[0],factory.makeNumberFromLiteral("e")});
}
std::string NaturalLog::toLaTeX(const vector<NodePtr> &args, const LaTeXSettings &settings) const
{
    if(args.size()!=1)
        throw std::runtime_error("Malformed ln!");
    return "\\ln\\left("+ args[0]->toLaTeX(settings) + "\\right)";
}
}