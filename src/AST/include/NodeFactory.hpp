#pragma once
#include "Config.hpp"
#include "../Structure/OperatorDefinitions.hpp" 
#include <variant>
#include <vector>
#include <string>
#include <unordered_map>
#include <functional>
#include <memory_resource>
#include <type_traits>
#include <iostream>
#include <new>

namespace AST
{

class NodeFactory
{
public:

    template <typename T>
    struct RegistryKey
    {
        NodeType type;
        std::size_t cached_hash;
        T value;
        vector<NodePtr> arguments;

        // Operator constructor
        RegistryKey(const std::string& opName, const vector<NodePtr>& arguments) : type(NodeType::Operator), value(opName),arguments(arguments)
        {
            computeHash();
        }

        // Variable constructor
        RegistryKey(NodeType nodeType, const T& val) : type(nodeType), value(val),arguments({})
        {
            computeHash();
        }

        // Unified Scalar constructor
        template <typename U = T,std::enable_if_t<std::is_constructible_v<U, const InfRational&>, int> = 0>
        RegistryKey(const InfRational& scalarVal)
            : type(NodeType::ConcreteScalar), value(scalarVal), arguments({})
        {
            computeHash();
        }
        
        bool operator==(const RegistryKey& other) const {
            return type == other.type
                && value == other.value
                && arguments == other.arguments;
        }
        
    private:
        
        static std::size_t computeHash(const NodeType& type,const T& value,const vector<NodePtr>& arguments) {
            std::size_t h = std::hash<int>{}(static_cast<int>(type));

            h ^= std::hash<T>{}(value) + 0x9e3779b97f4a7c15 + (h << 6) + (h >> 2);

            for (const auto& arg : arguments)
                h ^= std::hash<const void*>{}(arg) + 0x9e3779b97f4a7c15 + (h << 6) + (h >> 2);
            return h;
        }
        void computeHash() {
            cached_hash = computeHash(type,value,arguments);
        }

    };

    template <typename T>
    struct RegistryHashFunction {
        std::size_t operator()(const RegistryKey<T>& key) const
        {
            return key.cached_hash;
        }
    };

    struct Stats
    {
        uint64_t lookups = 0;
        uint64_t cacheHits = 0;
        uint64_t cacheMisses = 0;

        uint64_t nodeAllocations = 0;
        uint64_t bytesUsed = 0;
        uint64_t bytesInBuffer = 0;

        uint64_t stateChecks = 0;
        uint64_t stateHits = 0;
        uint64_t stateMisses = 0;

    };

private:

    Stats stats;

    std::vector<std::byte> buffer;
    std::pmr::monotonic_buffer_resource astArena;

    std::pmr::polymorphic_allocator<std::byte> alloc_{&astArena};

    std::pmr::unordered_map<RegistryKey<std::string>, OpPtr,RegistryHashFunction<std::string>> unifiedOpMap;
    std::pmr::unordered_map<RegistryKey<std::string>, OpPtr,RegistryHashFunction<std::string>> opMap;
    std::pmr::unordered_map<RegistryKey<std::string>, SymbolPtr,RegistryHashFunction<std::string>> symbolMap;
    std::pmr::unordered_map<RegistryKey<InfRational>, RationalPtr,RegistryHashFunction<InfRational>> numberMap; 

    std::vector<std::function<void()>> destructors;
    // helper to manage the monotonic buffer resource
    template <typename T, typename... Args>
    T* createInArena(Args&&... args)
    {
        stats.nodeAllocations++;

        std::pmr::polymorphic_allocator<T> alloc{&astArena};
        T* mem = alloc.allocate(1);
        alloc.construct(mem, std::forward<Args>(args)...);

        destructors.emplace_back([mem]() {
            mem->~T();
        });

        stats.bytesUsed += sizeof(T);
        stats.bytesInBuffer = buffer.capacity();
        return mem;
    }

    void markUnified(OpPtr op);
    
    friend class OperatorNode;
public:
    NodeFactory(const NodeFactory&) = delete;
    ~NodeFactory(){clear();}

    static const std::pmr::unordered_map<RegistryKey<std::string>,std::unique_ptr<NumberNode>,RegistryHashFunction<std::string>>* getSymbolicConstants();
    static const std::pmr::unordered_map<RegistryKey<InfRational>,std::unique_ptr<NumberNode>,RegistryHashFunction<InfRational>>* getNumericConstants();

    explicit NodeFactory(std::size_t bufferSize = 1024 * 1024) // 1 MiB
        : buffer(bufferSize),
          astArena(buffer.data(), buffer.size()),
          alloc_(&astArena),
          unifiedOpMap(&astArena),
          opMap(&astArena),
          symbolMap(&astArena),
          numberMap(&astArena)
    {}

    Stats getStats(){return stats;}

    std::ostringstream& formatStats(std::ostringstream& in) const
    {
        in << "Lookups: " << stats.lookups << " | Cache Hits: " << stats.cacheHits << " | Cache Misses: " << stats.cacheMisses << " | Node allocations: " << stats.nodeAllocations << " | Byte usage and buffer metrics: "<< stats.bytesUsed << "/" << stats.bytesInBuffer << " (" << std::to_string(std::round(100 * stats.bytesUsed/std::max<std::size_t>(stats.bytesInBuffer, 1))) << std::string("%) | State checks via maps: ") << stats.stateChecks << " | State hits: " << stats.stateHits << " | State misses: " << stats.stateMisses;
        return in;
    }

    void clear()
    {
        // destroy containers while their memory resource is still alive
        // decltype inspects the type of the passed in object, the ~ is to call the destructor on that type
        // this is used to call the destructors of the containers manually
        using UnifiedOpMap = decltype(unifiedOpMap);
        using OpMap = decltype(opMap);
        using SymbolMap = decltype(symbolMap);
        using NumberMap = decltype(numberMap);

        unifiedOpMap.~UnifiedOpMap();
        opMap.~OpMap();
        symbolMap.~SymbolMap();
        numberMap.~NumberMap();

        // call all the destructors
        for (auto it = destructors.rbegin(); it != destructors.rend(); ++it)
            (*it)();

        destructors.clear();

        // now it is safe to release the arena
        astArena.release();

        // reconstruct containers using the same resource
        new (&unifiedOpMap) decltype(unifiedOpMap)(&astArena);
        new (&opMap) decltype(opMap)(&astArena);
        new (&symbolMap) decltype(symbolMap)(&astArena);
        new (&numberMap) decltype(numberMap)(&astArena);
    }
    
    // copy a node and its descendants into this factory if it came from another
    // if it belongs to this factory, just do nothing and return the input
    // if it's nullptr, do nothing and return nullptr
    NodePtr copyFrom(NodeFactory& other,NodePtr originalRoot);
    // returns nullptr if the string is not there!
    static NumberPtr getConstant(const std::string& key)
    {
        RegistryKey<std::string> rKey(NodeType::SymbolicConstant,key);
        return getConstant(rKey);
    };

    static NumberPtr getConstant(const InfRational& key)
    {
        RegistryKey<InfRational> rKey(key);
        return getConstant(rKey);
    };


    static NumberPtr getConstant(const RegistryKey<std::string>& key)
    {
        auto constants = getSymbolicConstants();
        auto it = constants->find(key);
        if(it == constants->end())
            return nullptr;
    
        return it->second.get();
    };

    static NumberPtr getConstant(const RegistryKey<InfRational>& key)
    {
        auto constants = getNumericConstants();
        
        auto it = constants->find(key);
        if(it == constants->end())
            return nullptr;
    
        return it->second.get();
    };

    // Unified entry points
    RationalPtr makeNumber(double val);
    RationalPtr makeNumber(const InfFloat& val);
    RationalPtr makeNumber(const InfRational& fraction);
    RationalPtr makeNumber(long long num, long long den);
    NumberPtr makeNumberFromLiteral(const std::string& literal);

    VariablePtr makeVariable(const std::string& name);
    OpPtr makeOperator(const std::string& name, const vector<NodePtr>& children);
    OpPtr getWithArguments(const OpPtr& op, const vector<NodePtr>& children);

    NodePtr substitute(NodePtr treeRoot,const NodeContext& templateContext, const Environment&replacementMap);
    
    
    
    bool isUnified(OpPtr op);

    static NumberPtr One(){return getConstant(InfRational(1));}
    static NumberPtr Zero(){return getConstant(InfRational(0));}
    static NumberPtr NegOne(){return getConstant(InfRational(-1));}

    inline bool operator == (const NodeFactory& other) const noexcept{return this == &other;}
    inline bool operator != (const NodeFactory& other) const noexcept{return this != &other;}
    
};

class NodeContext
{

private:
    //@brief Manages the allocation and deallocation of a scratchResource used by NodeContext
    struct ScratchPaper
    {
    private:
        std::vector<std::byte> buffer = std::vector<std::byte>(64 * 1024);
    public:
        std::pmr::monotonic_buffer_resource resource{
            buffer.data(),
            buffer.size()
        };
    
        
        void clear()
        {
            resource.release();
        }

        ScratchPaper() = default;
        ScratchPaper(const ScratchPaper&) = delete;
        ScratchPaper& operator=(const ScratchPaper&) = delete;
        ScratchPaper(ScratchPaper&&) = delete;
        ScratchPaper& operator=(ScratchPaper&&) = delete;
    };

    ScratchPaper scratchPaper;
public:
    NodeFactory& nodeFactory;

    NodeContext(NodeFactory& factory):nodeFactory(factory){}
    std::pmr::memory_resource* scratch()
    {
        return &scratchPaper.resource;
    }

    void clearScratch()
    {
        scratchPaper.clear();
    }
    
};


}
