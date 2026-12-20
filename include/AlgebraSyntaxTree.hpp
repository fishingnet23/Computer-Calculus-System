#pragma once
#include "../src/AST/Parsing/Parser.hpp"
#include "../src/AST/include/NodeFactory.hpp"

namespace AST
{
/**
 * @brief Represents an algebraic expression and encapsulates immutable access and management of an AST.
 * 
 * Does not own its AST directly. The memory management is handled by the NodeContext's NodeFactory.
 * 
 * @param root A NodePtrOf<K> to the root of the tree it holds. The NodePtrOf<K> must belong to the NodeFactory. 
 * @param context A const& to a NodeContext object. The NodeContext object must outlive the AlgebraExpression.
 */
template <NodeKind K = NodeKind::Number>
class AlgebraExpression
{
    NodePtrOf<K> root;
    const NodeContext& context;
    NodePtrOf<K> parseTokens(const vector<Token>& tokens)
    {
        Parser<K> parser(tokens);
        return parser.buildAST(this->context);
    }
public:

    //@param root A NodePtrOf<K> to the root of the tree it holds. The NodePtrOf<K> must belong to the NodeFactory. 
    //@param context A const& to a NodeContext object. The NodeContext object must outlive the AlgebraExpression.
    explicit AlgebraExpression(NodePtrOf<K> root, const NodeContext& context) :context(context),root(root) {}

    template <NodeKind D>
    explicit AlgebraExpression(OpPtrOf<D,K> root, const NodeContext& context): context(context), root(root) {}

    //@param context A const& to a NodeContext object. The NodeContext object must outlive the AlgebraExpression.
    AlgebraExpression(const NodeContext& context) :context(context),root(nullptr) {}
    
    //@param tokens A const& to a vector of Tokens. These tokens are then processed and built into an AST through the context's NodeFactory.
    //@param context A const& to a NodeContext object. The NodeContext object must outlive the AlgebraExpression.
    explicit AlgebraExpression(const vector<Token>& tokens,const NodeContext& context):context(context)
    {
        rebuildFrom(tokens);
    }
    
    //@param tokens A const& to a source string that represents an unparsed expression in string form. This string must use conventional calculator notation for simple operators and functional notation for calculus.
    //@param context A const& to a NodeContext object. The NodeContext object must outlive the AlgebraExpression.
    explicit AlgebraExpression(const std::string& src,const NodeContext& context):context(context)
    {
        rebuildFrom(src);
    }

    void rebuildFrom(const std::string& src)
    {
        Tokenizer tokenizer(src,K);
        auto tokens = tokenizer.tokenize();
        root = parseTokens(tokens);
    }
    void rebuildFrom(const vector<Token>& tokens){root = parseTokens(tokens);}
    
    //@return A NodePtrOf<K> to the root.
    NodePtrOf<K> getRoot() const { return root; }

    //@param newRoot Replaces the old root.
    //@param originContext The original context from which that newRoot was allocated. This is required for the expression to safely copy it to its context.
    void setRoot(NodePtrOf<K> newRoot, const NodeContext& originContext) 
    {
        if(context.nodeFactory != originContext.nodeFactory)
            newRoot = NodePtrOf<K>{context.nodeFactory.copyFrom(originContext.nodeFactory, newRoot).get()};

        root = newRoot;
    }

    //@return A const& to the NodeContext object.
    const NodeContext& getContext() const { return context; }
    
    //@return A standard string representation of the expression's AST.
    std::string toString() const
    {
        if (root)
            return root->toString();
        else
            return "EMPTY TREE";
    }

    //@return A standard LaTeX representation of the expression's AST.
    std::string toLaTeX(const LaTeXSettings& settings = {}) const {
        if (!root) {
            return "\\text{EMPTY TREE})";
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

    //@return A standard representation of the expression's AST in postfix notation.
    std::string postfixNotation()
    {
        if(root)
            return root->getPostFix();
        return "EMPTY TREE";
    }

    //@return A standard representation of the expression's AST in prefix notation.
    std::string prefixNotation()
    {
        if(root)
            return root->getPreFix();
        return "EMPTY TREE";
    }

    //@param env The environment object that specifies mapping two substrees for substitution.
    //@return A new AlgebraExpression with the environment substituted in.
    AlgebraExpression substituteEnvironment(const Environment<K>& env) const
    {
        NodePtrOf<K> temp = context.nodeFactory.substitute(root,context,env);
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

    //@return An InfFloat numerical approximation of the current tree as is
    //@throws std::runtime_error if a particular member of the AST is symbolic.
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
        NodePtrOf<K> rootBefore;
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
        NodePtrOf<K> rootBefore;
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
        auto newRoot = OperatorNode::unify(op,context);
        root = std::move(OperatorNode::localSimplify(newRoot,context));
    }

    void cannonize()
{
    if(!root)
        return;

    int count = 0;
    NodePtrOf<K> rootBefore;

    do
    {
        rootBefore = root;

        auto op = SoftCasting::toOperator(root);

        if (Config::DEBUG_MODE)
            std::cout << "[CANON] Before expand: "
                      << (op ? op->getPostFix() : "NOT OPERATOR")
                      << std::endl;

        if(!op)
            return;

        root = OperatorNode::expand(op,context);

        if (Config::DEBUG_MODE)
            std::cout << "[CANON] After expand: "
                      << (root ? root->getPostFix() : "NULL")
                      << std::endl;

        op = SoftCasting::toOperator(root);

        if(!op)
            return;

        if (Config::DEBUG_MODE)
            std::cout << "[CANON] Before simplify" << std::endl;

        root = OperatorNode::simplify(op,context);

        if (Config::DEBUG_MODE)
            std::cout << "[CANON] After simplify: "
                      << (root ? root->getPostFix() : "NULL")
                      << std::endl;

        count++;

    } while(root && root != rootBefore &&
            count < Config::MAX_FIXED_POINT_ITERATIONS);
}

    void factorize(){factorize(context.factoringSettings);}
    void factorize(Config::FactoringSettings settings)
    {
        if(!root)
            return;
        auto op = SoftCasting::toOperator(root);
        if(!op)
            return;

        int count = 0;
        NodePtrOf<K> rootBefore;
        do
        {
            rootBefore = root;
            root = OperatorNode::factorize(op,context,settings);
            op = SoftCasting::toOperator(root);
            count++;
        }while(root && op && root != rootBefore && count < Config::MAX_FIXED_POINT_ITERATIONS); // pointer check
    }

    //@brief Checks if two AlgebraExpressions are structurally identical to eachother.
    //Performs an O(1) pointer equality check which is guaranteed to work on two nodes from the same NodeFactory.
    //Inequality here does not imply mathematical inequality, just that both roots are not identically structured.
    //@param other A const& to another AlgebraExpression
    //@return If two AlgebraExpressions share the exact same structure and belong to the same factory. (Even both ASTs are nullptr)
    template <NodeKind OtherK>
    inline bool identical(const AlgebraExpression<OtherK>& other) const
    {
        return root.get() == other.getRoot().get();
    }

    //@brief THIS FUNCTION IS EXPENSIVE. Checks if two AlgebraExpressions are mathematically equal to eachother.
    //Performs canonicalization-based equality comparison (cannonicalize(A) == cannonicalize(B)). This operation is significantly more expensive than identical(), may allocate memory, and may copy expressions between factories. For frequent structural equality checks, use identical().
    //Will copy the other node into this factory if the factories don't match. 
    //@param other A const& to another AlgebraExpression
    //@return Returns true if both expressions reduce to the same canonical representation under the system's current simplification and canonicalization rules.
    inline bool canonicalEquals(const AlgebraExpression& other) const
    {

        auto myRoot = root;
        auto otherRoot = other.context.nodeFactory == this->context.nodeFactory? other.root : context.nodeFactory.copyFrom(other.context.nodeFactory,other.root);

        auto myOp = SoftCasting::toOperator(myRoot);
        auto otherOp = SoftCasting::toOperator(otherRoot);

        if(!myOp || !otherOp)
            return myRoot == otherRoot;
        
        return OperatorNode::canonicalize(myOp,context) == OperatorNode::canonicalize(otherOp,context);
    }

    //@brief operator overload for .identical, prefer to use that for more exact intention signaling
    template <NodeKind OtherK>
    inline bool operator==(const AlgebraExpression<OtherK>& other) const{return this->identical(other);}

    //@brief inverse of .identical
    template <NodeKind OtherK>
    inline bool operator!=(const AlgebraExpression<OtherK>& other) const{return !this->identical(other);}
    
};
}