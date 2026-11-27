#include "NaturalLog.hpp"
#include "../../include/NodeFactory.hpp"

namespace AST
{
OpPtr AST::NaturalLog::clean(const vector<NodePtr> &args)
{
    if(args.size()!=1)
        throw std::runtime_error("Malformed ln!");
    return NodeFactory::makeOperator("log",{args[0],NodeFactory::makeNumberFromLiteral("e")});
}
std::string NaturalLog::toLaTeX(const vector<NodePtr> &args, const LaTeXSettings &settings) const
{
    if(args.size()!=1)
        throw std::runtime_error("Malformed ln!");
    return "\\ln\\left("+ args[0]->toLaTeX(settings) + "\\right)";
}
}