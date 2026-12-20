#include "SquareRoot.hpp"
#include "../../../include/NodeFactory.hpp"

namespace AST
{
ScalarOpPtr AST::SquareRoot::clean(const ArgRange<NodeKind::Number> &args, NodeFactory& factory) const
{
    if(args.size()!=1)
        throw std::runtime_error("Malformed sqrt!");
    return factory.makeOperator<NodeKind::Number>("^",{args[0], factory.makeNumber(1,2)});
}
std::string SquareRoot::toLaTeX(const ArgRange<NodeKind::Number> &args, const LaTeXSettings &settings) const
{
    if(args.size()!=1)
        throw std::runtime_error("Malformed sqrt!");
    return "\\sqrt{" + args[0]->toLaTeX(settings)+"}";
}
}