#pragma once
#include"Tokenizer.hpp"
#include"../Structure/Nodes.hpp"



namespace AST
{
class Parser
{
private:
	vector<Token> tokens;

	struct opStackData // used over a direct op definition because it needs to support things that dont have to live on the AST too
	{
		const Token& token;
		size_t precedence;
 		size_t argumentCount = 1;
	};

public:
	Parser(const vector<Token>& tokens);
	Parser(const std::string& src);
	vector<NodePtr> parseTokens(const NodeContext& context) const;
	static void finalizeOperator(vector<NodePtr>& output, vector<Parser::opStackData>& operators,const NodeContext& context); // pops operators, builds from arguments and reinserts into output
	NodePtr buildAST(const NodeContext& context) const; // wrapper function, outside callers dont care about the intermediate step
};
};