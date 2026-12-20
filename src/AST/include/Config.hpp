#pragma once
#include <vector>
#include <memory_resource>
#include <boost/multiprecision/cpp_int.hpp>
#include <boost/multiprecision/cpp_dec_float.hpp>

namespace AST
{
namespace mp = boost::multiprecision;

// eliminated massive expression template bug with auto
// I will never forget that it caused half of all test cases to fail on release mode
using InfInt = mp::number<
    mp::cpp_int_backend<128,256,mp::signed_magnitude,mp::unchecked>,
    mp::et_off
>;

using InfRational = mp::number<
    mp::rational_adaptor<InfInt::backend_type>,
    mp::et_off
>;

constexpr int FLOAT_PRECISION = 256; // not infinite sadly, but massive

using InfFloat = mp::number<mp::cpp_dec_float<FLOAT_PRECISION>,mp::et_off>;

// even more precise to force approximations to be fully accurate to FLOAT_PRECISION
using GuardFloat = mp::number<mp::cpp_dec_float<FLOAT_PRECISION + 20>,mp::et_off>;

class Config
{
public:
    static constexpr bool DEBUG_MODE = true;
    static constexpr bool LOG_TESTS = true;
    static constexpr int MAX_FIXED_POINT_ITERATIONS = 100;

    struct FactoringSettings
    {
        bool complex = false; // whether or not to allow factorings that expand the field the expression works under (for real numbers, allows complex factoring: x^2+1 -> (x-i)(x+i))
        bool selective = true; // prefer factorings that don't bloat the tree
    };
    struct BasePickingSettings
    {
        bool preferMin = true;
        InfInt preferredMinimumDegree = 1;
        bool preferComplexBases = false;  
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
using vector = std::pmr::vector<T>;
}