#include "Operations.hpp"

namespace AST
{

    void OpRegistry::initialize() {
        static bool initialized = false;
        if (initialized) return; // Prevent double-execution
        initialized = true;

    // numbers
        auto insertOp = [](auto& ops, std::unique_ptr<BaseOpDefinition> rule)
        {
            std::string_view nameView = rule->getName(); 
            ops.emplace(nameView, std::move(rule));
        };

        auto insertFluff = [](auto& fluff, std::unique_ptr<BaseSyntaxFluff> rule)
        {
            std::string_view nameView = rule->getName(); 
            fluff.emplace(nameView, std::move(rule));
        };

        auto& ops = getMutableMap();
        insertOp(ops, std::make_unique<Add>());
        insertOp(ops, std::make_unique<Multiply>());
        insertOp(ops, std::make_unique<Exponentiate>());
        insertOp(ops, std::make_unique<Logarithm>());
        insertOp(ops, std::make_unique<Sin>());
        insertOp(ops, std::make_unique<Cos>());
        insertOp(ops, std::make_unique<Max>());
        insertOp(ops, std::make_unique<Min>());
        insertOp(ops, std::make_unique<Derivative>());
        insertOp(ops, std::make_unique<Derivative>(Derivative::DiffMode::PARTIAL));

        auto& fluff = getMutableFluffyMap();

        insertFluff(fluff, std::make_unique<Subtract>());
        insertFluff(fluff, std::make_unique<ImplicitMul>());
        insertFluff(fluff, std::make_unique<Negate>());
        insertFluff(fluff, std::make_unique<Divide>());
        insertFluff(fluff, std::make_unique<NaturalLog>());
        insertFluff(fluff, std::make_unique<Exp>());
        insertFluff(fluff, std::make_unique<SquareRoot>());
        insertFluff(fluff, std::make_unique<Root>());

    // booleans

        insertOp(ops, std::make_unique<Not>());
        insertOp(ops, std::make_unique<Or>());
        insertOp(ops, std::make_unique<And>());

        if(Config::DEBUG_MODE)
        {
            for (const auto& [k, v] : ops) {
                std::cout << "Op key: [" << k << "]\n";
            }
            for (const auto& [k, v] : fluff) {
                std::cout << "Fluff key: [" << k << "]\n";
            }
        }
    }
}

    