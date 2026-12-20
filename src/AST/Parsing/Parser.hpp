#pragma once
#include <string>
#include "Tokenizer.hpp"

namespace AST
{

template <NodeKind K>
class Parser; // Forward declaration for friendship

// Type-agnostic version
class BaseParser
{
private:
	template <NodeKind>
	friend class Parser;

	vector<Token> tokens;
	NodeKind k;

	struct opStackData
	{
		const Token& token;
		size_t precedence;
		size_t argumentCount = 1;
	};

	static void finalizeOperator(
		vector<NodePtr>& output,
		vector<opStackData>& operators,
		const NodeContext& context,
		const NodeKind& K);
public:
	explicit BaseParser(const vector<Token>& tokens,const NodeKind& K);
	explicit BaseParser(const std::string& src,const NodeKind& K);

	vector<NodePtr> parseTokens(const NodeContext& context) const;
	NodePtr buildAST(const NodeContext& context) const;
};

template <NodeKind K>
// delegate to BaseParser
class Parser : private BaseParser
{
public:
	explicit Parser(const vector<Token>& tokens) : BaseParser(tokens,K) {}
	explicit Parser(const std::string& src) : BaseParser(src,K) {}

	vector<NodePtrOf<K>> parseTokens(const NodeContext& context) const
	{
		return BaseParser::parseTokens(context);
	}

	NodePtrOf<K> buildAST(const NodeContext& context) const
	{
		return BaseParser::buildAST(context).get(); // delegate to BaseParser and trust it to correctly use runtime K
	}
	
};

} // namespace AST