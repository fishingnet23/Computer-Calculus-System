#pragma once
#include "NodePointers.hpp"
#include "BaseNode.hpp"
#include "VariableNode.hpp"
#include <variant>
#include <optional>
#include <set>

namespace AST
{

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

// stateless
class NumberNode: public virtual Node
{

public:
    NumberNode(){kind = NodeKind::Number;}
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

    RationalNode(allocator_type alloc = {}):fraction(0,1){}
    explicit RationalNode(long long num, long long den,allocator_type alloc = {}):fraction(num,den){}
    explicit RationalNode(const InfInt& num, const InfInt& den,allocator_type alloc = {}):fraction(num,den){}
    RationalNode(long long n,allocator_type alloc = {}):fraction(n,1){}
    RationalNode(const InfInt& n,allocator_type alloc = {}):fraction(n,1){}
    RationalNode(const InfFloat& v,allocator_type alloc = {}):fraction(v.convert_to<InfRational>()){}
    RationalNode(const InfRational& r,allocator_type alloc = {}):fraction(r){}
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

    virtual NodeStructuralType type() const override {return NodeStructuralType::ConcreteValue;}


    virtual RationalNode* asRational() override {return this;}
    virtual const RationalNode* asRational() const override {return this;}
};

class SymbolicConstant : public VariableNode, public NumberNode
{
    std::variant<std::monostate,InfRational,InfFloat> val;
public:
    ~SymbolicConstant() = default;
    SymbolicConstant(){kind = NodeKind::Number;}
    explicit SymbolicConstant(const std::string& name,const InfFloat& val):VariableNode(name),val(val){kind = NodeKind::Number;}
    explicit SymbolicConstant(const std::string& name):VariableNode(name),val(std::monostate{}){kind = NodeKind::Number;}

    std::variant<std::monostate,InfRational,InfFloat> getValue()const override{return val;}
    std::optional<InfFloat> approximate() const override
    {
        if (const auto* value = std::get_if<InfFloat>(&val))
            return *value;
        else if(const auto* value = std::get_if<InfRational>(&val))
            return value->convert_to<InfFloat>(); // expensive
        return std::nullopt;
    }


    virtual const std::string toString() const override {return (std::string)name;}
    virtual const std::string getPostFix() const override {return "("+(std::string)name+",SymbolicConstant)";}
    virtual const std::string getPreFix() const override {return "SymbolicConstant("+(std::string)name+")";}
    virtual const std::string toLaTeX(const LaTeXSettings& settings) const override {return toString();}
    virtual NodeStructuralType type() const override {return NodeStructuralType::SymbolicConstant;}

    virtual bool isConstant() const override {return true;}

    virtual Symbol* asSymbol() override {return this;}
    virtual const Symbol* asSymbol() const override {return this;}
    virtual NumberNode* asNumber() override {return this;}
    virtual const NumberNode* asNumber() const override {return this;}

    virtual SymbolicConstant* asSymbolicConstant() override {return this;}
    virtual const SymbolicConstant* asSymbolicConstant() const override {return this;}

};

}