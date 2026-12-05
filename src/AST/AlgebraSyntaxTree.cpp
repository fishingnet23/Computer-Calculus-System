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
};
