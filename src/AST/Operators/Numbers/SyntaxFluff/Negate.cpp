#include "../../../include/NodeFactory.hpp"
#include "Negate.hpp"
namespace AST
{
ScalarOpPtr AST::Negate::clean(const ArgRange<NodeKind::Number> &args, NodeFactory& factory) const
{
    if(args.size()!=1)
        throw std::runtime_error("Malformed negation!");
    auto neg1 = NodeFactory::NegOne();
    return factory.makeOperator<NodeKind::Number>("*",{neg1,args[0]});
}
std::string Negate::toLaTeX(const ArgRange<NodeKind::Number> &args, const LaTeXSettings &settings) const
{
    if(args.size()!=1)
        throw std::runtime_error("Malformed negation!");
    return "{-}" + args[0]->toLaTeX(settings);
}
}