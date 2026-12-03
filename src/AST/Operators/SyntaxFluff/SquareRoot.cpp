#include "SquareRoot.hpp"
#include "../../include/NodeFactory.hpp"

namespace AST
{
OpPtr AST::SquareRoot::clean(const vector<NodePtr> &args, NodeFactory& factory) const
{
    if(args.size()!=1)
        throw std::runtime_error("Malformed sqrt!");
    return factory.makeOperator("^",{args[0], factory.makeNumber(1,2)});
}
std::string SquareRoot::toLaTeX(const vector<NodePtr> &args, const LaTeXSettings &settings) const
{
    if(args.size()!=1)
        throw std::runtime_error("Malformed sqrt!");
    return "\\sqrt{" + args[0]->toLaTeX(settings)+"}";
}
}