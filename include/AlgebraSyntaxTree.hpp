#pragma once
#include "../src/AST/Parsing/Parser.hpp"

namespace AST
{
class AlgebraExpression
{
    NodePtr root;
    const NodeContext& context;
    NodePtr parseTokens(const vector<Token>& tokens);
public:
    explicit AlgebraExpression(NodePtr root, const NodeContext& context) :context(context),root(root) {}
    AlgebraExpression(const NodeContext& context) :context(context),root(nullptr) {}
    explicit AlgebraExpression(const vector<Token>& tokens,const NodeContext& context);
    explicit AlgebraExpression(const std::string& src,const NodeContext& context);

    void buildFrom(const std::string& src);
    void buildFrom(const vector<Token>& tokens){root = parseTokens(tokens);}

    NodePtr getRoot() const { return root; }
    void setRoot(NodePtr newRoot, const NodeContext& originContext) 
    {
        if(context.nodeFactory != originContext.nodeFactory)
            newRoot = context.nodeFactory.copyFrom(originContext.nodeFactory, newRoot);

        root = newRoot;
    }
    NodeContext getContext() const { return context; }
    std::string toString() const
    {
        if (root)
            return root->toString();
        else
            return "EMPTY TREE";
    }

    std::string toLaTeX(const LaTeXSettings& settings = {}) const {
        if (!root) {
            return R"(\text{EMPTY TREE})";
        }

        std::string body = root->toLaTeX(settings);
        bool isInline = (settings.mode == LaTeXSettings::DisplayMode::Inline);

        switch (settings.delimiter) {
            case LaTeXSettings::Delimiter::None:
                return body;
            case LaTeXSettings::Delimiter::Dollar:
                return isInline ? ("$" + body + "$") : ("$$" + body + "$$");
            case LaTeXSettings::Delimiter::Bracket:
                return isInline ? (R"(\()" + body + R"(\))") : (R"(\[)" + body + R"(\])");
        }
        return body;
    }


    std::string postfixNotation()
    {
        if(root)
            return root->getPostFix();
        return "EMPTY TREE";
    }

    std::string prefixNotation()
    {
        if(root)
            return root->getPreFix();
        return "EMPTY TREE";
    }

    AlgebraExpression substituteEnvironment(const Environment& env) const
    {
        NodePtr temp = context.nodeFactory.substitute(root,context,env);
        AlgebraExpression tempExpr(temp,context);
        tempExpr.compress();

        int count = 0;
        while(count < Config::MAX_FIXED_POINT_ITERATIONS)
        {
            tempExpr.setRoot(context.nodeFactory.substitute(tempExpr.getRoot(),context,env),context);
            tempExpr.compress();
            
            if(tempExpr.getRoot() == temp)
                break;
            temp = tempExpr.getRoot();
            count++;
        }

        return tempExpr;
    }

    InfFloat approximate() const
    {
        if(auto op = SoftCasting::toOperator(root))
        {
            return OperatorNode::approximate(op,context);
        }
        else if(auto n = SoftCasting::toNumber(root))
        {
            auto val = n->approximate();
            if(val)
            {
                return *val;
            }
            else
                throw std::runtime_error("Cannot approximate: '" + n->toString() + "' as a floating point number.");
        }
        else
            throw std::runtime_error("Cannot approximate: '" + (root? root->toString() : "EMPTY TREE") + "' as a floating point number.");
    }

    void compress()
    {
        if(!root)
        return;
        int count = 0;
        NodePtr rootBefore;
        do
        {
            rootBefore = root;
            auto op = SoftCasting::toOperator(root);
            if(!op)
                return;
            root = OperatorNode::simplify(op,context);
            count++;
        }while(root && root != rootBefore && count < Config::MAX_FIXED_POINT_ITERATIONS); // pointer check
    }

    void expand()
    {
        if(!root)
        return;
        int count = 0;
        NodePtr rootBefore;
        do
        {
            rootBefore = root;
            auto op = SoftCasting::toOperator(root);
            if(!op)
                return;
            root = OperatorNode::expand(op,context);
            count++;
        }while(root && root != rootBefore && count < Config::MAX_FIXED_POINT_ITERATIONS); // pointer check
    }

    void unify()
    {
       if(!root)
            return;
        auto op = SoftCasting::toOperator(root);
        if(!op)
            return;
        NodePtr newRoot = OperatorNode::unify(op,context);
        root = std::move(newRoot);
    }

    void cannonize()
    {
        if(!root)
            return;
        int count = 0;
        NodePtr rootBefore;
        do
        {
            rootBefore = root;
            auto op = SoftCasting::toOperator(root);
            if(!op)
                return;
            root = OperatorNode::expand(op,context);
            op = SoftCasting::toOperator(root);
            if(!op)
                return;
            root = OperatorNode::simplify(op,context);
            
            count++;
        }while(root && root != rootBefore && count < Config::MAX_FIXED_POINT_ITERATIONS); // pointer check
    }

    void factorize(){factorize(Config::FactoringSettings());}
    void factorize(Config::FactoringSettings settings)
    {
        if(!root)
            return;
        auto op = SoftCasting::toOperator(root);
        if(!op)
            return;

        int count = 0;
        NodePtr rootBefore;
        do
        {
            rootBefore = root;
            root = OperatorNode::factorize(op,context,settings);
            op = SoftCasting::toOperator(root);
            count++;
        }while(root && op && root != rootBefore && count < Config::MAX_FIXED_POINT_ITERATIONS); // pointer check
    }

    bool equals(const AlgebraExpression& other)
    {
        if(!root || !other.root)
            return false;
        return root == other.root;
    }

    NodePtr findVariableNode(const std::string& variableName);
    
};
}