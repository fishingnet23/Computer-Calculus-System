#include "ImplicitMul.hpp"
#include "../../include/NodeFactory.hpp"

namespace AST
{
OpPtr AST::ImplicitMul::clean(const vector<NodePtr> &args, NodeFactory& factory) const
{
    return factory.makeOperator("*",args);
}
}