#pragma once
#include "../include/Config.hpp"
#include <string>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <map>
#include <set>
#include <vector>
#include <memory>
#include <algorithm>
#include <numeric>
#include <optional>
#include <variant>

namespace AST
{

class Node;

class NumberNode;
class RationalNode;

class Symbol;
class VariableNode;

class SymbolicConstant;

class OperatorNode;
class OpDefinition;

using NodePtr = const Node*;

using NumberPtr = const NumberNode*;
using RationalPtr = const RationalNode*;

using SymbolPtr = const Symbol*;
using VariablePtr = const VariableNode*;

using OpPtr = const OperatorNode*;

class NodeFactory;

class NodeContext;


enum class NodeType
{
    ConcreteScalar,
    SymbolicConstant,
    Variable,
    Operator
};

struct Environment
{
    std::map<NodePtr, NodePtr> map; 
    const NodeContext& context;

    // precondition: strings must be split such that:
    // the expression to substitute is on the left, and the value it will be substituted for is on the right
    // example: {"x","5","y","5x^2"} would yield a mapping of x=5 and y = 5x^2.
    explicit Environment(const vector<std::string>& tokens, const NodeContext& context);
    explicit Environment(const std::map<NodePtr, NodePtr>& mapping,const NodeContext& context);
    explicit Environment(const std::map<std::string, NodePtr>& mapping,const NodeContext& context);

    Environment(const NodeContext& context):context(context){}

    NodePtr operator[](const NodePtr& node) const {return lookup(node); }

    NodePtr lookup(const NodePtr& node) const;
    NodePtr lookup(const std::string& str) const;

    void setMap(const std::map<NodePtr,NodePtr>& mapping,const NodeContext& context);

};
// only gets to know context, has no state of its own
class Node
{
public:
    
    struct Polynomial
    {
        NodePtr node;
        NumberPtr degree;
        NumberPtr coeff;
    };

    virtual ~Node() = default;

    virtual const std::string toString() const = 0;
    virtual const std::string getPostFix() const = 0;
    virtual const std::string getPreFix() const = 0;
    virtual const std::string toLaTeX(const LaTeXSettings& settings) const = 0;

    virtual NodeType type() const = 0;

    // virtual const std::string& getIdentifier() const = 0;

    virtual Symbol* asSymbol(){return nullptr;}
    virtual const Symbol* asSymbol() const {return nullptr;}
    virtual NumberNode* asNumber(){return nullptr;}
    virtual const NumberNode* asNumber() const {return nullptr;}

    // helper method to check if a node is a child of another node
    // only relevant for certain types of nodes like OperatorNodes, this is a hook
    // all nodes "own" themselves by default
    virtual bool owns(const NodePtr other) const {return this == other;}
    // By default, only raw variables are substituteable
    virtual bool isSubstitutable() const {return type() == NodeType::Variable;}
    
    static int nodeRank(NodePtr node);
    static Polynomial extractMetadata(NodePtr node);
    static int compare(NodePtr a,NodePtr b,bool reverseAlphabet = false);
    static bool canonicalLess(NodePtr a,NodePtr b){return compare(a,b,false) < 0;}
    static bool canonicalMore(NodePtr a,NodePtr b){return compare(a,b,false) > 0;}
    static bool canonicalLessReverseAlphabet(NodePtr a,NodePtr b){return compare(a,b,true) < 0;}
    static bool canonicalMoreReverseAlphabet(NodePtr a,NodePtr b){return compare(a,b,true) > 0;}

    static size_t nodeDepth(NodePtr a);
    static bool moreComplexStructure(NodePtr a, NodePtr b);
};


static std::string toString(InfFloat value);
// stateless
class NumberNode: public virtual Node
{

public:
    ~NumberNode() = default;
    virtual NumberNode* asNumber() override{return this;}
    virtual const NumberNode* asNumber() const override{return this;}

    virtual RationalNode* asRational() {return nullptr;}
    virtual const RationalNode* asRational() const {return nullptr;}

    virtual SymbolicConstant* asSymbolicConstant(){return nullptr;}
    virtual const SymbolicConstant* asSymbolicConstant() const {return nullptr;}
        
    virtual std::variant<std::monostate,InfRational,InfFloat> getValue() const = 0;
    virtual std::optional<InfFloat> approximate() const = 0;

    virtual int compare(const NumberPtr& other) const {
        auto val1 = getValue();
        auto val2 = other->getValue();
        
        if(std::holds_alternative<std::monostate>(val1) || std::holds_alternative<std::monostate>(val2)) // fallback to string comp
            return toString().compare(other->toString());

        if (val1 < val2) return -1;
        if (val1 > val2) return 1;

        return 0;
    }


    virtual const std::string getPostFix() const override {return toString();}
    virtual const std::string getPreFix() const override {return toString();}
    virtual const std::string toLaTeX(const LaTeXSettings& settings) const override {return toString();}

};

class RationalNode: public NumberNode
{
    InfRational fraction;
    
    // display helper
    std::string compressLargeInteger(const std::string& raw_str, size_t approximationCuttoff = 4, size_t maxLength = 20) const {
        if (raw_str.empty())
            return raw_str;

        approximationCuttoff = std::min(approximationCuttoff,maxLength); // keep approximationCutoff <= maxLength

        if(approximationCuttoff == maxLength)
            return raw_str;
        
        bool neg = (raw_str[0] == '-');
        std::string digits = neg ? raw_str.substr(1) : raw_str;

        

        if (digits.length() > maxLength) {
            std::stringstream compressed;
            if (neg) compressed << '-';
            compressed << digits[0] << "." << digits.substr(1, approximationCuttoff);

            std::string sig_figs = compressed.str();
            sig_figs.erase(sig_figs.find_last_not_of('0') + 1, std::string::npos);
            if (sig_figs.back() == '.') {
                sig_figs.pop_back();
            }

            size_t exponent = digits.length() - 1;
            return sig_figs + "e+" + std::to_string(exponent);
        }
        return raw_str;
    }

public:
    ~RationalNode() = default;

    RationalNode():fraction(0,1){}
    explicit RationalNode(long long num, long long den):fraction(num,den){}
    explicit RationalNode(const InfInt& num, const InfInt& den):fraction(num,den){}
    RationalNode(long long n):fraction(n,1){}
    RationalNode(const InfInt& n):fraction(n,1){}
    RationalNode(const InfFloat& v):fraction(v.convert_to<InfRational>()){}
    RationalNode(const InfRational& r):fraction(r){}
    virtual const std::string toString() const override {
        InfInt num = numerator(fraction);
        InfInt den = denominator(fraction);

        if (den == 1) {
            return compressLargeInteger(num.str());
        }
        return compressLargeInteger(num.str()) + "/" + compressLargeInteger(den.str());
    }

    virtual const std::string toLaTeX(const LaTeXSettings& settings) const override 
    {
        InfInt num = numerator(fraction);
        InfInt den = denominator(fraction);

        if(den == 1)
            return num.str();
        if(settings.fracForDivision)
            return "\\frac{"+num.str()+"}{"+den.str()+"}";
        else
            return num.str() + "/" + den.str();
    }


    virtual const std::string getPostFix() const override
    {
        InfInt num = numerator(fraction);
        InfInt den = denominator(fraction);
        
        std::string num_str = compressLargeInteger(num.str());
        std::string den_str = compressLargeInteger(den.str());

        if (den != 1)
            return "(" + num_str + ", " + den_str + ", RationalNode)";
        else
            return num_str;
    }

    virtual const std::string getPreFix() const override
    {
        InfInt num = numerator(fraction);
        InfInt den = denominator(fraction);

        std::string num_str = compressLargeInteger(num.str());
        std::string den_str = compressLargeInteger(den.str());

        if (den != 1)
            return "RationalNode(" + num_str + ", " + den_str + ")";
        else
            return num_str;
    }

    InfInt getNumerator() const {return numerator(fraction);}
    InfInt getDenominator() const {return denominator(fraction);}

    bool isInteger() const {return getDenominator() == 1;}

    const InfRational& getFraction() const {return fraction;}

    virtual std::variant<std::monostate,InfRational,InfFloat> getValue() const override { return fraction;}
    virtual std::optional<InfFloat> approximate() const override { return fraction.convert_to<InfFloat>();} // very expensive

    virtual NodeType type() const override {return NodeType::ConcreteScalar;}


    virtual RationalNode* asRational() override {return this;}
    virtual const RationalNode* asRational() const override {return this;}
};


class Symbol: public virtual Node
{
protected:
    std::string name;
    
public:
    virtual Symbol* asSymbol()override {return this;}
    virtual const Symbol* asSymbol() const override {return this;}

    Symbol():name("NONE"){}
    explicit Symbol(const std::string& name):name(name){}
    explicit Symbol(const Symbol& other):name(other.name){}
    ~Symbol() = default;
    const std::string& getName() const{return name;}

    void setName(const std::string& name){this->name = name;}

    virtual const std::string getPostFix() const override {return toString();}
    virtual const std::string getPreFix() const override {return toString();}
    virtual const std::string toLaTeX(const LaTeXSettings& settings) const override;

    virtual bool isConstant() const = 0;

    virtual VariableNode* asVariable(){return nullptr;}
    virtual const VariableNode* asVariable()const{return nullptr;}

    virtual OperatorNode* asOperator(){return nullptr;}
    virtual const OperatorNode* asOperator()const{return nullptr;}


};

// proper variable, stateless 
class VariableNode: public Symbol
{
public:
    VariableNode():Symbol(){}
    explicit VariableNode(const std::string&name):Symbol(name){}
    VariableNode(const VariableNode& other):Symbol(other){}
    
    virtual const std::string toString() const override {return name;}

    virtual VariableNode* asVariable() override {return this;}
    virtual const VariableNode* asVariable()const override{return this;}

    virtual NodeType type() const override {return NodeType::Variable;}

    virtual bool isConstant() const override {return false;}
};

class SymbolicConstant : public VariableNode, public NumberNode
{
    std::variant<std::monostate,InfRational,InfFloat> val;
public:
    ~SymbolicConstant() = default;
    SymbolicConstant(){}
    explicit SymbolicConstant(const std::string& name,const InfFloat& val):VariableNode(name),val(val){}
    explicit SymbolicConstant(const std::string& name):VariableNode(name),val(std::monostate{}){}

    std::variant<std::monostate,InfRational,InfFloat> getValue()const override{return val;}
    std::optional<InfFloat> approximate() const override
    {
        if (const auto* value = std::get_if<InfFloat>(&val))
            return *value;
        else if(const auto* value = std::get_if<InfRational>(&val))
            return value->convert_to<InfFloat>(); // expensive
        return std::nullopt;
    }


    virtual const std::string toString() const override {return name;}
    virtual const std::string getPostFix() const override {return "("+name+",SymbolicConstant)";}
    virtual const std::string getPreFix() const override {return "SymbolicConstant("+name+")";}
    virtual const std::string toLaTeX(const LaTeXSettings& settings) const override {return toString();}
    virtual NodeType type() const override {return NodeType::SymbolicConstant;}

    virtual bool isConstant() const override {return true;}

    virtual Symbol* asSymbol() override {return this;}
    virtual const Symbol* asSymbol() const override {return this;}
    virtual NumberNode* asNumber() override {return this;}
    virtual const NumberNode* asNumber() const override {return this;}

    virtual SymbolicConstant* asSymbolicConstant() override {return this;}
    virtual const SymbolicConstant* asSymbolicConstant() const override {return this;}

};
class OperatorNode : public Symbol
{
private:
    bool constant; // whether or not it has a descendant that is purely symbolic, like a variable that represents an unknown
    const OpDefinition* op; // pointer to the definition of what the operator does
    vector<NodePtr> arguments; // list of the arguments of this operator
    void collectDescendants(vector<NodePtr>* out, std::set<NodePtr>& visited, bool(*predicate)(NodePtr) = nullptr) const;
public:
    OperatorNode(const vector<NodePtr>& args, const OpDefinition* op);
    OperatorNode(const OperatorNode& other);

    virtual bool isConstant() const override {return constant;}
    
    vector<NodePtr>& getArguments(){return arguments;}
    const vector<NodePtr>& getArguments() const {return arguments;}
    vector<NodePtr> getDescendants(bool(*predicate)(NodePtr) = nullptr) const;
    std::set<NodePtr> getDescendantsAsSet(bool(*predicate)(NodePtr) = nullptr) const;

    NodePtr getArgument(size_t index)
    {
        if(index >= arguments.size() || index < 0)
            throw std::runtime_error("Argument index out of bounds error!");
        return arguments[index];
    }

    const NodePtr getArgument(size_t index) const
    {
        if(index >= arguments.size() || index < 0)
            throw std::runtime_error("Argument index out of bounds error!");
        return arguments[index];
    }

    NodePtr remakeWithArgsFromInterval(size_t start, size_t end,const NodeContext& context) const;
    NodePtr remakeWithoutArgument(size_t element,const NodeContext& context) const;

    const OpDefinition* getDefinition() const {return op;}
    void acquireArguments(const vector<NodePtr>& args)
    {
        this->arguments = std::move(args);
    }
    void setArguments(const vector<NodePtr>& args)
    {
        this->arguments = args;
    }
    //canonicallize the operator's arguments for easy comparisons

    virtual const std::string toString() const override;
    virtual const std::string toLaTeX(const LaTeXSettings& settings) const override;


    virtual OperatorNode* asOperator() override{return this;}
    virtual const OperatorNode* asOperator()const override{return this;}
    
    // sameOperator(OperatorNode a,OperatorNode b) if and only if its name is identical
    virtual bool sameOperator(const NodePtr other) const;
    
    virtual NodeType type() const override {return NodeType::Operator;}

    virtual const std::string getPostFix() const override 
    {

          
        std::string str = "(";
        if(arguments.size() < 1)
        {
            return str + name +")";
        }
        str+= arguments[0]->getPostFix();
        for(size_t i=1;i<arguments.size();i++)
        {
            str+= ", " +arguments[i]->getPostFix();
        }
        str+= ", "+ name +")";
        return str;
    }

    virtual const std::string getPreFix() const override 
    {

          
        std::string str = name+"(";
        if(arguments.size() < 1)
        {
            return str + ")";
        }
        str+= arguments[0]->getPreFix();
        for(size_t i=1;i<arguments.size();i++)
        {
            str+= ", " +arguments[i]->getPreFix();
        }
        str+= ")";
        return str;
    }

    virtual bool owns(const NodePtr other) const override;
    virtual bool isSubstitutable() const override;

    static OpPtr unify(OpPtr opToSimplify,const NodeContext& context);
    static NodePtr simplify(OpPtr opToSimplify,const NodeContext& context);
    static NodePtr localSimplify(OpPtr opToSimplify,const NodeContext& context);
    static NodePtr expand(OpPtr opToExpand,const NodeContext& context);
    static NodePtr canonicalize(OpPtr opToSimplify,const NodeContext& context);
    static NodePtr factorize(OpPtr opToFactorize,const NodeContext& context){return factorize(opToFactorize,context,Config::FactoringSettings());}
    static NodePtr factorize(OpPtr opToFactorize,const NodeContext& context, Config::FactoringSettings settings);

    // Preconditions: opToApproximate must not contain any unsubstituted variables
    // It can only accept an operator with constant approximatables inside.
    // Will substitute 0 if it encounters a variable node.
    static InfFloat approximate(OpPtr opToApproximate,const NodeContext& context);
};


static std::string toString(InfFloat value)
{
    std::ostringstream out;
    out << std::setprecision(15) << std::fixed << value;
    std::string str = out.str();
    
    // clean
    str.erase(str.find_last_not_of('0') + 1, std::string::npos);
    if (str.back() == '.') {
        str.pop_back();
    }
    return str;
}

static std::string toString(InfInt value)
{
    return value.str(); // stub for now
}
class SoftCasting
{
public:
    static SymbolPtr toSymbol(const NodePtr node);
     // purposefully fails if the node is a SymbolicConstant
    static NumberPtr toRawNumber(const NodePtr node);
    static NumberPtr toNumber(const NodePtr node);

    static RationalPtr toRational(const NodePtr node);
    static RationalPtr toRational(const NumberPtr node);

    static VariablePtr toVariable(const SymbolPtr node);
    static VariablePtr toVariable(const NodePtr node);
    static OpPtr toOperator(const SymbolPtr node);
    static OpPtr toOperator(const NodePtr node);
};


};