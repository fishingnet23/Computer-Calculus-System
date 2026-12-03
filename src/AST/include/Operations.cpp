#include "Operations.hpp"

#include "../Operators/Core/Add.hpp"
#include "../Operators/Core/Multiply.hpp"
#include "../Operators/Core/Exponentiate.hpp"
#include "../Operators/Core/Logarithm.hpp"

#include "../Operators/Trigonometry/Sin.hpp"
#include "../Operators/Trigonometry/Cos.hpp"

#include "../Operators/SyntaxFluff/ImplicitMul.hpp"
#include "../Operators/SyntaxFluff/Divide.hpp"
#include "../Operators/SyntaxFluff/Negate.hpp"
#include "../Operators/SyntaxFluff/Subtract.hpp"
#include "../Operators/SyntaxFluff/NaturalLog.hpp"
#include "../Operators/SyntaxFluff/exp.hpp"
#include "../Operators/SyntaxFluff/SquareRoot.hpp"
#include "../Operators/SyntaxFluff/Root.hpp"

#include "../Operators/General/Max.hpp"
#include "../Operators/General/Min.hpp"

#include "../Operators/Calculus/Derivative.hpp"

namespace AST
{
    void OpRegistry::initialize() {
        static bool initialized = false;
        if (initialized) return; // Prevent double-execution
        initialized = true;

        auto& ops = getMutableMap();
        ops.emplace("+", std::make_unique<Add>());
        ops.emplace("*", std::make_unique<Multiply>());
        ops.emplace("^", std::make_unique<Exponentiate>());
        ops.emplace("log", std::make_unique<Logarithm>());
        ops.emplace("sin", std::make_unique<Sin>());
        ops.emplace("cos", std::make_unique<Cos>());
        ops.emplace("max", std::make_unique<Max>());
        ops.emplace("min", std::make_unique<Min>());
        ops.emplace("derivative", std::make_unique<Derivative>());
        ops.emplace("p_derivative", std::make_unique<Derivative>(Derivative::DiffMode::PARTIAL));

        auto& fluff = getMutableFluffyMap();
        fluff.emplace("-", std::make_unique<Subtract>());
        fluff.emplace("[implicit*]", std::make_unique<ImplicitMul>());
        fluff.emplace("unary-", std::make_unique<Negate>());
        fluff.emplace("/", std::make_unique<Divide>());
        fluff.emplace("ln", std::make_unique<NaturalLog>());
        fluff.emplace("exp", std::make_unique<Exp>());
        fluff.emplace("sqrt", std::make_unique<SquareRoot>());
        fluff.emplace("root", std::make_unique<Root>());

    }
}

    