#pragma once
#include <unordered_set>
#include <boost/multiprecision/cpp_int.hpp>
#include <boost/multiprecision/cpp_dec_float.hpp>

namespace AST
{
namespace mp = boost::multiprecision;

// eliminated massive expression template bug with auto
// I will never forget that it caused half of all test cases to fail on release mode
using InfInt = mp::number<
    mp::cpp_int_backend<>,
    mp::et_off
>;

using InfRational = mp::number<
    mp::rational_adaptor<mp::cpp_int_backend<>>,
    mp::et_off
>;

constexpr int FLOAT_PRECISION = 256; // not infinite sadly, but massive

using InfFloat = mp::number<mp::cpp_dec_float<FLOAT_PRECISION>,mp::et_off>;

// even more precise to force approximations to be fully accurate to FLOAT_PRECISION
using GuardFloat = mp::number<mp::cpp_dec_float<FLOAT_PRECISION + 20>,mp::et_off>;

class Config
{
public:
    static const bool DEBUG_MODE = false;
    static constexpr int MAX_FIXED_POINT_ITERATIONS = 100;


    // 256 digits of accuracy
    static auto& getConstantMap() {
        static std::unordered_map<std::string,InfFloat> instance = {
            {"pi",InfFloat("3.1415926535897932384626433832795028841971693993751058209749445923078164062862089986280348253421170679821480865132823066470938446095505822317253594081284811174502841027019385211055596446229489549303819644288109756659334461284756482337867831652712019091456486")},
            {"e",  InfFloat("2.7182818284590452353602874713526624977572470936999595749669676277240766303535475945713821785251664274274663919320030599218174135966290435729003342952605956307381323286279434907632338298807531952510190115738341879307021540891499348841675092447614606680822648")},
            {"phi", InfFloat("1.6180339887498948482045868343656381177203091798057628621354486227052604628189024497072072041893911374847540880753868917521266338622235369317931800607667263544333890865959395829056383226613199282902678806752087668925017116962070322210432162695486262963136144")}
        };

        return instance;
    }

    static auto& getDummySymbols()
    {
        static std::unordered_set<std::string> instance = {"i"};
        return instance;
    }

    static bool isConstant(const std::string& str)
    {
        auto it = getConstantMap().find(str);
        return it!=getConstantMap().end();
    }

    struct FactoringSettings
    {
        bool complex = false; // whether or not to allow factorings that expand the field the expression works under (for real numbers, allows complex factoring: x^2+1 -> (x-i)(x+i))
        bool selective = true; // prefer factorings that don't bloat the tree
    };
};

struct LaTeXSettings {
    enum class Delimiter {
        None,       // raw LaTeX
        Dollar,     // $ ... $ or $$ ... $$ (markdown)
        Bracket     // \( ... \) or \[ ... \] (standard LaTeX)
    };

    enum class DisplayMode {
        Inline,
        Block
    };

    enum class MultiplyStyle {
        PreferImplicit,   
        StrictDot,        
    };

    Delimiter delimiter = Delimiter::None;
    DisplayMode mode = DisplayMode::Block;
    MultiplyStyle multiply = MultiplyStyle::PreferImplicit;

    // formatting preferences
    bool preferRootNotation = true;   // x^(1/2) -> \sqrt{x} vs x^{\frac{1}{2}}
    bool fracForDivision = true;        // \frac{a}{b} vs a / b
};

// alias vectors in the program so that the memory management strategy is interchangable
// setup for later (or now if ive already added the change and left this comment)
template <typename T>
using vector = std::vector<T>;
}