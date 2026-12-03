#include "NodeFactory.hpp"
#include "Operations.hpp"
#include <stdexcept>
#include <numeric>
#include <cmath>


namespace AST {



const std::pmr::unordered_map<NodeFactory::RegistryKey<std::string>,std::unique_ptr<NumberNode>,NodeFactory::RegistryHashFunction<std::string>>* NodeFactory::getSymbolicConstants()
{
    static auto map = [] {
        std::pmr::unordered_map<NodeFactory::RegistryKey<std::string>,std::unique_ptr<NumberNode>,NodeFactory::RegistryHashFunction<std::string>> constants;
        constants.emplace(RegistryKey<std::string>(NodeType::SymbolicConstant,"pi"), std::make_unique<SymbolicConstant>("pi", InfFloat("3.1415926535897932384626433832795028841971693993751058209749445923078164062862089986280348253421170679821480865132823066470938446095505822317253594081284811174502841027019385211055596446229489549303819644288109756659334461284756482337867831652712019091456486")));
        constants.emplace(RegistryKey<std::string>(NodeType::SymbolicConstant,"e"), std::make_unique<SymbolicConstant>("e", InfFloat("2.7182818284590452353602874713526624977572470936999595749669676277240766303535475945713821785251664274274663919320030599218174135966290435729003342952605956307381323286279434907632338298807531952510190115738341879307021540891499348841675092447614606680822648")));
        constants.emplace(RegistryKey<std::string>(NodeType::SymbolicConstant,"phi"), std::make_unique<SymbolicConstant>("phi", InfFloat("1.6180339887498948482045868343656381177203091798057628621354486227052604628189024497072072041893911374847540880753868917521266338622235369317931800607667263544333890865959395829056383226613199282902678806752087668925017116962070322210432162695486262963136144")));
        constants.emplace(RegistryKey<std::string>(NodeType::SymbolicConstant,"i"),std::make_unique<SymbolicConstant>("i"));
        return constants;
    }();

    return &map;
}

const std::pmr::unordered_map<NodeFactory::RegistryKey<InfRational>,std::unique_ptr<NumberNode>,NodeFactory::RegistryHashFunction<InfRational>>* NodeFactory::getNumericConstants()
{
    static auto map = [] {
        std::pmr::unordered_map<NodeFactory::RegistryKey<InfRational>,std::unique_ptr<NumberNode>,NodeFactory::RegistryHashFunction<InfRational>> constants;
        constants.emplace(1, std::make_unique<RationalNode>(1));
        constants.emplace(0, std::make_unique<RationalNode>(0));
        constants.emplace(-1, std::make_unique<RationalNode>(-1));
        return constants;
    }();

    return &map;
}

RationalPtr NodeFactory::makeNumber(double val)
{
    return makeNumber(InfRational(val));
}

RationalPtr NodeFactory::makeNumber(const InfFloat &val) {

    if (val == 0.0) {
        return SoftCasting::toRational(NodeFactory::Zero());
    }

    try {
        // InfFloat rounded = round(val);
        // if (abs(val - rounded) < Config::EPSILON) {
        //     return makeNumber(InfRational(rounded.convert_to<InfInt>(), 1));
        // }

        int exp;
        InfFloat mantissa = frexp(val, &exp);

  
        const int precision_bits = FLOAT_PRECISION; 
        InfInt scale_factor = pow(InfInt(10), precision_bits);
        
        InfInt num = (mantissa * InfFloat(scale_factor)).convert_to<InfInt>();
        InfInt den = scale_factor;

        if (exp > 0) {
            num <<= exp;
        } else if (exp < 0) {
            den <<= (-exp);
        }

        InfRational canonicalFraction(num, den); 
        return makeNumber(canonicalFraction);
    }
    catch (...) {
        // Fallback safety barrier for extreme corner cases or numeric overflows
        throw std::runtime_error("Failed to convert InfFloat to exact canonical rational representation.");
    }
}

RationalPtr NodeFactory::makeNumber(const InfRational &fraction)
{
    
    stats.lookups++;
    RegistryKey<InfRational> key(fraction);

    auto constant = getConstant(key);

    if(auto rat = SoftCasting::toRational(constant))
    {
        stats.cacheHits++;
        return rat;
    }
    auto [it, inserted] = numberMap.try_emplace(key);
    
    if (!inserted) {
        if (auto cached = it->second) {
            {
                stats.cacheHits++;
                return cached;
            }
        }
    }

    stats.cacheMisses++;

    auto newNode = createInArena<RationalNode>(fraction);
    it->second = newNode;

    return newNode;
}

RationalPtr NodeFactory::makeNumber(long long num, long long den)
{
    InfRational r(num,den);
    return makeNumber(r);
}

NumberPtr NodeFactory::makeNumberFromLiteral(const std::string &literal)
{
    auto constant = getConstant(literal);
    if(constant)
    {
        return constant;
    }
    try
    {
        auto r = InfRational(literal);
        return makeNumber(r);
    }
    catch(const std::exception& e)
    {
        // now allow an error to propogate up
        auto f = InfFloat(literal);
        return makeNumber(f);
    }
    
}

NodePtr NodeFactory::copyFrom(NodeFactory& other,NodePtr node)
{
    if(!node)
        return nullptr;
    if(other == *this) // do not clone from this factory, that violates everything 
        return node;

    if(auto op = SoftCasting::toOperator(node)) // most common
    {
        bool wasUnified = other.isUnified(op);

        vector<NodePtr> clonedArgs;
        clonedArgs.reserve(op->getArguments().size());
        for(const auto& arg:op->getArguments())
            clonedArgs.push_back(copyFrom(other,arg));
        auto res = getWithArguments(op,clonedArgs);

        if(wasUnified)
            markUnified(res); // trust the other factory :)
        return res;
    }
    else if(auto var = SoftCasting::toVariable(node))
    {
        auto constant = getConstant(var->getName()); // symbolic constants
        if(constant)
            return constant;

        return makeVariable(var->getName());
    }
    else if(auto rat = SoftCasting::toRational(node))
    {
        auto constant = getConstant(rat->getFraction()); // global constants not worth propogating a context for, like -1,0,1
        if(constant)
            return constant;

        return makeNumber(rat->getFraction());
    }

    return nullptr; // unknown object encountered, don't know how to copy it
}

void NodeFactory::markUnified(OpPtr op)
{
    RegistryKey<std::string> key(op->getName(),op->getArguments());

    // check if the op even belongs to this factory
    auto found = opMap.find(key);
    if(found == opMap.end())
    {
        return; // if it doesn't, do nothing
    }

    unifiedOpMap[key] = op; // mark it
    
}

bool NodeFactory::isUnified(OpPtr op)
{
    stats.stateChecks++;

    RegistryKey<std::string> key(op->getName(),op->getArguments());
    auto found = unifiedOpMap.find(key);
    if(found != unifiedOpMap.end())
    {
        stats.stateHits++;
        return true; // trust that if it's in that map, it got there through being unified
    }
    stats.stateMisses++;
    return false; 
}

VariablePtr NodeFactory::makeVariable(const std::string &name)
{
    stats.lookups++;

    RegistryKey key(NodeType::Variable, name);
    auto [it, inserted] = symbolMap.try_emplace(key);
    
    if (!inserted) {
        if (auto cached = it->second) {
            if(auto x = SoftCasting::toVariable(cached))
            {
                stats.cacheHits++;
                return x;
            }
        }
    }

    stats.cacheMisses++;

    VariablePtr newNode = createInArena<VariableNode>(name);
    it->second = newNode;

    return newNode;
}
OpPtr NodeFactory::makeOperator(const std::string &name, const vector<NodePtr> &children)
{

    auto opDef = OpRegistry::getRule(name);
    if (!opDef) {
        throw std::runtime_error("Unknown operator: " + name);
    }

    if (opDef->getRuleType() == "Fluff"){
        return ((const SyntaxFluff*)opDef)->clean(children,*this);
    }
    stats.lookups++;
    RegistryKey<std::string> key{name, children};
    auto [it, inserted] = opMap.try_emplace(key);
    
    if (!inserted) {
        if (auto cached = it->second) {
            stats.cacheHits++;
            return cached;
        }
    }
    stats.cacheMisses++;

    auto newNode = createInArena<OperatorNode>(children,(const OpDefinition*)opDef);
    it->second = newNode;

    return newNode;
}

NodePtr NodeFactory::substitute(NodePtr treeRoot, const NodeContext& templateContext, const Environment& replacementMap)
{
    if (!treeRoot)
        return nullptr;

    // align the lookup key with replacementMap's factory so pointer-keyed Environments always match
    NodePtr lookupKey = (templateContext.nodeFactory != replacementMap.context.nodeFactory)
        ? replacementMap.context.nodeFactory.copyFrom(templateContext.nodeFactory, treeRoot)
        : treeRoot;

    if (auto found = replacementMap[lookupKey])
    {
        // import the replaced value if it didn't come from this
        return (replacementMap.context.nodeFactory != *this)
            ? copyFrom(replacementMap.context.nodeFactory, found)
            : found;
    }

    auto treeToTraverse = SoftCasting::toOperator(treeRoot);
    if (!treeToTraverse)
    {
        return (templateContext.nodeFactory != *this)
            ? copyFrom(templateContext.nodeFactory, treeRoot)
            : treeRoot;
    }

    const auto& args = treeToTraverse->getArguments();
    vector<NodePtr> newArgs;
    newArgs.reserve(args.size());

    for (size_t i = 0; i < args.size(); i++)
    {
        newArgs.push_back(substitute(args[i], templateContext, replacementMap));
    }

    // reconstruct the operator
    return getWithArguments(treeToTraverse, newArgs);
}




OpPtr NodeFactory::getWithArguments(const OpPtr& op, const vector<NodePtr> &children)
{
return makeOperator(op->getName(), children);
}

}
