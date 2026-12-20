#include "Parser.hpp"
#include "../include/NodeFactory.hpp"

namespace AST
{

BaseParser::BaseParser(const vector<Token>& tokens,const NodeKind& K):tokens(tokens),k(K){}
BaseParser::BaseParser(const std::string &src,const NodeKind& K):k(K)
{
    Tokenizer tok(src,k);
    tokens = tok.tokenize();
}
void BaseParser::finalizeOperator(vector<NodePtr>& output, vector<opStackData>& operators,const NodeContext& context, const NodeKind& k)
{
    auto& last = operators.back();
    auto syntaxRule = OpRegistry::getRule(last.token.value);

    if(!syntaxRule) // if operators was made correct, not needed, extra safety
        throw std::runtime_error("Unknown operator! " + last.token.value);
    
    int argumentCount = (last.token.format == BaseOpDefinition::Format::EXPLICIT_FUNCTION) 
                        ? last.argumentCount 
                        : syntaxRule->getCanonArgumentCount();
    vector<NodePtr> arguments(argumentCount);

    for(int i=argumentCount-1;i >= 0;i--)
    {
        if(output.empty())
            throw std::runtime_error("Invalid syntax!");

        arguments[i] = output.back();
        if(Config::DEBUG_MODE) std::cout << arguments[i]->toString() << std::endl;
        output.pop_back();
    }

    OpPtr op = context.nodeFactory.makeOperator(last.token.value, arguments,k);
    output.push_back(op);
    operators.pop_back();

}
vector<NodePtr> BaseParser::parseTokens(const NodeContext& context) const
{
    vector<NodePtr> output;
    vector<opStackData> operators;
    auto prev = context.nodeFactory.getAutoUnify();
    context.nodeFactory.setAutoUnify(false);

    for(const auto& token : tokens)
    {
        if(Config::DEBUG_MODE) std::cout << "PARSING: " << token << std::endl;

        if(k == NodeKind::Number && token.type == TokenType::NUMBER)
        {
            output.push_back(context.nodeFactory.makeNumberFromLiteral(token.value));
        }
        else if(k == NodeKind::Bool && token.type == TokenType::BOOL_VALUE)
        {
            output.push_back(context.nodeFactory.makeBoolean((token.value == "T")? true:false));
        }
        else if(token.type == TokenType::VARIABLE)
        {
            if(auto constant = context.nodeFactory.getConstant(token.value,k); constant)
            {
                output.push_back(constant);
            }
            else
                output.push_back(context.nodeFactory.makeVariable(token.value,k));
        }
        else if(token.type == TokenType::L_BRACKET)
        {
            operators.push_back({token,0,1});
        }
        else if(token.type == TokenType::COMMA)
        {
            // Pop all operators in this slice back down to the enclosing left bracket
            while(!operators.empty() && operators.back().token.type != TokenType::L_BRACKET)
            {
                finalizeOperator(output, operators,context,k);
            }
            
            if(operators.empty())
                throw std::runtime_error("Mismatched comma! No enclosing brackets found.");
                
            if (operators.size() >= 2)
            {
                auto& potentialFunc = operators[operators.size() - 2];
                if (potentialFunc.token.format == BaseOpDefinition::Format::EXPLICIT_FUNCTION)
                {
                    potentialFunc.argumentCount++;
                }
            }
        }
        else if(token.type == TokenType::R_BRACKET)
        {
            while(!operators.empty() && operators.back().token.type != TokenType::L_BRACKET)
            {
                finalizeOperator(output,operators,context,k);
            }
            if(operators.empty())
                throw std::runtime_error("Missmatched brackets!");
            operators.pop_back();

            // if the brackets were sitting after an explicit function, like sin(x), it must be evaluated now
            // this is to force f(x)^2 = (f(x))^2 and not f(x^2), which is actually desireable when f is "-", as in -(x)^2 = -(x^2), a prefix operator
            if (!operators.empty() && operators.back().token.format == BaseOpDefinition::Format::EXPLICIT_FUNCTION)
            {
                finalizeOperator(output, operators,context,k);
            }
        }
        else if(token.type == TokenType::OPERATION)
        {

            auto syntaxRule = OpRegistry::getRule(token.value);
            if(!syntaxRule)
                throw std::runtime_error("Unknown operator! " + token.value);

            if(syntaxRule->getStructuralDomain() != k)
                throw std::domain_error("Operator entered of the wrong domain! Expected: " + NodeKindHelper::toString(k) + ", "+ (std::string)syntaxRule->getName()+ " has: " + NodeKindHelper::toString(syntaxRule->getStructuralDomain()));

            size_t incomingPrecedence = syntaxRule->getPrecedence();
            bool isRightAssoc = syntaxRule->hasProperty(OpProperty::RIGHT_ASSOCIATIVE);

            while(!operators.empty())
            {   
                const auto& topOp = operators.back();

                if(topOp.token.type == TokenType::L_BRACKET) // cannot escape bracket context
                    break;

                size_t topPrecedence = topOp.precedence;
                
                // if the incoming operator is infix but a prefix is on the stack, precedence has to be strictly higher
                // this is to ensure -x^2 becomes -(x^2) but -x+3 becomes (-x)+3
                if (token.format == BaseOpDefinition::Format::INFIX && topOp.token.format == BaseOpDefinition::Format::PREFIX) 
                {

                    if (incomingPrecedence > topPrecedence)
                        break;
                    else
                    {
                        finalizeOperator(output, operators,context,k);
                        continue;
                    }
                }
                else if (token.format == topOp.token.format) // if the formats are equal, standard comparison
                {
                    if (!((!isRightAssoc && topPrecedence >= incomingPrecedence) || 
                          (isRightAssoc && topPrecedence > incomingPrecedence)))
                    {
                        break;
                    }
                }
                else if(topOp.token.format == BaseOpDefinition::Format::EXPLICIT_FUNCTION) 
                // if the explicit function is visible, it means there were no brackets, which means it must bind now
                {
                    finalizeOperator(output, operators,context,k);
                    continue;
                }
                // if a prefix finds an infix already on the stack, it always comes first.
                // this is to allow cases like x^-1, where the prefix is inside the context of an infix
                else 
                {
                    break;
                }

                finalizeOperator(output, operators,context,k);
            }
            
            operators.push_back({token, incomingPrecedence,1});
        }
    
        if (Config::DEBUG_MODE) {
            if (output.empty()) {
                std::cout << "OUTPUT BACK: <empty>" << std::endl;
            }
            else {
                std::cout << "OUTPUT BACK: "
                        << output.back()->getPreFix()
                        << " kind: "
                        << NodeKindHelper::toString(output.back()->getKind())
                        << std::endl;
            }
        }
    }

    // final build
    while(!operators.empty()) 
    {
    if(operators.back().token.type == TokenType::L_BRACKET)
        throw std::runtime_error("Mismatched brackets!");
        
    finalizeOperator(output, operators,context,k);
    }

    context.nodeFactory.setAutoUnify(prev);
    return output;
}
NodePtr BaseParser::buildAST(const NodeContext& context) const
{
    vector<NodePtr> finalAST = parseTokens(context);

    if(finalAST.size() != 1)
        throw std::runtime_error("Malformed Syntax Tree! Operations and arguments were entered too many, too little or wrongly. Ensure correct math syntax!");

    // if(auto op = SoftCasting::toOperator(finalAST[0]))
    //     finalAST[0] = OperatorNode::unify(op);
    return finalAST[0];
}

};