#pragma once
#include "Config.hpp"
#include <optional>
#include <chrono>
#include "../Structure/Nodes.hpp"
#include "Operations.hpp"

namespace AST
{

    // funny debug struct
    struct StepTimer {
        const char* name;
        std::chrono::steady_clock::time_point t = std::chrono::steady_clock::now();
        void lap(const char* newName)
        {
            auto now = std::chrono::steady_clock::now();
            double ms = std::chrono::duration<double, std::milli>(now - t).count();
            if (ms > 0.5) std::cout << name << ": " << ms << "ms\n";

            t = now;

            name = newName;
        }
        ~StepTimer() {
            lap(nullptr);
        }


    };

    class Utilities
    {
    public:
        
        static bool isNegative(ScalarNodePtr node){
            if(auto rat = SoftCasting::toRational(node); rat && rat->getFraction()<0)
                return true;
            auto op = SoftCasting::toOperator<NodeKind::Number>(node);
            if(op && op->is<Multiply>())
                if(auto rat = SoftCasting::toRational(op->getArgument(0)); rat && rat->getFraction() < 0)
                    return true;
            return false;
        };

        static double percent(double a, double b)
        {
            return 100.0 * a / std::max<double>(b, 1);
        }

        // A univariate polynomial only has two special conditions, that the coeffs cannot depend on the base, and for all degrees, degree >=0
        struct UnivariatePolynomial
        {
            // represents the coeff and degree in something like 5x^2
            
            struct MonomialData 
            {
                ScalarNodePtr coeff;// "coefficients" can be any sub expression
                InfInt degree; // must be non negative

                bool operator ==(const MonomialData& other)const{ return coeff == other.coeff && degree == other.degree;}
                bool operator !=(const MonomialData& other)const{ return !(*this == other);}

                inline std::string toString()  const{return "coeff: [" + coeff->toString()+"], degree:[" + degree.str() + "]";}   
            };

            ScalarNodePtr base; // one singular base
            vector<MonomialData> terms; // data for each term in the addition

            bool operator ==(const UnivariatePolynomial& other)const{ return base == other.base && terms == other.terms;}
            bool operator !=(const UnivariatePolynomial& other)const{ return !(*this == other);}
        
            std::string toString()  const
            {
                std::string res = "base: [" + base->toString()+"], terms: {";
                for(const auto& term:terms)
                    res+=term.toString() +", ";
                res+="}";
                return res;
            }   
        };

        static void primeFactorize(InfInt n, vector<InfInt>& out);
        static void simplifyRoot(unsigned long long rootSize,const InfInt& inRadicand, InfInt& outCoeff, InfInt& outRadicand);

        static std::unordered_map<ScalarNodePtr,ScalarNodePtr> extractFactors(const ScalarNodePtr& node, const NodeContext& context);
        // find the symbolic gcd of the arguments passed in
        // returns the gcd directly 
        // the returned NodePtr a is the factor such that for any operator f that distributes over multiplication,
        // f(a*b,a*c,a*d,...) = a*f(b,c,d,...)
        // prime example: 5x^2 - 5x = 5x(x-1) so the function returns 5x and outputs the factored arguments
        // specifically the greatest factor
        // defaults to returning a NodePtr to the multiplicative identity 1 if there is no gcd better than 1
        static ScalarNodePtr symbolicGcd(const ArgRange<NodeKind::Number>& arguments, vector<ScalarNodePtr>& factorsLeft,const NodeContext& context);

        static ScalarNodePtr fromMonomial(const ScalarNodePtr& base,const NodeContext& context, const UnivariatePolynomial::MonomialData& data);
        static ScalarNodePtr fromUnivariate(const UnivariatePolynomial& in,const NodeContext& context);

        static std::optional<UnivariatePolynomial> toUnivariate(ScalarNodePtr in, ScalarNodePtr base,const NodeContext& context);

        static std::optional<UnivariatePolynomial> tryConvertToUnivariate(ScalarOpPtr addition,const NodeContext& context, Config::BasePickingSettings settings);
        static std::optional<UnivariatePolynomial> tryConvertToUnivariate(ScalarOpPtr addition,const NodeContext& context){return tryConvertToUnivariate(addition,context,Config::BasePickingSettings());}

        // factors by grouping for all slice sizes smaller than the amount of terms in a that cleanly divide a
        // for example, when starting with slices of size 2, it factors x^3+2x^2+x+2 -> x^2(x+2) + 1(x+2) -> (x+2)(x^2+1) 
        static std::optional<UnivariatePolynomial> factorByGrouping(const UnivariatePolynomial& a, UnivariatePolynomial& factorsLeft,const NodeContext& context);
        // tries to perform factor by grouping for one specific slice size, see function above
        static std::optional<UnivariatePolynomial> factorByGrouping(const UnivariatePolynomial& a, UnivariatePolynomial& factorsLeft,const NodeContext& context, size_t sliceSize);

        // classic polynomial long division
        // returns the quotient and remainder after dividing
        // supports psuedo division, which avoids fractions 
        static std::optional<std::pair<UnivariatePolynomial,UnivariatePolynomial>> polyLongDiv(const UnivariatePolynomial& p, const UnivariatePolynomial& q,const NodeContext& context, bool psuedo = false);
        static ScalarNodePtr constructASTFromPolyDiv(const std::pair<UnivariatePolynomial,UnivariatePolynomial>& divisionRes, const UnivariatePolynomial& divisor,const NodeContext& context);
        
        // finds the gcd polynomial between them if it exists
        // performs an algorithm called the "euclidean algorithm"
        static std::optional<UnivariatePolynomial> polyGCD(UnivariatePolynomial a, UnivariatePolynomial b,const NodeContext& context);

        static std::optional<ScalarNodePtr> coeffGCD(const UnivariatePolynomial &a, UnivariatePolynomial &reduced,const NodeContext& context);

        struct RepeatedFactor {
            UnivariatePolynomial poly;
            InfInt multiplicity;
        };

        // finds repeated factors in a polynomial by leveraging the fact that the derivative of a polynomial lowers all degrees by one
        // if a factor is present within the gcd with the derivative, that means it has multiplicity of at least 2
        // this function is for removing those factors, it returns the repeated factors (with multiplicty baked into the struct)
        static vector<RepeatedFactor> factorOutRepeated(const UnivariatePolynomial& in, UnivariatePolynomial& outputAfterDividing,const NodeContext& context);

        // takes the gcd of the degrees and substitutes such that something like x^4-5x^2+6 -> u^2-5u+6 where u=x^2
        // prefers to substitute such that the degree after reduction is the targetDegree, if not possible, just uses gcd
        // target degree must be positive
        static std::optional<UnivariatePolynomial> reduceByDegreeGcd(const UnivariatePolynomial &poly,const NodeContext& context, InfInt targetDegree = -1); // -1 for default

        // passing in a non quadratic polynomial simply returns nullptr, so be careful
        // returns the factored form of the quadratic after computing both roots
        // assumes the quadratic is already sorted
        // complex decides if to factor imaginary roots
        // selective decides to ignore the factorization if it causes expression bloat
        static ScalarNodePtr quadraticFormula(const UnivariatePolynomial& quadratic,const NodeContext& context, Config::FactoringSettings settings);



        static std::string stripWhitespace(const std::string& str) {
            auto start = std::find_if_not(str.begin(), str.end(), [](unsigned char ch) { return std::isspace(ch); });
            auto end = std::find_if_not(str.rbegin(), str.rend(), [](unsigned char ch) { return std::isspace(ch); }).base();
            return (start < end) ? std::string(start, end) : "";
        }
    };
}