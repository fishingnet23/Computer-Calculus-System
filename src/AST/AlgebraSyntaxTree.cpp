#include "../../include/AlgebraSyntaxTree.hpp"
namespace AST
{
NodePtr AlgebraExpression::parseTokens(const vector<Token> &tokens)
{
    Parser parser(tokens);
    return parser.buildAST(this->context);
}
AlgebraExpression::AlgebraExpression(const vector<Token> &tokens, const NodeContext& context):context(context)
{
    rebuildFrom(tokens);
}

AlgebraExpression::AlgebraExpression(const std::string &src, const NodeContext& context):context(context)
{
    rebuildFrom(src);
}
void AlgebraExpression::rebuildFrom(const std::string &src)
{
    Tokenizer tokenizer(src);
    auto tokens = tokenizer.tokenize();
    root = parseTokens(tokens);
}
NodePtr AlgebraExpression::findVariableNode(const std::string &variableName)
{
    if (!root)
        return nullptr;

    auto sym = SoftCasting::toSymbol(root);
    if (sym && sym->getName() == variableName)
        return root;

    auto op = SoftCasting::toOperator(root);
    if (op)
    {
        for (const auto &arg : op->getArguments())
        {
            auto foundNode = AlgebraExpression(arg,context).findVariableNode(variableName);
            if (foundNode)
                return foundNode;
        }
    }

    return nullptr;
}
};
