#include <iostream>
#include "TestTypes/CannonizeTest.hpp"
#include "TestTypes/InverseTest.hpp"
#include "TestTypes/SimplificationTest.hpp"
#include "TestTypes/ExpansionTest.hpp"
#include "TestTypes/FactorizerTest.hpp"
#include <fstream>
#include <filesystem>



static CanonizeTest<AST::NodeKind::Number> testNumberCannonizer(AST::NodeContext& context,std::ostream& report)
{
    CanonizeTest<AST::NodeKind::Number> cannonize(context);
    // cannonize.hideDescriptions();
    cannonize.showDescriptions(); // uncomment to enable descriptions


//-----Addition
    // Basic identities
    cannonize.test("x+0", "x", "Right additive identity");
    cannonize.test("0+x", "x", "Left additive identity");
    cannonize.test("x+(-x)", "0", "Additive inverse");
    cannonize.test("(-x)+x", "0", "Additive inverse");

    // Constant folding
    cannonize.test("2+3", "5", "Constant addition");
    cannonize.test("2+3+4", "9", "N-ary constant addition");
    cannonize.test("x+2+3", "x+5", "Constant collection");
    cannonize.test("2x+3x", "5x", "Like term collection");
    cannonize.test("2x+3x+5x", "10x", "Multiple like terms");
    cannonize.test("x+x", "2x", "Variable addition");
    cannonize.test("x+x+x", "3x", "N-ary variable addition");

    // Commutativity and associativity
    cannonize.test("x+y", "x+y", "Variable addition");
    cannonize.test("y+x", "x+y", "Addition commutativity");
    cannonize.test("(x+y)+z", "x+y+z", "Addition associativity");
    cannonize.test("x+(y+z)", "x+y+z", "Addition flattening");

    // Multiple variables
    cannonize.test("2x+3y+4x", "6x+3y", "Multiple variable collection");
    cannonize.test("a+b+a+b", "2a+2b", "Multiple like term collection");
    cannonize.test("3x+2y+5x+7y", "8x+9y", "Multiple variable collection");

    // Coefficient edge cases
    cannonize.test("0x+5y", "5y", "Zero coefficient elimination");
    cannonize.test("-x+x+y", "y", "Inverse cancellation");
    cannonize.test("(-2x)+5x", "3x", "Negative coefficient addition");
    cannonize.test("2(x)+3(x)", "5x", "Parenthesized like terms");

//---------- Subtraction
    // Basic identities
    cannonize.test("x-0", "x", "Right subtraction identity");
    cannonize.test("0-x", "-x", "Subtraction from zero");
    cannonize.test("x-x", "0", "Self subtraction");
    cannonize.test("x-(-x)", "2x", "Subtracting negative variable");
    cannonize.test("(-x)-x", "-2x", "Negative variable subtraction");

    // Constant folding
    cannonize.test("5-3", "2", "Constant subtraction");
    cannonize.test("3-5", "-2", "Negative constant subtraction");
    cannonize.test("x+5-3", "x+2", "Constant collection through subtraction");
    cannonize.test("10-x-5", "5-x", "Multiple subtraction");

    // Like terms
    cannonize.test("5x-2x", "3x", "Like term subtraction");
    cannonize.test("2x-5x", "-3x", "Negative like term subtraction");
    cannonize.test("x-x+x", "x", "Partial cancellation");
    cannonize.test("3x-2x-x", "0", "Complete cancellation");
    cannonize.test("5x-2y-3x", "2x-2y", "Multiple variable subtraction");

    // Subtraction associativity and grouping
    cannonize.test("(x-y)-z", "x-y-z", "Left associative subtraction");
    cannonize.test("x-(y-z)", "x-y+z", "Right grouped subtraction");
    cannonize.test("x-(y+z)", "x-y-z", "Subtraction distribution");
    cannonize.test("(x+y)-z", "x+y-z", "Subtraction of sum");
    cannonize.test("(x-y)-(z-w)", "x-y-z+w", "Nested subtraction");

    // Mixed expressions
    cannonize.test("2x-(x+3)", "x-3", "Subtraction of polynomial");
    cannonize.test("(x+2)-(x-2)", "4", "Polynomial cancellation");
    cannonize.test("3x+2-(x+5)", "2x-3", "Mixed polynomial subtraction");
//----Negation
    // Basic negation
    cannonize.test("-0", "0", "Negation of zero");
    cannonize.test("-1", "-1", "Negation of one");
    cannonize.test("--x", "x", "Double negation");
    cannonize.test("---x", "-x", "Triple negation");
    cannonize.test("----x", "x", "Quadruple negation");
    cannonize.test("-(-(-x))", "-x", "Nested negation");

    // Negation of expressions
    cannonize.test("-(x+y)", "-x-y", "Negation distribution over addition");
    cannonize.test("-(x-y)", "-x+y", "Negation distribution over subtraction");
    cannonize.test("-(-x+y)", "x-y", "Negation of mixed expression");
    cannonize.test("-(x+y+z)", "-x-y-z", "N-ary negation distribution");

    // Negation and coefficients
    cannonize.test("-2x", "-2x", "Negative coefficient");
    cannonize.test("-(-2x)", "2x", "Double negative coefficient");
    cannonize.test("-(-3x+2y)", "3x-2y", "Negation of multiple terms");
    cannonize.test("-(2x-5y)", "-2x+5y", "Negation of polynomial");

    // Negation and multiplication
    cannonize.test("(-x)*(-y)", "x*y", "Two negative factors");
    cannonize.test("(-x)*y", "-x*y", "Single negative factor");
    cannonize.test("-(x*y)", "-x*y", "Negation of product");
    cannonize.test("-2*(-3x)", "6x", "Negative coefficient multiplication");

//--- multiplication
    // Identity and annihilation
    cannonize.test("x*0", "0", "Right zero annihilation");
    cannonize.test("0*x", "0", "Left zero annihilation");
    cannonize.test("x*1", "x", "Right multiplicative identity");
    cannonize.test("1*x", "x", "Left multiplicative identity");
    cannonize.test("x*(-1)", "-x", "Multiplication by negative one");
    cannonize.test("(-1)*x", "-x", "Negative one multiplication");

    // Constant folding
    cannonize.test("2*3", "6", "Constant multiplication");
    cannonize.test("2*3*4", "24", "N-ary constant multiplication");
    cannonize.test("2*x*3", "6x", "Constant collection");
    cannonize.test("2*3*x*y", "6x*y", "Multiple constant collection");

    // Variable multiplication
    cannonize.test("x*x", "x^2", "Self multiplication");
    cannonize.test("x*x*x", "x^3", "Repeated variable multiplication");
    cannonize.test("x*y", "x y", "Variable multiplication");
    cannonize.test("y*x", "x y", "Multiplication commutativity");
    cannonize.test("(x*y)*z", "x y z", "Multiplication associativity");
    cannonize.test("x*(y*z)", "x y z", "Multiplication flattening");

    // Exponent combination
    cannonize.test("x^2*x^3", "x^5", "Same base exponent addition");
    cannonize.test("x^a*x^b", "x^(a+b)", "Symbolic exponent addition");
    cannonize.test("x^2*x", "x^3", "Exponent one combination");
    cannonize.test("x^0*x^5", "x^5", "Degree zero combination");
    cannonize.test("x^-2*x^5", "x^3", "Negative exponent combination");

    // Coefficients and degrees
    cannonize.test("2x*3x", "6x^2", "Coefficient and degree multiplication");
    cannonize.test("2x^2*3x^3", "6x^5", "Coefficient and degree propagation");
    cannonize.test("(-2x)*3x", "-6x^2", "Negative coefficient propagation");
    cannonize.test("(-2x)*(-3x)", "6x^2", "Double negative coefficient propagation");

    // Distribution
    cannonize.test("x*(y+z)", "x y+x z", "Right distributive property");
    cannonize.test("(x+y)*z", "x z+y z", "Left distributive property");
    cannonize.test("2*(x+y)", "2x+2y", "Scalar distribution");
    cannonize.test("(x+1)*2", "2x+2", "Right scalar distribution");
    cannonize.test("(x+y)*(a+b)", "x*a+x*b+y*a+y*b", "Binomial distribution");
    cannonize.test("(x+1)*(x+2)", "x^2+3x+2", "Polynomial multiplication");
    cannonize.test("(x+y)^2", "x^2+2x*y+y^2", "Binomial square expansion");
    cannonize.test("(x+y)*(x-y)", "x^2-y^2", "Difference of squares");
//---- division
    // Basic identities
    cannonize.test("0/x", "0", "Zero numerator");
    cannonize.test("x/1", "x", "Division by one");
    cannonize.test("x/x", "1", "Self division");
    cannonize.test("0/5", "0", "Zero divided by constant");
    cannonize.test("5/1", "5", "Constant division identity");

    // Constant folding
    cannonize.test("6/2", "3", "Constant division");
    cannonize.test("10/2", "5", "Integer division");
    cannonize.test("2/4", "1/2", "Fractional constant division");

    // Negative division
    cannonize.test("(-x)/y", "-(x/y)", "Negative numerator");
    cannonize.test("x/(-y)", "-(x/y)", "Negative denominator");
    cannonize.test("(-x)/(-y)", "x/y", "Double negative division");
    cannonize.test("(-6)/2", "-3", "Negative constant numerator");
    cannonize.test("6/(-2)", "-3", "Negative constant denominator");

    // Reciprocal identities
    cannonize.test("1/(1/x)", "x", "Reciprocal of reciprocal");
    cannonize.test("x*(1/x)", "1", "Multiplication by reciprocal");
    cannonize.test("(1/x)*x", "1", "Reciprocal multiplication");
    cannonize.test("x^-1", "1/x", "Negative exponent to reciprocal");
    cannonize.test("1/x^-1", "x", "Reciprocal of negative exponent");

    // Exponent manipulation
    cannonize.test("x^5/x^2", "x^3", "Same base exponent subtraction");
    cannonize.test("x^2/x^5", "x^-3", "Negative resulting exponent");
    cannonize.test("x^a/x^b", "x^(a-b)", "Symbolic exponent subtraction");
    cannonize.test("(x^2*y)/x", "x*y", "Partial factor cancellation");
    cannonize.test("(x*y)/x", "y", "Numerator factor cancellation");
    cannonize.test("(x*y)/(x*z)", "y/z", "Multiple factor cancellation");

    // Nested division
    cannonize.test("(x/y)/z", "x/(y*z)", "Left associative division");
    cannonize.test("x/(y/z)", "x*z/y", "Right grouped division");
    cannonize.test("x/(y*y)", "x/y^2", "Repeated denominator factor");
    cannonize.test("(x/y)*(y/z)", "x/z", "Cross multiplication cancellation");

    // Coefficient handling
    cannonize.test("6x/3", "2x", "Coefficient division");
    cannonize.test("6x/2x", "3", "Coefficient and variable cancellation");
    cannonize.test("4x^3/2x", "2x^2", "Coefficient and degree division");
    cannonize.test("2x^2/4x^5", "1/(2x^3)", "Negative degree and coefficient propagation");

//--- Exponentiation
    // Basic identities
    cannonize.test("x^0", "1", "Zero exponent");
    cannonize.test("x^1", "x", "First power identity");
    cannonize.test("1^x", "1", "Base one");
    cannonize.test("0^x", "0", "Base zero");
    cannonize.test("2^0", "1", "Constant zero exponent");
    cannonize.test("2^1", "2", "Constant first power");
    cannonize.test("2^3", "8", "Constant exponentiation");

    // Negative exponents
    cannonize.test("x^-1", "1/x", "Negative first exponent");
    cannonize.test("x^-2", "1/x^2", "Negative exponent");
    cannonize.test("x^-3", "1/x^3", "Negative exponent conversion");
    cannonize.test("(x^2)^-1", "1/x^2", "Negative power of power");

    // Exponent laws
    cannonize.test("x^2*x^3", "x^5", "Multiplication of equal bases");
    cannonize.test("x^5/x^2", "x^3", "Division of equal bases");
    cannonize.test("(x^2)^3", "x^6", "Power of a power");
    cannonize.test("(x^a)^b", "x^(a*b)", "Symbolic power of power");
    cannonize.test("x^(a+b)", "x^a*x^b", "Power of sum distribution");
    cannonize.test("x^(a-b)", "x^a/x^b", "Power of difference distribution");

    // Powers of products
    cannonize.test("(x*y)^2", "x^2*y^2", "Power of product");
    cannonize.test("(x*y)^3", "x^3*y^3", "Cubic power of product");
    cannonize.test("(2x)^2", "4x^2", "Coefficient exponentiation");
    cannonize.test("(3x)^3", "27x^3", "Coefficient cubic exponentiation");
    cannonize.test("(2x*y)^2", "4x^2y^2", "Multiple coefficient and degree propagation");

    // Powers of sums
    cannonize.test("(x+1)^2", "x^2+2x+1", "Binomial square");
    cannonize.test("(x+2)^2", "x^2+4x+4", "Binomial square with coefficients");
    cannonize.test("(x+1)^3", "x^3+3x^2+3x+1", "Binomial cube");
    cannonize.test("(x-1)^2", "x^2-2x+1", "Negative binomial square");
    cannonize.test("(x-1)^3", "x^3-3x^2+3x-1", "Negative binomial cube");

    // Nested expressions
    cannonize.test("((x+1)^2)^2", "x^4+4x^3+6x^2+4x+1", "Nested polynomial powers");
    cannonize.test("(x^2+1)^2", "x^4+2x^2+1", "Power of polynomial");

    cannonize.test("5*1/5*33^(1/2)*33^(1/3)", "33^(5/6)", "Rational normalization");
    cannonize.test("10^(1/5)*10^(1/5)*(1/10)^(-1/5)*10^(1/5)*(1/10)^(-1/5)", "10", "Nth root in rational form normalization");

//----Logarithms
    // Basic identities
    cannonize.test("ln(1)", "0", "Natural logarithm of one");
    cannonize.test("ln(e)", "1", "Natural logarithm of e");
    cannonize.test("log(1,2)", "0", "Logarithm of one");
    cannonize.test("log(2,2)", "1", "Logarithm of base");
    cannonize.test("log(3,3)", "1", "Logarithm of base");

    // Exponent and logarithm inverses
    cannonize.test("log(2^x,2)", "x", "Logarithm and exponent inverse");
    cannonize.test("log(3^x,3)", "x", "Logarithm and exponent inverse");
    cannonize.test("2^log(x,2)", "x", "Exponent and logarithm inverse");
    cannonize.test("3^log(x,3)", "x", "Exponent and logarithm inverse");
    cannonize.test("ln(exp(x))", "x", "Natural logarithm inverse");
    cannonize.test("exp(ln(x))", "x", "Natural exponential inverse");

    // Power rules
    cannonize.test("log(x^2,2)", "2*log(x,2)", "Logarithm power rule");
    cannonize.test("log(x^3,2)", "3*log(x,2)", "Logarithm cubic power rule");
    cannonize.test("log(2^x,3)", "x*log(2,3)", "Symbolic exponent extraction");
    cannonize.test("log(3^x,2)", "x*log(3,2)", "Symbolic exponent extraction");

    cannonize.test("log(x^6,x^2)", "3", "Base shifting logarithm");
    cannonize.test("log(x^12,x^4)", "3", "Base shifting logarithm");
    cannonize.test("log(x,x^3)", "1/3", "Base shifting logarithm");

    cannonize.test("ln(x^2)", "2*ln(x)", "Natural logarithm power rule");

    // Product and quotient rules
    cannonize.test("log(x*y,2)", "log(x,2)+log(y,2)", "Logarithm product rule");
    cannonize.test("log(x/y,2)", "log(x,2)-log(y,2)", "Logarithm quotient rule");
    cannonize.test("ln(x*y)", "ln(x)+ln(y)", "Natural logarithm product rule");
    cannonize.test("ln(x/y)", "ln(x)-ln(y)", "Natural logarithm quotient rule");

    // Nested expressions
    cannonize.test("(x+2)^log(5,x+2)", "5", "Nested logarithm and exponent inverse");
    cannonize.test("(x+2)^log(5x,x+2)", "5x", "Nested expression logarithm inverse");
    cannonize.test("log((x+1)^2, x+1)", "2", "Nested logarithm simplification");

//--- Square roots
    // Basic identities
    cannonize.test("sqrt(0)", "0", "Square root of zero");
    cannonize.test("sqrt(1)", "1", "Square root of one");
    cannonize.test("sqrt(4)", "2", "Square root of perfect square");
    cannonize.test("sqrt(9)", "3", "Square root of perfect square");
    cannonize.test("sqrt(16)", "4", "Square root of perfect square");
    cannonize.test("sqrt(25)", "5", "Square root of perfect square");

    // Fractional exponent conversion
    cannonize.test("sqrt(x)", "x^(1/2)", "Square root to fractional exponent");
    cannonize.test("sqrt(x^2)", "x", "Square root of squared variable"); // Domain assumption: x >= 0
    cannonize.test("sqrt(x^4)", "x^2", "Square root of fourth power");
    cannonize.test("sqrt(x^6)", "x^3", "Square root of sixth power"); // Domain assumption: x >= 0

    // Nested roots
    cannonize.test("sqrt(sqrt(x))", "x^(1/4)", "Nested square roots");
    cannonize.test("sqrt(x^2*y^2)", "x*y", "Square root of product of squares"); // Domain assumptions
    cannonize.test("sqrt(x)*sqrt(x)", "x", "Square root multiplication");

    // Coefficient propagation
    cannonize.test("sqrt(4x^2)", "2x", "Coefficient and degree propagation"); // Domain assumption: x >= 0
    cannonize.test("sqrt(9x^4)", "3x^2", "Square root of coefficient and degree");
    cannonize.test("sqrt(16x^6)", "4x^3", "Square root of higher degree"); // Domain assumption: x >= 0

    // Square root and exponentiation
    cannonize.test("sqrt(x)^2", "x", "Square root squared");
    cannonize.test("sqrt(x^2)^2", "x^2", "Nested square root and power");
    

// ---- symbolic constant manipulations

    cannonize.test("500*2*e*e*pi/2","500e^2*pi", "Treat constants as variables and collect coeffecients");
    cannonize.test("(x+e)^2","x^2 + 2e*x + e^2", "Polynomial expansion with e");

// ----complex numbers
    cannonize.test("sqrt(-1)sqrt(-1)", "-1", "complex root bypass, infamous i^2 = -1");
    cannonize.test("sqrt(-1)sqrt(-1)sqrt(-1)sqrt(-1)", "1", "complex root bypass ,i^4 = 1");

    cannonize.test("sqrt(-5)", "sqrt(5)*i", "Applying definition of i");
    cannonize.test("sqrt(-25)", "5*i", "Applying definition of i");
    cannonize.test("sqrt(-125)", "5^(3/2)*i", "Applying definition of i");
    cannonize.test("sqrt(-16)", "4i", "Applying definition of i");
    cannonize.test("(5i)^3", "-125i", "Applying definition of i");
    cannonize.test("(a+b*i)(c+d*i)", "a*c - b*d + a*d*i + b*c*i", "Complex number multiplication definition");
    cannonize.test("(a+b*i)(a-b*i)", "a^2 + b^2", "Multiplying complex number by its conjugate");
    cannonize.test("(a+b*i)^2", "a^2 + 2*a*b*i -b^2", "squaring a complex number");


// ----sin
    // Basic identities
    cannonize.test("sin(0)", "0", "Sine of zero");
    cannonize.test("sin(-x)", "-sin(x)", "Sine odd symmetry");
    cannonize.test("sin(-(-x))", "sin(x)", "Nested negative argument");
    cannonize.test("sin(x)", "sin(x)", "Sine preservation");

    // Constant evaluation (if implemented)
    cannonize.test("sin(0)", "0", "Constant sine evaluation");
    cannonize.test("sin(pi/2)", "1", "Sine of pi over two");
    cannonize.test("sin(pi)", "0", "Sine of pi");
    cannonize.test("sin(3*pi/2)", "-1", "Sine of three pi over two");

    // Nested functions
    cannonize.test("sin(-cos(x))", "-sin(cos(x))", "Negated nested cosine");
    cannonize.test("sin(cos(-x))", "sin(cos(x))", "Nested even function");
    cannonize.test("sin(sin(-x))", "-sin(sin(x))", "Nested odd functions");

    // Multiplication and powers
    cannonize.test("sin(x)^1", "sin(x)", "Sine first power");
    cannonize.test("sin(x)^0", "1", "Sine zero power");
    cannonize.test("2*sin(x)", "2sin(x)", "Sine coefficient");
    cannonize.test("sin(x)*sin(x)", "sin(x)^2", "Sine self multiplication");
// ---- cos
    // Basic identities
    cannonize.test("cos(0)", "1", "Cosine of zero");
    cannonize.test("cos(-x)", "cos(x)", "Cosine even symmetry");
    cannonize.test("cos(-(-x))", "cos(x)", "Nested negative argument");
    cannonize.test("cos(x)", "cos(x)", "Cosine preservation");

    // Constant evaluation (if implemented)
    cannonize.test("cos(0)", "1", "Constant cosine evaluation");
    cannonize.test("cos(pi/2)", "0", "Cosine of pi over two");
    cannonize.test("cos(pi)", "-1", "Cosine of pi");
    cannonize.test("cos(2*pi)", "1", "Cosine of two pi");

    // Nested functions
    cannonize.test("cos(-sin(x))", "cos(sin(x))", "Even symmetry of nested sine");
    cannonize.test("cos(cos(-x))", "cos(cos(x))", "Nested even functions");
    cannonize.test("cos(sin(-x))", "cos(sin(x))", "Nested odd function");

    // Multiplication and powers
    cannonize.test("cos(x)^1", "cos(x)", "Cosine first power");
    cannonize.test("cos(x)^0", "1", "Cosine zero power");
    cannonize.test("cos(x)*cos(x)", "cos(x)^2", "Cosine self multiplication");

    // trig identities
    cannonize.test("sin(x)^2","1-cos(x)^2","Basis change");
    cannonize.test("1-sin(x)^2","cos(x)^2","Basis change");

    cannonize.test("sin(x)^2+cos(x)^2","1","Pythagoras");

// ---- derivatives
    // Constants
    cannonize.test("derivative(0,x)", "0", "Derivative of zero");
    cannonize.test("derivative(1,x)", "0", "Derivative of one");
    cannonize.test("derivative(5,x)", "0", "Derivative of constant");
    cannonize.test("derivative(213123,t)", "0", "Derivative of constant");
    cannonize.test("derivative(pi,x)", "0", "Derivative of constant symbol");

    // Variables
    cannonize.test("derivative(x,x)", "1", "Derivative of variable");
    cannonize.test("derivative(y,x)", "derivative(y,x)", "Derivative of independent variable");
    cannonize.test("derivative(x,y)", "derivative(x,y)", "Derivative with respect to another variable");
    cannonize.test("derivative(x,x)", "1", "Matching differentiation variable");

    // Basic powers
    cannonize.test("derivative(x^2,x)", "2x", "Power rule");
    cannonize.test("derivative(x^3,x)", "3x^2", "Cubic power rule");
    cannonize.test("derivative(x^4,x)", "4x^3", "Fourth power rule");
    cannonize.test("derivative(x^10,x)", "10x^9", "Higher power rule");
    cannonize.test("derivative(x^-1,x)", "-1/x^2", "Negative power rule");
    cannonize.test("derivative(x^-2,x)", "-2/x^3", "Negative exponent rule");

    // Coefficients
    cannonize.test("derivative(2x,x)", "2", "Coefficient differentiation");
    cannonize.test("derivative(5x,x)", "5", "Scalar multiplication rule");
    cannonize.test("derivative(3x^2,x)", "6x", "Coefficient power rule");
    cannonize.test("derivative(7x^3,x)", "21x^2", "Higher coefficient power rule");
    cannonize.test("derivative(-2x^2,x)", "-4x", "Negative coefficient differentiation");

    // Addition
    cannonize.test("derivative(x+y,x)", "1+derivative(y,x)", "Sum rule");
    cannonize.test("derivative(x^2+y^2,x)", "2x+2y*derivative(y,x)", "Sum of powers");
    cannonize.test("derivative(x^2+3x+7,x)", "2x+3", "Polynomial differentiation");
    cannonize.test("derivative(x^4+3x^2+7,x)", "4x^3+6x", "Polynomial sum differentiation");
    cannonize.test("derivative(5x+2y+3z,x)", "5+2derivative(y,x)+3derivative(z,x)", "N-ary sum differentiation");

    // Subtraction
    cannonize.test("derivative(x-y,x)", "1-derivative(y,x)", "Difference rule");
    cannonize.test("derivative(x^2-y^2,x)", "2x-2y*derivative(y,x)", "Difference of powers");
    cannonize.test("derivative(5x-3,x)", "5", "Constant subtraction");
    cannonize.test("derivative(x^3-2x^2+x,x)", "3x^2-4x+1", "Polynomial difference differentiation");

    // Negation
    cannonize.test("derivative(-x,x)", "-1", "Negation differentiation");
    cannonize.test("derivative(-x^2,x)", "-2x", "Negative power differentiation");
    cannonize.test("derivative(-(x+y),x)", "-1-derivative(y,x)", "Negated sum differentiation");
    cannonize.test("derivative(-5x^3,x)", "-15x^2", "Negative coefficient power rule");

    // Basic product rule
    cannonize.test("derivative(x*y,x)", "x*derivative(y,x)+y", "Product rule");
    cannonize.test("derivative(x*y,z)", "x*derivative(y,z)+y*derivative(x,z)", "Implicit product rule");
    cannonize.test("derivative(x*x,x)", "2x", "Self product rule");
    cannonize.test("derivative(x*x^2,x)", "3x^2", "Product of powers");

    // Constant multiplication
    cannonize.test("derivative(2*x,x)", "2", "Constant product rule");
    cannonize.test("derivative(5*x^2,x)", "10x", "Constant coefficient product rule");
    cannonize.test("derivative(3*x*y,x)", "3x*derivative(y,x)+3y", "Coefficient product rule");

    // Multiple factors
    cannonize.test("derivative(x*y*z,x)", "x*y*derivative(z,x)+x*z*derivative(y,x)+y*z", "Three factor product rule");
    cannonize.test("derivative(x*y*z,t)", "x*y*derivative(z,t)+x*z*derivative(y,t)+y*z*derivative(x,t)", "Three variable implicit product rule");

    // Product of expressions
    cannonize.test("derivative((x+1)*(x+2),x)", "2x+3", "Product rule with binomials");
    cannonize.test("derivative(x*(x^2+1),x)", "3x^2+1", "Product rule with polynomial");
    cannonize.test("derivative((x^2+1)*(x^2-1),x)", "4x^3", "Product rule with two polynomials");

    // Basic quotient rule
    cannonize.test("derivative(x/y,x)", "(y-x*derivative(y,x))/y^2", "Quotient rule");
    cannonize.test("derivative(x/y,z)", "(y*derivative(x,z)-x*derivative(y,z))/y^2", "Implicit quotient rule");

    // Constant denominators
    cannonize.test("derivative(x/2,x)", "1/2", "Constant denominator");
    cannonize.test("derivative(x^2/2,x)", "x", "Polynomial divided by constant");
    cannonize.test("derivative(5x/3,x)", "5/3", "Coefficient divided by constant");

    // Reciprocal differentiation
    cannonize.test("derivative(1/x,x)", "-1/x^2", "Reciprocal rule");
    cannonize.test("derivative(1/x^2,x)", "-2/x^3", "Reciprocal power rule");
    cannonize.test("derivative(1/(x+1),x)", "-1/(x+1)^2", "Reciprocal of sum");
    cannonize.test("derivative(1/(x^2+1),x)", "-2x/(x^2+1)^2", "Reciprocal of polynomial");

    // Nested quotients
    cannonize.test("derivative(x/(x+1),x)", "(x+1)^-1 - x*(x+1)^-2", "Quotient derivative");
    cannonize.test("derivative((x+1)/(x-1),x)", "(x-1)^-1 - (x+1)*(x-1)^-2", "Quotient of linear polynomials");

    // Basic power rule
    cannonize.test("derivative(x^2,x)", "2x", "Power rule");
    cannonize.test("derivative(x^3,x)", "3x^2", "Cubic power rule");
    cannonize.test("derivative(x^5,x)", "5x^4", "Higher power rule");
    cannonize.test("derivative(x^0,x)", "0", "Zero exponent differentiation");
    cannonize.test("derivative(x^1,x)", "1", "First exponent differentiation");

    // Negative and fractional exponents
    cannonize.test("derivative(x^-1,x)", "-1/x^2", "Negative exponent differentiation");
    cannonize.test("derivative(x^-3,x)", "-3/x^4", "Negative cubic exponent differentiation");
    cannonize.test("derivative(x^(1/2),x)", "1/(2*sqrt(x))", "Fractional exponent differentiation");
    cannonize.test("derivative(x^(1/3),x)", "1/3*x^(-2/3)", "Fractional exponent differentiation");

    // Coefficients
    cannonize.test("derivative(2x^3,x)", "6x^2", "Coefficient power differentiation");
    cannonize.test("derivative(5x^5,x)", "25x^4", "Higher coefficient power differentiation");

    // Variable exponent
    cannonize.test("derivative(2^x,x)", "2^x*ln(2)", "Constant base variable exponent");
    cannonize.test("derivative(x^x,x)", "x^x*(ln(x)+1)", "Variable base and exponent");
    cannonize.test("derivative(x^y,x)", "y*x^(y-1)+x^y*ln(x)*derivative(y,x)", "Variable base constant exponent implicit differentiation");

    // General power rule
    cannonize.test("derivative(x^y,z)", "y*x^(y-1)*derivative(x,z)+x^y*ln(x)*derivative(y,z)", "General power rule");
    cannonize.test("derivative(x^x,x)", "x*x^(x-1)+x^x*ln(x)", "General power rule expansion");

    // Natural logarithm
    cannonize.test("derivative(ln(x),x)", "1/x", "Natural logarithm derivative");
    cannonize.test("derivative(ln(x^2),x)", "2/x", "Natural logarithm of power");
    cannonize.test("derivative(ln(5x),x)", "1/x", "Natural logarithm of coefficient product");
    cannonize.test("derivative(ln(x+1),x)", "1/(x+1)", "Natural logarithm chain rule");
    cannonize.test("derivative(ln(x^2+1),x)", "2x/(x^2+1)", "Natural logarithm of polynomial");

    // Arbitrary logarithms
    cannonize.test("derivative(log(x,2),x)", "1/(x*ln(2))", "Logarithm derivative");
    cannonize.test("derivative(log(x,10),x)", "1/(x*ln(10))", "Common logarithm derivative");
    cannonize.test("derivative(log(x,a),x)", "(a*ln(a)-x*ln(x)*derivative(a,x))/(a*x*(ln(a))^2)", "Symbolic base logarithm derivative using implicit differentiation and produce rule");
    cannonize.test("p_derivative(log(x,a),x)", "1/x(ln(a))", "Symbolic base logarithm partial derivative (treat a as a constant) producing the textbook derivative");

    // Logarithm with variable argument
    cannonize.test("derivative(log(x^2,2),x)", "2/(x*ln(2))", "Logarithm of power differentiation");
    cannonize.test("derivative(log(x+1,2),x)", "1/(x+1)*1/ln(2)", "Logarithm chain rule");

    cannonize.test("derivative(sqrt(x),x)", "1/(2*sqrt(x))", "Square root derivative");
    cannonize.test("derivative(sqrt(x^2),x)", "x/sqrt(x^2)", "Square root chain rule");
    cannonize.test("derivative(sqrt(x^3),x)", "3x^2/(2*sqrt(x^3))", "Square root of power");
    cannonize.test("derivative(sqrt(x+1),x)", "1/(2*sqrt(x+1))", "Square root of sum");
    cannonize.test("derivative(sqrt(2x),x)", "1/sqrt(2x)", "Square root coefficient chain rule");
    cannonize.test("derivative(sqrt(x^2+1),x)", "x/sqrt(x^2+1)", "Square root of polynomial");
    cannonize.test("derivative(sqrt(x^4+1),x)", "2x^3/sqrt(x^4+1)", "Higher degree square root");

    // Sine
    cannonize.test("derivative(sin(x),x)", "cos(x)", "Sine derivative");
    cannonize.test("derivative(sin(2x),x)", "2cos(2x)", "Sine chain rule");
    cannonize.test("derivative(sin(x^2),x)", "2x*cos(x^2)", "Sine of power");
    cannonize.test("derivative(sin(x^3),x)", "3x^2*cos(x^3)", "Sine of cubic");
    cannonize.test("derivative(sin(x+1),x)", "cos(x+1)", "Sine of sum");
    cannonize.test("derivative(sin(-x),x)", "-cos(x)", "Sine negative argument differentiation");

    // Cosine
    cannonize.test("derivative(cos(x),x)", "-sin(x)", "Cosine derivative");
    cannonize.test("derivative(cos(2x),x)", "-2sin(2x)", "Cosine chain rule");
    cannonize.test("derivative(cos(x^2),x)", "-2x*sin(x^2)", "Cosine of power");
    cannonize.test("derivative(cos(x^3),x)", "-3x^2*sin(x^3)", "Cosine of cubic");
    cannonize.test("derivative(cos(x+1),x)", "-sin(x+1)", "Cosine of sum");
    cannonize.test("derivative(cos(-x),x)", "-sin(x)", "Cosine negative argument differentiation");

    // Nested sine and cosine
    cannonize.test("derivative(sin(cos(x)),x)", "-sin(x)*cos(cos(x))", "Nested sine and cosine");
    cannonize.test("derivative(cos(sin(x)),x)", "-cos(x)*sin(sin(x))", "Nested cosine and sine");
    cannonize.test("derivative(sin(sin(x)),x)", "cos(x)*cos(sin(x))", "Nested sine");
    cannonize.test("derivative(cos(cos(x)),x)", "sin(x)*sin(cos(x))", "Nested cosine");

    // Polynomial inside trigonometric functions
    cannonize.test("derivative(sin(x^2),x)", "2x*cos(x^2)", "Polynomial sine chain rule");
    cannonize.test("derivative(cos(x^2),x)", "-2x*sin(x^2)", "Polynomial cosine chain rule");
    cannonize.test("derivative(sin(x^3+2x),x)", "(3x^2+2)*cos(x^3+2x)", "Complex sine chain rule");
    cannonize.test("derivative(cos(x^3+2x),x)", "-(3x^2+2)*sin(x^3+2x)", "Complex cosine chain rule");

    // Multiple nested operations
    cannonize.test("derivative(sin(cos(x^2)),x)", "-2x*sin(x^2)*cos(cos(x^2))", "Three-level chain rule");
    cannonize.test("derivative(cos(sin(x^2)),x)", "-2x*cos(x^2)*sin(sin(x^2))", "Three-level chain rule");
    cannonize.test("derivative(sin(cos(sin(x))),x)", "-cos(x)*cos(cos(sin(x)))*sin(sin(x))", "Deeply nested chain rule");

    // Logarithms and powers
    cannonize.test("derivative(ln(x^2+1),x)", "2x/(x^2+1)", "Logarithm chain rule");
    cannonize.test("derivative(sin(ln(x)),x)", "cos(ln(x))/x", "Logarithm inside sine");
    cannonize.test("derivative(cos(ln(x)),x)", "-sin(ln(x))/x", "Logarithm inside cosine");
    cannonize.test("derivative(ln(sin(x)),x)", "cos(x)/sin(x)", "Sine inside logarithm");

    // Second derivatives
    cannonize.test("derivative(derivative(x^2,x),x)", "2", "Second derivative of quadratic");
    cannonize.test("derivative(derivative(x^3,x),x)", "6x", "Second derivative of cubic");
    cannonize.test("derivative(derivative(x^4,x),x)", "12x^2", "Second derivative of quartic");
    cannonize.test("derivative(derivative(sin(x),x),x)", "-sin(x)", "Second derivative of sine");
    cannonize.test("derivative(derivative(cos(x),x),x)", "-cos(x)", "Second derivative of cosine");

    // Third derivatives
    cannonize.test("derivative(derivative(derivative(x^3,x),x),x)", "6", "Third derivative of cubic");
    cannonize.test("derivative(derivative(derivative(x^4,x),x),x)", "24x", "Third derivative of quartic");
    cannonize.test("derivative(derivative(derivative(sin(x),x),x),x)", "-cos(x)", "Third derivative of sine");

    // Higher order zero
    cannonize.test("derivative(derivative(5,x),x)", "0", "Second derivative of constant");
    cannonize.test("derivative(derivative(x,x),x)", "0", "Second derivative of linear variable");


//---- Cross operator interactions

    // Addition + multiplication
    cannonize.test("(x+1)*(x+2)+x", "x^2+4x+2", "Polynomial expansion and addition");
    cannonize.test("2*(x+1)+3*(x+2)", "5x+8", "Multiple scalar distributions");
    cannonize.test("(x+y)*(x+y)", "x^2+2x*y+y^2", "Repeated binomial expansion");

    // Multiplication + division
    cannonize.test("(2x*3y)/(6x)", "y", "Coefficient and factor cancellation");
    cannonize.test("(x^2*y^3)/(x*y)", "x*y^2", "Multiple exponent cancellation");
    cannonize.test("(2x^3)/(4x)", "x^2/2", "Coefficient and degree division");

    // Negation + exponentiation
    cannonize.test("(-x)^2", "x^2", "Even power of negative expression");
    cannonize.test("(-x)^3", "-x^3", "Odd power of negative expression");
    cannonize.test("(-2x)^2", "4x^2", "Negative coefficient squared");
    cannonize.test("(-2x)^3", "-8x^3", "Negative coefficient cubed");

    // Exponentiation + logarithms
    cannonize.test("log(x^2,2)", "2*log(x,2)", "Power and logarithm interaction");
    cannonize.test("2^log(x,2)", "x", "Exponent and logarithm cancellation");
    cannonize.test("(x+1)^log(3,x+1)", "3", "Nested power and logarithm cancellation");

    // Trigonometry + algebra
    cannonize.test("sin(-x)+cos(-x)", "-sin(x)+cos(x)", "Trigonometric parity and addition");
    cannonize.test("2sin(-x)+3cos(-x)", "-2sin(x)+3cos(x)", "Trigonometric parity with coefficients");
    cannonize.test("sin(x)*cos(x)+sin(x)*cos(x)", "2sin(x)cos(x)", "Trigonometric like term collection");

    // Derivatives + expansion
    cannonize.test("derivative((x+1)^2,x)", "2x+2", "Derivative and binomial expansion");
    cannonize.test("derivative((x+1)^3,x)", "3x^2+6x+3", "Derivative and cubic expansion");
    cannonize.test("derivative((x+1)*(x+2),x)", "2x+3", "Derivative and polynomial multiplication");
    cannonize.test("derivative(2*(x^2+3x+1),x)", "4x+6", "Derivative and scalar distribution");
    cannonize.test("derivative(sin(x^2+1),x)", "2x*cos(x^2+1)", "Derivative and nested addition");
    cannonize.test("derivative((x^2+1)^2,x)", "4x*(x^2+1)", "Derivative and general chain rule");

    // Derivative + division
    cannonize.test("derivative((x^2+1)/x,x)", "1-1/x^2", "Derivative and quotient simplification");

    // Derivative + logarithms
    cannonize.test("derivative(ln(x^2),x)", "2/x", "Derivative and logarithm simplification");
    cannonize.test("derivative(ln(x^2+1),x)", "2x/(x^2+1)", "Derivative and polynomial logarithm");

    // Derivative + trigonometry
    cannonize.test("derivative(sin(2x+1),x)", "2cos(2x+1)", "Derivative and linear chain rule");
    cannonize.test("derivative(cos(3x^2),x)", "-6x*sin(3x^2)", "Derivative and nonlinear chain rule");
    cannonize.test("derivative(sin(x)*cos(x),x)", "cos(x)^2-sin(x)^2", "Derivative of trigonometric product");

// legacy tests
    // these are some test cases that I used to check the correctness of the cannonizer during development
    cannonize.test("(x^2 - x^2) + 3x^2(x^0 + 4) - 15x^2", "0", "Legacy test case 1");
    cannonize.test("1 / 2x / 3x^2 / (1 / 4x)","2/(3x^2)","Legacy test case 2");
    cannonize.test("(2x^2)^3^2 - 512x^18","0","Legacy test case 3");
    cannonize.test("sin(x) / cos(x) -x ^ 0 * sin(x) / cos(x)","0","Legacy test case 4");
    cannonize.test("x - -2x^2 - (3x^2 - -x)","-x^2","Legacy test case 5");

// extra
    cannonize.test("x+(x+(x+(x+(x+(x+(x+(x+(x+(x+(x+(x+(x+(x+(x+(x+(x+x))))))))))))))))", "18x", "Deeply nested right-associative flattening stress test");
    cannonize.test("-(-(-(-(-(-(-(-(-(-(-(-(-(-(x))))))))))))))", "x", "Extreme deep unary negation traversal");
    cannonize.test("(-1)^(2/6)", "(-1)^(1/3)", "Rational exponent reduction with negative base boundary");
    cannonize.test("derivative((x / y) / (y / x), x)", "2x*y^-2 + -2x^2*y^-3*derivative(y,x)", "Cyclic rational expansion termination test");

    report<<"\n";
    cannonize.printAnalytics();
    report<<std::endl;

    return cannonize;
}

static CanonizeTest<AST::NodeKind::Bool> testBoolCannonizer(AST::NodeContext& context,std::ostream& report)
{
    CanonizeTest<AST::NodeKind::Bool> cannonize(context,true);
    // cannonize.hideDescriptions();
    cannonize.showDescriptions(); // uncomment to enable descriptions


    // Basic identities

    cannonize.test("not F", "T", "Not's Definition");
    cannonize.test("not(F)", "T", "Not's Definition");
    cannonize.test("not T", "F", "Not's Definition");

    cannonize.test("T and T", "T", "And Definition");
    cannonize.test("T and T and T and T and T", "T", "And Definition");
    cannonize.test("F and T", "F", "And Definition");
    cannonize.test("T and F", "F", "And Definition");
    cannonize.test("F and T and T and T and T", "F", "And Definition");
    cannonize.test("p and F", "F", "And Definition");
    cannonize.test("p and T", "p", "Redundant information");

    cannonize.test("T or T", "T", "Or Definition");
    cannonize.test("T or F", "T", "Or Definition");
    cannonize.test("T or F or F or T or F", "T", "Or Definition");
    cannonize.test("T or F or F or F or F", "T", "Or Definition");
    cannonize.test("F or (F or (F or F)) or F", "F", "Or Definition");
    cannonize.test("(F or F or F) or F or F", "F", "Or Definition");
    cannonize.test("p or T", "T", "Or Definition");
    cannonize.test("p or F", "p", "Redundant information");

    cannonize.test("T and not F", "T", "Tautology");
    cannonize.test("not(T and F)", "T", "Tautology");
    cannonize.test("not(p and F)", "T", "Tautology");

    cannonize.test("not(T or F)", "F", "Contradiction");

    cannonize.test("not(p or q)", "not p and not q", "De Morgan's laws");
    cannonize.test("not(p and q)", "not p or not q", "De Morgan's laws");

    cannonize.test("p and not p", "F", "Contradiction");
    cannonize.test("p and q and s and (y and not p and (z and p))", "F", "Contradiction");

    cannonize.test("p or not p", "T", "Tautology");
    cannonize.test("p or p", "p", "redundant");
    cannonize.test("p or p or p or p or p", "p", "redundant");
    cannonize.test("p and p", "p", "redundant");
    cannonize.test("p and p and p and p and p", "p", "redundant");

    cannonize.test("x or (x and y)", "x", "narrowing condition");
    cannonize.test("(a and not b and d) or (e and d and not b and a)", "a and not b and d", "narrowing condition");


    cannonize.test("(((a and not b) or (not a and b)) and (c or not c) and (d or (d and e))) or (not (a or b) and (not c or (c and d)) and (e or not d) and (c or d)) or ((a and b and c) or (a and b and not c and d) or (a and b and not c and not d)) or ((c and not d and e) and not (c and not d and e))",
         "(a and b) or (a and d) or (b and d) or (d and e)", "DNF stress test");

               // Double & Deep Negations (De Morgan nesting)
    cannonize.test("not(not p)", "p", "Double negation");
    cannonize.test("not(not(not p))", "not p", "Triple negation");
    cannonize.test("not(not(p and not q))", "p and not q", "Nested negation with literal");
    cannonize.test("not(not(p or q) or not(p or not q))", "p", "Deep De Morgan collapse");
    cannonize.test("not(not(a and (b or not c)) or (not a and b and c))", "(a and b) or (a and not c)", "Mixed De Morgan and absorption");

    // Complementary Absorption (p or (not p and q) <=> p or q, and dual)
    cannonize.test("p or (not p and q)", "p or q", "Complementary absorption");
    cannonize.test("not p or (p and q)", "not p or q", "Negated complementary absorption");
    cannonize.test("p and (not p or q)", "p and q", "Dual complementary absorption");
    cannonize.test("not p and (p or q)", "not p and q", "Negated dual complementary absorption");

    // Adjacency & Consensus Theorem
    cannonize.test("(a or b) and (a or not b)", "a", "CNF adjacency");
    cannonize.test("(a and b) or (a and not b)", "a", "DNF adjacency");
    cannonize.test("(a and b) or (not a and c) or (b and c)", "(a and b) or (not a and c) or (b and c)", "Blake canonical form (all prime implicants)");
    cannonize.test("(a or b) and (not a or c) and (b or c)", "(a and c) or (not a and b) or (b and c)", "Dual consensus to Blake canonical form");
    cannonize.test("not((p and q) or (not p and r) or (q and r))", "(p and not q) or (not p and not r) or (not q and not r)", "Negated consensus to Blake canonical form");

    // Desugared XOR & Parity Chains (without xor keyword)
    cannonize.test("((a and not b) or (not a and b)) and ((a and not b) or (not a and b))", "(a and not b) or (not a and b)", "XOR idempotence");
    cannonize.test("((p and q) or (not p and not q)) and ((p and not q) or (not p and q))", "F", "XNOR and XOR contradiction");
    cannonize.test("((p and q) or (not p and not q)) or ((p and not q) or (not p and q))", "T", "XNOR or XOR tautology");
    cannonize.test("(((a and not b) or (not a and b)) and not c) or (not((a and not b) or (not a and b)) and c)",
         "(a and not b and not c) or (not a and b and not c) or (a and b and c) or (not a and not b and c)", "3-variable desugared XOR parity");
    cannonize.test("((a and not b) or (not a and b)) and ((b and not c) or (not b and c)) and ((a and not c) or (not a and c))",
         "F", "Cyclic XOR contradiction (pigeonhole)");

    // Symmetry, Majority & Cyclic Implications
    cannonize.test("(a or b or c) and (a or b or not c) and (a or not b or c) and (a or not b or not c)", "a", "4-clause CNF cube collapse");
    cannonize.test("(a and b) or (a and c) or (b and c) or (a and not b and not c) or (not a and b and not c) or (not a and not b and c)",
         "a or b or c", "Majority plus one-hot minterms");
    cannonize.test("((a or not b) and (b or not c) and (c or not a))",
         "(a and b and c) or (not a and not b and not c)", "Cyclic implication equivalence");

    // Multi-Variable Stress Tests
    cannonize.test("not((a or b) and (not a or c)) or ((b and c) or (not b and not c))",
         "(a and b) or (a and not c) or (not a and not b) or (not a and c) or (b and c) or (not b and not c)", "6-prime-implicant Blake canonical mix");
    cannonize.test("(((p and q) or (not p and r)) and (not q or s)) or (not(p or r) and (q or s)) or (p and not q and not s)",
         "(not p and s) or (q and s) or (p and not q and not s) or (not p and q and not r) or (not p and not q and r) or (not q and r and not s)", "4-variable Blake canonical stress test");


    report<<"\n";
    cannonize.printAnalytics();
    report<<std::endl;

    return cannonize;
}

static InverseTest testInverses(const AST::NodeContext& context,std::ostream& report)
{
    InverseTest inverses(context);

    // inverses.hideDescriptions();
    inverses.showDescriptions(); // uncomment to enable descriptions

    inverses.test("x^2 + x^3", "-x^2 - x^3", "Inverse with respect to addition of expression");
    inverses.test("5*x*y", "1/5 * 1/x * 1/y", "Inverse with respect to multiplication of expression");
    inverses.test("x^2 + x^3", "-x^2 - x^3", "Inverse with respect to addition of expression");
    inverses.test("x^2 - x^3", "-x^2 + x^3", "Inverse with respect to subtraction of expression");
    inverses.test("3*x^2 + 2*x + 5", "-3*x^2 - 2*x - 5", "Inverse with respect to addition of multi-term polynomial");
    inverses.test("sin(x) + cos(y)", "-sin(x) - cos(y)", "Inverse with respect to addition of transcendental terms");
    inverses.test("x / y", "y / x", "Inverse with respect to division");
    inverses.test("-4 * z", "-1/4 * 1/z", "Inverse with respect to multiplication with negative coefficient");
    inverses.test("a / b / c", "b * c / a", "Inverse with respect to chained division");
    inverses.test("(x + 2) * (y - 3)", "1/(x + 2) * 1/(y - 3)", "Inverse with respect to multiplication of grouped terms");
    inverses.test("(x + y) / (z + 1)", "(z + 1) / (x + y)", "Inverse of grouped rational expression");
    inverses.test("3 * (x^2 + x)", "1/3 * 1/(x^2 + x)", "Inverse of constant multiplied by polynomial group");
    inverses.test("(x + 1)^2 * y", "(x + 1)^-2 * 1/y", "Inverse of multiplication involving power groups");
    inverses.test("(a * b) + (c * d)", "-(a * b) - (c * d)", "Inverse of addition of products");
    inverses.test("(-2 * x * y) + z", "(2 * x * y) - z", "Inverse of addition with a negative product term");
    inverses.test("(a / b) - (c / d)", "-(a / b) + (c / d)", "Inverse of subtraction of fractions");
    inverses.test("ln(x) + exp(y)", "-ln(x) - exp(y)", "Inverse of addition with functional children");
    inverses.test("(a / b) - (c / d)", "-(a / b) + (c / d)", "Inverse of subtraction of fractional terms");
    inverses.test("(-5 * a * b) + (c * d)", "(5 * a * b) - (c * d)", "Inverse of addition with a negative leading term");
    inverses.test("(x + y) / (z + 1)", "(z + 1) / (x + y)", "Inverse of division with grouped polynomial terms");
    inverses.test("3 * (x^2 + x)", "1/3 * 1/(x^2 + x)", "Inverse of multiplication with an internal addition cluster");
    inverses.test("(x + 1)^2 * y", "(x + 1)^-2 * 1/y", "Inverse of multiplication with an exponential group child");
    inverses.test("x ^ y", "NULL", "Exponentiation lacks a two-sided identity element");
    inverses.test("x ^ (i / 2)", "NULL", "Complex fractional power safely rejects inversion");

    report<<"\n";
    inverses.printAnalytics();
    report<<std::endl;

    return inverses;
}

static FactorizerTest testFactorizer(AST::NodeContext& context,std::ostream& report)
{
    FactorizerTest factorizer(context);

    // inverses.hideDescriptions();
    factorizer.showDescriptions(); // uncomment to enable descriptions


    factorizer.test("x y + x z", "x(y+z)", "basic variable extraction from two terms");
    factorizer.test("a b c - a b d", "a b (c - d)", "variable extraction leaving a difference");
    factorizer.test("x^2 + x", "x*(x + 1)", "extracting a variable from an implicit power of 1");
    factorizer.test("y^5 - y^3", "y^3*(y-1)*(y+1)", "extracting a lower explicit power leaving a polynomial");

    factorizer.test("6x + 9y", "3(2x + 3y)", "integer coefficient extraction");
    factorizer.test("4x y - 2x", "2x(2y - 1)", "variable and integer coefficient extraction");
    factorizer.test("(1/2)x + (1/4)y", "(1/4)(2x+y)", "Rational fraction extraction clearing internal denominators");
    factorizer.test("(3/2)x^2 + 6x", "(3/2)x(x + 4)", "Mixed rational coefficient and variable power extraction");

    factorizer.test("(x + 1)^2 * y + (x + 1)^3 * z", "(x + 1)^2 * (z(x+1)+y)", "Factoring out a composite base in nonstandard order");
    factorizer.test("(a + b) * x + (a + b) * y", "(a + b) * (x + y)", "leaving monomials");
    factorizer.test("(x^2 + 1)^3 - (x^2 + 1)^2", "x^2*(x^2+1)^2", "Composite base extraction leaving an unsimplified internal constant difference");

    factorizer.test("x^(n + 1) + x^n", "x^n * (x + 1)", "Symbolic exponent extraction using linear delta subtraction");
    factorizer.test("y^(2 * n + 5) - y^(2 * n - 3)", "(y-1)*(y+1)*(y^2+1)*(y^4+1)*y^(2n-3)", "Symbolic linear offset extraction opening root discovery");
    factorizer.test("x^a * y + x^a * z", "x^a * (y + z)", "Factoring out a purely symbolic power term");

    factorizer.test("x^3 * y^3 + x^2 * y^4 + x^5 * y^2", "x^2 * y^2 * (x * y + y^2 + x^3)", "Three-term sequential variable extraction");
    factorizer.test("12 * x^2 * y^2 + 18 * x * z + 6", "6 * (2 * x^2 * y^2 + 3 * x * z + 1)", "Complete variable evacuation leading to a trailing constant of 1");
    factorizer.test("(4/3) * x^n * (y + 1)^2 + (8/9) * x^(n + 2) * (y + 1)", "(4/9) * x^n * (y + 1) * (3(y+1)+ 2 * x^2)", "Extreme structural integration of fractions, symbolic exponents, and composite bases");

    factorizer.test("x + y + z", "1 * (x + y + z)", "Completely coprime addition expression leaves everything inside");
    factorizer.test("x^a + x^b", "1 * (x^a + x^b)", "Unresolvable symbolic exponent difference falls back to a GCD of 1");
    factorizer.test("x^x * y + x^y * z", "1 * (x^x * y + x^y * z)", "Boundary check for mismatched x^x and x^y bases preventing extraction");
    
    factorizer.test("x^(n + 3) * y^(m + 1) + x^(n + 1) * y^(m + 2)", "x^(n + 1) * y^(m + 1) * (x^2 + y)", "Basic multi-variable symbolic exponent tracking");
    factorizer.test("a^(3 * n - 1) * b^(2 * m + 4) - a^(3 * n - 5) * b^(2 * m - 1)", "(b^5 * a^4 + -1) * a^(3 * n - 5) * b^(2 * m - 1)", "Intersecting positive and negative symbolic loops");
    factorizer.test("a^(2x) - a^x", "a^x(a^x-1)", "Factor out exponent multiple");

    factorizer.test("(1/3) * x^2 + (1/6) * x + (5/12)", "(1/12) * (4 * x^2 + 2 * x + 5)", "Three-term rational fraction extraction");
    factorizer.test("(5/2) * x^n - (15/4) * x^(n + 1)", "(5/4) * (-3 * x + 2) * x^n", "Mixed rational coefficient and symbolic power extraction");

    factorizer.test("(x + y)^5 + (x + y)^4", "(x + y + 1) * (x + y)^4", "Naked composite base extraction leaving trailing constants");
    factorizer.test("(x + 1)^2 * y + (x - 1)^3 * z", "y * (x + 1)^2 + z * (x - 1)^3", "Mismatched composite bases testing coprime limits");
    factorizer.test("(x^2 + 2 * x + 1)^3 * y - (x^2 + 2 * x + 1)^2 * z", "(x+1)^4*(y*(x+1)^2-z)", "Multi-nested composite block extraction");

    factorizer.test("a * b * c * d + a * b * c + a * b + a", "a *(b*(c*(d+1)+1)+1)", "Four-term sequential variable evacuation");
    factorizer.test("x^3 * y^2 * z + x^2 * y^3 * z^2 + x^4 * y * z^3", "x^2 * y * z * (x * y + y^2 * z + x^2 * z^2)", "Interleaved variables forcing extensive sorting");
    factorizer.test("(2/3) * x^n * (a + b)^3 + (4/9) * x^(n + 1) * (a + b)^2", "(2/9)(b+a)^2*(3(b+a)+2x)*x^n", "Fractional multi-factoring");

    factorizer.test("-3x - 6y", "3(-x -2y)", "Sign factorization, always pick absolute value");
    factorizer.test("x^a * y^b + x^(a + 2) * y^(b - 1)", "(y + x^2) * x^a * y^(b - 1)", "Purely symbolic variable-based powers without coefficients");

    factorizer.test("(x^2)^n + (x^2)^(n + 1)", "(x^2 + 1) * (x^2)^n", "Base matching where base itself is a power");
    factorizer.test("(6/5) * a^n * b^m * (x + 1)^2 + (9/10) * a^(n + 1) * b^(m - 1) * (x + 1)", "(3/10)(x+1)*(4b*(x+1)+3a)*a^n*b^(m-1)", "structural breakdown");
    factorizer.test("x^(2 * n + 1) * y^(3 * m) + x^(2 * n - 1) * y^(3 * m + 2)", "x^(2 * n - 1) * y^(3 * m) * (x^2 + y^2)", "Simultaneous double variable offset crossover extraction");
    factorizer.test("(3/5) * x^3 + (6/25) * x^2 + (9/10) * x", "(3/50)x * (10 * x^2 + 4 * x + 15)", "Three term fractional extraction with large coprimality scaling");
    factorizer.test("(x^2 + y^2)^4 + (x^2 + y^2)^3 * z", "(x^2 + y^2 + z) * (x^2 + y^2)^3", "Composite quadratic base extraction leaving a trailing variable sum");
    factorizer.test("(a + b + c)^3 * x + (a + b + c)^2 * y + (a + b + c) * z", "((x*(a+b+c)+y)*(a+b+c)+z)*(a+b+c)", "Multi term cascading evaluation of deeply nested multi node bases");
    factorizer.test("x^5 * y^4 * z^3 + x^4 * y^5 * z^2 + x^3 * y^6 * z^4", "x^3 * y^4 * z^2 * (x^2 * z + x * y + y^2 * z^2)", "Three term wide variable power scanning and intersection");
    factorizer.test("(3/4) * x^n * (a - b)^2 - (9/16) * x^(n + 1) * (a - b)", "(3/16)(-b+a)*(4(-b+a)-3x)*x^n", "Complete structural unification challenge with distributed negative components");
    factorizer.test("-5 * x - 10 * y - 15 * z", "5 * (-3 * z + -2 * y + -1 * x)", "Three term negative integer complete sign matching enforcement");
    factorizer.test("x^a * y^b * z^c + x^(a + 1) * y^(b + 1) * z^(c + 1)", "(x * y * z + 1) * x^a * y^b * z^c", "Three variable purely symbolic exponent offset extraction");
    factorizer.test("(x^3)^n + (x^3)^(n + 2)", "(x^6 + 1) * (x^3)^n", "Nested base evaluation where inner token is a cubic power");
    factorizer.test("(10/3) * a^n * b^m * (x + 2)^3 - (5/6) * a^(n + 2) * b^(m - 1) * (x + 2)^2", "(5/6)(x+2)^2*(4b*(x+2)-a^2)*a^n*b^(m-1)", "Complete stress limits integration spanning every architectural capability");
    factorizer.test("a^(n + 2) * b^n - a^n * b^(n + 2)", "(a+b)*(a-b)*a^n*b^n", "Symmetric variable exponent difference leaving a difference of squares");
    factorizer.test("(3/5) * x^3 + (6/25) * x^2 + (9/10) * x", "(3/50)x*(10x^2+4x+15)", "Three term fractional extraction with large coprimality scaling");
    factorizer.test("(x + 2)^2 * y^2 - (x + 2)^2 * z^2", "(x+2)^2*(z+y)*(y-z)", "Complete composite evacuation leading to an internal difference of squares");
    factorizer.test("a * b * c * d * e + a * b * c * d + a * b * c + a * b + a", "a*(b*(c*(d(e+1)+1)+1)+1)", "Five term deep sequential variable extraction");
    factorizer.test("x^5 * y^4 * z^3 + x^4 * y^5 * z^2 + x^3 * y^6 * z^4", "x^3 * y^4 * z^2 * (x^2 * z + x * y + y^2 * z^2)", "Three term wide variable power scanning and intersection");
    factorizer.test("-5 * x - 10 * y - 15 * z", "5 * (-3 * z + -2 * y + -1 * x)", "Three term negative integer complete sign matching enforcement");
    factorizer.test("x^a * y^b * z^c + x^(a + 1) * y^(b + 1) * z^(c + 1)", "(x * y * z + 1) * x^a * y^b * z^c", "Three variable purely symbolic exponent offset extraction");
    factorizer.test("(x^3)^n + (x^3)^(n + 2)", "(x^6 + 1) * (x^3)^n", "Nested base evaluation where inner token is a cubic power");

    factorizer.test("x^2+2x+1", "(x+1)^2", "Repeated quadratic");
    factorizer.test("x^2+2x-3","(x+3)(x-1)","Quadratic formula");
    factorizer.test("5x^2+10x-15","5(x+3)(x-1)","Quadratic formula");
    factorizer.test("15x^2+19x+6","(3x+2)*(5x+3)","Quadratic formula");
    factorizer.test("a^2-b^2","(a+b)(a-b)","Difference of squares");
    factorizer.test("a^2 +2*a*b+b^2","(a+b)^2","Square of sum");
    factorizer.test("a^2 -2*a*b+b^2","(a-b)^2","Square of difference");
    factorizer.test("a^2*x^2+b^2+2a*b*x","(a*x+b)^2","Square of binomial with x");
    factorizer.test("a^5*x^5+b^5+5b*a^4*x^4+5a*x*b^4+10b^2*a^3*x^3+10a^2*x^2*b^3", "(a*x+b)^5", "general linear factor raised to the 5");
    factorizer.test("c^3*a^5*x^8+5b*c^3*a^4*x^7+3d*c^2*a^5*x^7+15b*d*c^2*a^4*x^6+10b^2*a^3*c^3*x^6+3c*d^2*a^5*x^6+30d*b^2*c^2*a^3*x^5+15b*c*d^2*a^4*x^5+10a^2*b^3*c^3*x^5+d^3*a^5*x^5+3d*c^2*x^2*b^5+3c*x*d^2*b^5+c^3*x^3*b^5+d^3*b^5+30d*a^2*c^2*b^3*x^4+30c*b^2*d^2*a^3*x^4+5b*d^3*a^4*x^4+5a*c^3*b^4*x^4+15a*d*c^2*x^3*b^4+15a*c*d^2*x^2*b^4+5a*x*d^3*b^4+30c*a^2*d^2*b^3*x^3+10b^2*a^3*d^3*x^3+10a^2*x^2*b^3*d^3",
         "(a*x+b)^5*(c*x+d)^3", "general linear factor raised to the 5 with another general factor raised to the 3");

    factorizer.test("9x^2-24x+16", "(3x-4)^2", "double factoring");
    factorizer.test("x^5-8x^4+24x^3-34x^2+23x-6", "(x-1)^3*(x-2)*(x-3)", "repeated linear plus quadratic remainder");
    factorizer.test("x^4+2x^2*y+y^2", "(x^2+y)^2", "lower-degree base selection");

    factorizer.test("x^3+3x^2+2x+6", "(x+3)(x^2+2)", "factor by grouping");
    factorizer.test("12x^3+2x^2-30x-5", "(6x+1)(2x^2-5)", "factor by grouping");

    factorizer.test("a^n*x^2-4a^n+b^m*x^2-4b^m", "(a^n+b^m)*(x-2)*(x+2)", "Symbolic GCD plus quadratic formula hand-off");

    context.factoringSettings.complex = false;
    context.factoringSettings.selective = false;


    factorizer.test("x^2 - 2", "(x-2^(1/2))*(x+2^(1/2))", "Simple irrational difference of squares");
    factorizer.test("x^2 + 4*x + 1", "(x+2-3^(1/2))*(x+2+3^(1/2))", "Monic quadratic with shifted irrational roots");
    factorizer.test("2*x^2 + 6*x + 1", "(1/2)*(2*x+3-7^(1/2))*(2*x+3+7^(1/2))", "Non-monic quadratic with irrational roots");
    factorizer.test("(5/6)*x^2 + (5/3)*x - (5/12)", "(5/24)*(2*x+2-6^(1/2))*(2*x+2+6^(1/2))", "Rational prefactor clearing before radical quadratic split");
    factorizer.test("(3/5)*x^(n + 2) + (6/5)*x^(n + 1) - (3/10)*x^n", "(3/20)*x^n*(2*x+2-6^(1/2))*(2*x+2+6^(1/2))", "Symbolic exponent shift + fractional clearing + radical roots");
    factorizer.test("x^4+1","x^4+1","irreducable over R");
    factorizer.test("x^3-2","x^3-2","irreducable reducable over R");

    factorizer.test("x^2 - y", "(x-y^(1/2))*(x+y^(1/2))", "Symbolic radical difference of squares");
    factorizer.test("a*x^2 - b", "(sqrt(a)*x-sqrt(b))*(sqrt(a)*x+sqrt(b))", "Non-monic symbolic radical split");
    factorizer.test("x^2 + 2*a*x + a^2 - b", "(x+a-b^(1/2))*(x+a+b^(1/2))", "Shifted symbolic radical quadratic");

    factorizer.test("x^4 - 4*x^2 + 4", "(x-2^(1/2))^2*(x+2^(1/2))^2", "repeated irreducible quadratic over Q split over R");
    factorizer.test("(x^2 + 2*x - 1)^2 * (x^2 - 5)", "(x+1-2^(1/2))^2*(x+1+2^(1/2))^2*(x-5^(1/2))*(x+5^(1/2))", "mixed powers of irrational quadratics");

    factorizer.test("x^2 + 4*x + 13", "x^2+4*x+13", "Irreducible over R stays unfactored when complex = false");
    factorizer.test("(x^2 + 1)^2 * (x^2 - 2)", "(x^2+1)^2*(x-2^(1/2))*(x+2^(1/2))", "extracts complex quadratic power while splitting real quadratic");
    factorizer.test("x^6+3x^4+3x^2+1","(x^2+1)^3","Degree substitution but not complex, so disallows quadratic formula ");
    factorizer.test("x^20+10x^18+45x^16+120x^14+210x^12+252x^10+210x^8+120x^6+45x^4+10x^2+1","(x^2+1)^10","Higher degree substitution but not complex, so disallows quadratic formula ");
    factorizer.test(
        "5184z*x^2*derivative(z,x)+4320x*y*z*derivative(z,x)+3888x*z^2*derivative(z,x)+2592x*z*derivative(z,x)+2592x^2*derivative(z,x)+2160y*x^2*derivative(z,x)+2160x*y*derivative(z,x)+1728x^3*derivative(z,x)+1620y*z^2*derivative(z,x)+1080y*z*derivative(z,x)+900z*y^2*derivative(z,x)+900x*y^2*derivative(z,x)+864z^3*derivative(z,x)+648z^2*derivative(z,x)+450y^2*derivative(z,x)+125y^3*derivative(z,x)+2160z*x^2*derivative(y,x)+2160x*z^2*derivative(y,x)+2160x*z*derivative(y,x)+2160x^2*derivative(y,x)+1800x*y*z*derivative(y,x)+1800x*y*derivative(y,x)+900y*z^2*derivative(y,x)+900y*z*derivative(y,x)+540z^3*derivative(y,x)+540z^2*derivative(y,x)+375z*y^2*derivative(y,x)+375y^2*derivative(y,x)+1296z^3+5184x*z^2+2160y*z^2+1296z^2+900z*y^2+900y^2+5184z*x^2+5184x^2+5184x*z+4320x*y*z+2160y*z+4320x*y",
        "(3(z+1)*(5derivative(y,x)+12)+(12x+5y+24z+18)*derivative(z,x))*(12x+5y+6z)^2",
        "implicit differentiation factoring from expanded");
    
    context.factoringSettings.complex = true;
    context.factoringSettings.selective = false;

    // complex conjugates
    factorizer.test("x^2 + 9", "(x-3*i)*(x+3*i)", "Pure imaginary conjugate roots");
    factorizer.test("4*x^2 + 25", "(2*x-5*i)*(2*x+5*i)", "Non-monic pure imaginary conjugate roots");
    factorizer.test("x^2 + 2*x + 5", "(x+1-2*i)*(x+1+2*i)", "Shifted Gaussian integer complex roots");
    factorizer.test("x^2 - 4*x + 7", "(x-2-3^(1/2)*i)*(x-2+3^(1/2)*i)", "Complex roots with irrational imaginary part");
    factorizer.test("(2/3)*x^2 + (4/3)*x + (10/3)", "(2/3)*(x+1-2*i)*(x+1+2*i)", "Fractional prefactor evacuation with complex roots");
    factorizer.test("9*x^2 + 6*x + 5", "(3*x+1-2*i)*(3*x+1+2*i)", "Non-monic perfect-square imaginary discriminant");

    // more complex complex :)
    factorizer.test("x^4 + 2*x^2 + 1", "(x-i)^2*(x+i)^2", "repeated complex quadratic split into conjugate powers");
    factorizer.test("x^4 + 8*x^2 + 16", "(x-2*i)^2*(x+2*i)^2", "repeated x^2 + 4 split over C");
    factorizer.test("(x^2 + 2*x + 2)^3 * (x^2 - 4*x + 13)", "(x+1-i)^3*(x+1+i)^3*(x-2-3*i)*(x-2+3*i)", "mixed multiplicities of complex quadratics");
    factorizer.test("x^6 - 2*x^4 - 7*x^2 - 4", "(x-i)^2*(x+i)^2*(x-2)*(x+2)", "complex quadratic power + real rational quadratic");
    factorizer.test("(3/4)*x^(n + 2) + (3/4)*x^n", "(3/4)*x^n*(x-i)*(x+i)", "Symbolic exponent extraction + complex conjugate split");
    factorizer.test("x^6+3x^4+3x^2+1","(x-i)^3*(x+i)^3","Degree substitution but complex allows quadratic formula this time");
    factorizer.test("x^20+10x^18+45x^16+120x^14+210x^12+252x^10+210x^8+120x^6+45x^4+10x^2+1","(x+i)^10*(x-i)^10","Higher degree substitution but complex allows quadratic formula this time ");


    report<<"\n";
    factorizer.printAnalytics();
    report<<std::endl;

    return factorizer;
}

void runFullSuite()
{
    AST::NodeFactory factory(2*1024 * 1024); // suite wide NodeFactory
    
    for(int i=0;i<1;i++)
    {

    AST::NodeContext context
    {
        factory
    };

    std::cout << i << std::endl;
    std::cout << sizeof(AST::InfInt) << '\n';
    std::cout << sizeof(AST::InfRational) << '\n';

    

    std::stringstream mainReport;
    Test::setOStream(mainReport);

    mainReport << "AUTOMATIC TESTING SUITE " << std::endl;

    CanonizeTest<AST::NodeKind::Number> canonizer = testNumberCannonizer(context,mainReport);
    CanonizeTest<AST::NodeKind::Bool> canonizerBool = testBoolCannonizer(context,mainReport);

    InverseTest inverser = testInverses(context,mainReport);
    FactorizerTest factorizer = testFactorizer(context,mainReport);
    std::stringstream metricsReport;
    Test::setOStream(metricsReport);

    metricsReport << "\n-----------Final results:-----------\n" << std::endl;
    canonizer.printAnalytics();
    metricsReport << "\n------------------------------------\n" << std::endl;
    canonizerBool.printAnalytics();
    metricsReport << "\n------------------------------------\n" << std::endl;
    inverser.printAnalytics();
    metricsReport << "\n------------------------------------\n" << std::endl;
    factorizer.printAnalytics();
    metricsReport << "\n------------------------------------\n" << std::endl;
    metricsReport << "Suite-wide NodeFactory Stats: ";
    factory.formatStats(metricsReport);
    metricsReport << std::endl;
    metricsReport << "Thank you for testing the program!" << std::endl; // :)

    const auto now = std::chrono::system_clock::now();
    const std::time_t time = std::chrono::system_clock::to_time_t(now);

    std::filesystem::path root = PROJECT_ROOT;
    std::filesystem::path logsFolder = root / "logs";

    std::stringstream timestamp;
    timestamp << std::put_time(std::localtime(&time), "%Y-%m-%d_%H-%M-%S");
    // std::cout << timestamp.rdbuf() << "\n" <<mainReport.rdbuf() << metricsReport.rdbuf() << std::endl;
    
    if(!AST::Config::LOG_TESTS)
        continue;

    std::filesystem::path nowLogFolder = logsFolder / timestamp.str();

    std::filesystem::create_directories(nowLogFolder); // create it

    if (!std::filesystem::is_directory(nowLogFolder))
        throw std::runtime_error("Failed to create log directory");
    
    std::ofstream logFile(nowLogFolder / ("AST_TESTING_LOGS.txt"));
    std::ofstream statsFile(nowLogFolder / ("AST_TESTING_STATS.txt"));

    

    

        
    if (!logFile || !statsFile)
        throw std::runtime_error("Failed to create test reports");
    logFile << timestamp.str() << std::endl << mainReport.str() << std::endl;
    statsFile << timestamp.str() << std::endl << metricsReport.str() << std::endl;
    }
}

int main() 
{
    runFullSuite();

    // AST::NodeFactory dummyFactory;
    // AST::NodeContext dummyCtx{dummyFactory};
    // testBoolCannonizer(dummyCtx,std::cout);
    return 0;
}


