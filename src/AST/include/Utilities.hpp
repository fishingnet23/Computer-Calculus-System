#pragma once
#include "Config.hpp"
#include "../Structure/Nodes.hpp"
namespace AST
{
    class Utilities
    {
    public:

        struct MonomialData // represents the coeff and degree in something like 5x^2
        {
            InfRational coeff;
            InfRational degree;
        };

        struct Polynomial
        {
            NodePtr base; // one singular base
            std::vector<MonomialData> terms; // data for each term in the addition
        };
        
        static void primeFactorize(InfInt n, std::vector<InfInt>& out);
        static void simplifyRoot(unsigned long long rootSize,const InfInt& inRadicand, InfInt& outCoeff, InfInt& outRadicand);

        static std::unordered_map<NodePtr,NodePtr> extractFactors(const NodePtr& node);
        // find the symbolic gcd of the arguments passed in
        // returns the gcd directly 
        // the returned NodePtr a is the factor such that for any operator f that distributes over multiplication,
        // f(a*b,a*c,a*d,...) = a*f(b,c,d,...)
        // prime example: 5x^2 - 5x = 5x(x-1) so the function returns 5x and outputs the factored arguments
        // specifically the greatest factor
        // defaults to returning a NodePtr to the multiplicative identity 1 if there is no gcd better than 1
        static NodePtr symbolicGcd(const std::vector<NodePtr>& arguments, std::vector<NodePtr>& factorsLeft);


        // tries to convert the node to a a*x^b form by extracting a coeff and degree, returns the base
        // can fail, and if it does, returns garbage data. Check success.
        static NodePtr toMonomialView(NodePtr node,MonomialData& data, bool& success); 
        // tries to convert the addition node into a polynomial, if there isn't a common base, it will mark a failure.
        // precondition: the NodePtr must point to an addition node or atomic symbol, otherwise, the function will fail.
        // the node must also be after cannonicalization!
        // postcondition: The polynomial object returned may not be valid, you must handle failure
        static Polynomial toPolynomial(NodePtr addition, bool& success);
        // rebuilds an AST tree from a polynomial representation, specifically reverses the toPolynomial function for valid inputs of that function
        static NodePtr fromPolynomial(const Polynomial& poly);

        // Uses polynomial long division on the divedend and divisor to find the shared factor/s
        // returns the quotient and puts the remainder into remainderOut
        static Polynomial polynomialDivision(const Polynomial& dividend, const Polynomial& divisor, Polynomial& remainderOut);
    };
}