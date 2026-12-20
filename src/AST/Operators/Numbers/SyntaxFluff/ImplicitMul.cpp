#include "ImplicitMul.hpp"
#include "../../../include/NodeFactory.hpp"

namespace AST
{
ScalarOpPtr AST::ImplicitMul::clean(const ArgRange<NodeKind::Number> &args, NodeFactory& factory) const
{
    return factory.makeOperator<NodeKind::Number>("*",args);
}
}