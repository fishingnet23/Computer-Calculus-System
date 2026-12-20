#include "NodeFactory.hpp"
#include "Operations.hpp"
#include "Utilities.hpp"
#include <stdexcept>
#include <numeric>
#include <cmath>

namespace AST {

const std::pmr::unordered_map<NodeFactory::RegistryKey<std::string_view>, std::unique_ptr<Symbol>, NodeFactory::RegistryHashFunction<std::string_view>>* NodeFactory::getNamedConstants()
{
    static auto map = [] {
        std::pmr::unordered_map<NodeFactory::RegistryKey<std::string_view>, std::unique_ptr<Symbol>, NodeFactory::RegistryHashFunction<std::string_view>> constants;
        auto addSym = [&](std::unique_ptr<Symbol> node) {
            // bind to the permanent reference
            std::string_view permanentName = node->asSymbol()->getName();
            constants.emplace(RegistryKey<std::string_view>(NodeStructuralType::SymbolicConstant, permanentName, node->getKind()), std::move(node));
        };
        addSym(std::make_unique<SymbolicConstant>("pi", InfFloat("3.1415926535897932384626433832795028841971693993751058209749445923078164062862089986280348253421170679821480865132823066470938446095505822317253594081284811174502841027019385211055596446229489549303819644288109756659334461284756482337867831652712019091456486")));
        addSym(std::make_unique<SymbolicConstant>("e", InfFloat("2.7182818284590452353602874713526624977572470936999595749669676277240766303535475945713821785251664274274663919320030599218174135966290435729003342952605956307381323286279434907632338298807531952510190115738341879307021540891499348841675092447614606680822648")));
        addSym(std::make_unique<SymbolicConstant>("phi", InfFloat("1.6180339887498948482045868343656381177203091798057628621354486227052604628189024497072072041893911374847540880753868917521266338622235369317931800607667263544333890865959395829056383226613199282902678806752087668925017116962070322210432162695486262963136144")));
        addSym(std::make_unique<SymbolicConstant>("i"));
        addSym(std::make_unique<BooleanNode>(true));
        addSym(std::make_unique<BooleanNode>(false));

        return constants;
    }();

    return &map;
}

const std::pmr::unordered_map<NodeFactory::NumberKey, std::unique_ptr<NumberNode>, NodeFactory::NumberHash>* NodeFactory::getNumericConstants()
{
    static auto map = [] {
        std::pmr::unordered_map<NodeFactory::NumberKey, std::unique_ptr<NumberNode>, NodeFactory::NumberHash> constants;
        auto addNum = [&](long long val) {
            auto node = std::make_unique<RationalNode>(val);
            // bind to permanent reference
            const InfRational& permanentFrac = node->getFraction();
            constants.emplace(NumberKey(permanentFrac), std::move(node));
        };
        addNum(1);
        addNum(0);
        addNum(-1);
        return constants;
    }();

    return &map;
}

std::stringstream &NodeFactory::formatStats(std::stringstream &in) const
{
    in << "Cache Lookups|Hits|Misses|Hit%: " << stats.lookups << "|" << stats.cacheHits << "|" << stats.cacheMisses << "|" << std::to_string(Utilities::percent(stats.cacheHits,stats.lookups)) << "% | Node allocations: " << stats.nodeAllocations << " | Byte usage and buffer metrics: " << stats.bytesUsed << "/" << stats.bytesInBuffer << " (" << std::to_string(Utilities::percent(stats.bytesUsed,stats.bytesInBuffer)) << std::string("%) | State checks via maps: ") << stats.stateChecks << " | State hits: " << stats.stateHits << " | State misses: " << stats.stateMisses;
    return in;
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
        throw std::runtime_error("Failed to convert InfFloat to exact canonical rational representation.");
    }
}

RationalPtr NodeFactory::makeNumber(const InfRational &fraction)
{
    stats.lookups++;
    NumberKey key(fraction);

    auto constant = getConstant(key);
    if(auto rat = SoftCasting::toRational(constant))
    {
        stats.cacheHits++;
        return rat;
    }
    if (auto it = numberMap.find(key); it != numberMap.end() && it->second && it->second->getKind() == NodeKind::Number)
    {
        stats.cacheHits++;
        return it->second;
    }

    stats.cacheMisses++;
    auto newNode = createInArena<RationalNode>(fraction);
    NumberKey newKey(newNode->getFraction());

    numberMap.emplace(newKey, newNode);

    return newNode;
}

RationalPtr NodeFactory::makeNumber(long long num, long long den)
{
    InfRational r(num, den);
    return makeNumber(r);
}

NumberPtr NodeFactory::makeNumberFromLiteral(std::string_view literal)
{
    auto constant = getConstant(literal, NodeKind::Number);
    if(constant)
    {
        if(auto num = SoftCasting::toNumber(constant))
            return num;
        throw std::domain_error("The constant found was not a number! ");
    }
    try
    {
        auto r = InfRational(literal);
        return makeNumber(r);
    }
    catch(const std::exception& e)
    {
        auto f = InfFloat(literal);
        return makeNumber(f);
    }
}

BoolPtr NodeFactory::makeBoolean(bool val)
{
    if(val)
        return NodeFactory::True();
    return NodeFactory::False();
}

NodePtr NodeFactory::copyFrom(NodeFactory &other, NodePtr node)
{
    if(!node)
        return nullptr;
    if(other == *this)
        return node;

    if(auto op = SoftCasting::toOperator(node))
    {
        bool wasUnified = other.isUnified(op);

        vector<NodePtr> clonedArgs;
        clonedArgs.reserve(op->getArguments().size());
        for(const auto& arg : op->getArguments())
            clonedArgs.push_back(copyFrom(other, arg));
        auto res = makeOperator(op->getName(), ArgRange(clonedArgs), true, op->getKind());

        if(wasUnified)
            markUnified(res);
        return res;
    }
    else if(auto var = SoftCasting::toVariable(node))
    {
        auto constant = getConstant(var->getName(),var->getKind());
        if(constant)
            return constant;

        return makeVariable(var->getName(), var->getKind());
    }
    else if(auto rat = SoftCasting::toRational(node))
    {
        auto constant = getConstant(rat->getFraction());
        if(constant)
            return constant;

        return makeNumber(rat->getFraction());
    }

    return nullptr;
}

void NodeFactory::markUnified(OpPtr op)
{
    const auto& args = op->getArguments();
    RegistryKey<std::string_view> key(op->getName(), args);

    auto found = opMap.find(key);
    if(found == opMap.end())
    {
        return;
    }

    unifiedOpMap.insert(op);
}

bool NodeFactory::isUnified(OpPtr op)
{
    stats.stateChecks++;

    auto found = unifiedOpMap.find(op);
    if(found != unifiedOpMap.end())
    {
        stats.stateHits++;
        return true;
    }
    stats.stateMisses++;
    return false; 
}

VarPtr NodeFactory::_makeVariable(std::string_view name, const NodeKind& k)
{
    stats.lookups++;

    RegistryKey<std::string_view> key(NodeStructuralType::Variable, name,k);

    if (auto it = symbolMap.find(key); it != symbolMap.end() && it->second && it->second->getKind() == k)
    {
        if (auto x = SoftCasting::toVariable(it->second))
        {
            stats.cacheHits++;
            return x;
        }
    }

    stats.cacheMisses++;

    auto newNode = createInArena<VariableNode>(name,k);

    symbolMap.emplace(RegistryKey<std::string_view>(NodeStructuralType::Variable, newNode->getName(),k), newNode);

    return newNode;
}

OpPtr NodeFactory::makeOperator(std::string_view name, const ArgRange<>& children, bool assumeUnified, const NodeKind& K)
{
    auto opDef = OpRegistry::getRule(name);
    if (!opDef) {
        throw std::runtime_error((std::string)"Unknown operator: " + std::string(name));
    }

    if (opDef->getRuleType() == "Fluff") {
        // Fluff definitions are polymorphic across their template specializations.
        // Dispatch through their common erased interface; casting to one concrete
        // SyntaxFluff specialization is invalid for every other specialization.
        const auto* fluff = dynamic_cast<const BaseSyntaxFluff*>(opDef);
        if (!fluff)
            throw std::logic_error("Operator rule is marked as Fluff but is not a BaseSyntaxFluff");
        return fluff->clean(children, *this);
    }

    const auto* definition = dynamic_cast<const BaseOpDefinition*>(opDef);
    if (!definition)
        throw std::logic_error("Operator rule is not a BaseOpDefinition");

    stats.lookups++;
    RegistryKey<std::string_view> key{name, children};

    if (auto it = opMap.find(key); it != opMap.end() && it->second && it->second->getKind() == K) {

        stats.cacheHits++;
        return it->second;
    }
    
    stats.cacheMisses++;

    if (autoUnify && !assumeUnified)
    {
        OperatorNode temp(children, definition);
        temp.setKind(K); // Since templating the principal overload is problematic, and TypedOperatorNode itself introduces no state, manually set the kind
        return OperatorNode::unify({&temp}, {*this});
    }

    auto newNode = createInArena<OperatorNode>(children, definition);
    newNode->setKind(K); // Since templating the principal overload is problematic, and TypedOperatorNode itself introduces no state, manually set the kind
    opMap.emplace(RegistryKey<std::string_view>{newNode->getName(), ArgRange<>(newNode->getArguments())}, newNode);

    if (assumeUnified) {
        unifiedOpMap.insert(newNode);
    }
    return newNode;
}

NodePtr NodeFactory::substitute(NodePtr treeRoot, const NodeContext& templateContext, const BaseEnvironment& replacementMap, const NodeKind& K)
{
    if (!treeRoot)
        return nullptr;

    NodePtr lookupKey = (templateContext.nodeFactory != replacementMap.context.nodeFactory)
        ? replacementMap.context.nodeFactory.copyFrom(templateContext.nodeFactory, treeRoot)
        : treeRoot;

    if (auto found = replacementMap.lookup(lookupKey))
    {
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
        newArgs.push_back(substitute(args[i], templateContext, replacementMap,K));
    }

    auto rng = ArgRange{newArgs};
    return getWithArguments(treeToTraverse, rng, treeToTraverse->getKind());
}

}
