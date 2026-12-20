#pragma once
#include <unordered_map>
#include <string>
#include <memory>
#include "Config.hpp"
#include "../Structure/OperatorDefinitions.hpp"

// numbers
#include "../Operators/Numbers/Core/Add.hpp"
#include "../Operators/Numbers/Core/Multiply.hpp"
#include "../Operators/Numbers/Core/Exponentiate.hpp"
#include "../Operators/Numbers/Core/Logarithm.hpp"

#include "../Operators/Numbers/Trigonometry/Sin.hpp"
#include "../Operators/Numbers/Trigonometry/Cos.hpp"

#include "../Operators/Numbers/SyntaxFluff/ImplicitMul.hpp"
#include "../Operators/Numbers/SyntaxFluff/Divide.hpp"
#include "../Operators/Numbers/SyntaxFluff/Negate.hpp"
#include "../Operators/Numbers/SyntaxFluff/Subtract.hpp"
#include "../Operators/Numbers/SyntaxFluff/NaturalLog.hpp"
#include "../Operators/Numbers/SyntaxFluff/exp.hpp"
#include "../Operators/Numbers/SyntaxFluff/SquareRoot.hpp"
#include "../Operators/Numbers/SyntaxFluff/Root.hpp"

#include "../Operators/Numbers/General/Max.hpp"
#include "../Operators/Numbers/General/Min.hpp"

#include "../Operators/Numbers/Calculus/Derivative.hpp"

// logic (booleans)

#include "../Operators/Logic/Core/Not.hpp"
#include "../Operators/Logic/Core/Or.hpp"
#include "../Operators/Logic/Core/And.hpp"


namespace AST
{
    class OpRegistry
    {

    private:
         static auto& getMutableMap() {
            static std::unordered_map<std::string_view, std::unique_ptr<BaseOpDefinition>> operations;
            return operations;
        }

        static auto& getMutableFluffyMap() {
            static std::unordered_map<std::string_view, std::unique_ptr<BaseSyntaxFluff>> operations;
            return operations;
        }
    
    public:
        static const auto& getMap() { return getMutableMap(); }
        static const auto& getFluffyMap() { return getMutableFluffyMap();}

        static void initialize();

        static const BaseOpDefinition* get(std::string_view name)
        {
            OpRegistry::initialize(); 

            auto& map = getMap();
            auto it = map.find(name);
            if (it != map.end()) {
                return it->second.get();
            }
            return nullptr;
        }

        static const BaseSyntaxFluff* getFluffDefinition(std::string_view name)
        {
            OpRegistry::initialize(); 

            auto& fluffyMap = getFluffyMap();
            auto it = fluffyMap.find(name);
            if (it != fluffyMap.end()) {
                return it->second.get();
            }
            return nullptr;
        }

        static const BaseMappingRule* getRule(std::string_view name)
        {
            OpRegistry::initialize();

            if(auto op = get(name))
                return op;
            else if(auto fluff = getFluffDefinition(name))
                return fluff;
            else
                return nullptr;
        }

        static BaseOpDefinition::Format getOperationFormat(std::string_view name)
        {
            OpRegistry::initialize(); 

            auto op = getRule(name);
            if(!op)
                return BaseOpDefinition::Format::NONE;
            return op->getFormat();
        }
    };
}
