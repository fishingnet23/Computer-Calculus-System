#include "Nodes.hpp"
#include "OperatorDefinitions.hpp"
#include "../include/NodeFactory.hpp"
#include "../Parsing/Parser.hpp"
#include "../include/Utilities.hpp"
#include <set>
#include <algorithm>

namespace AST
{

    SymbolPtr SoftCasting::toSymbol(const NodePtr node)
    {
        if (!node) return nullptr;
        const Symbol* rawSymbol = node->asSymbol();
        if (!rawSymbol) return nullptr;
        return std::shared_ptr<const Symbol>(node, rawSymbol);
    }

    NumberPtr SoftCasting::toRawNumber(const NodePtr node)
    {
        if (!node) return nullptr;
        if (node->asSymbol()) return nullptr; // No SymbolicConstant nodes!
        return SoftCasting::toNumber(node);
    }

    NumberPtr SoftCasting::toNumber(const NodePtr node)
    {
        if (!node) return nullptr;
        const NumberNode* rawNumber = node->asNumber();
        if (!rawNumber) return nullptr;
        return std::shared_ptr<const NumberNode>(node, rawNumber);
    }

    RationalPtr SoftCasting::toRational(const NodePtr node)
    {
        if (!node) return nullptr;
        const NumberNode* rawNumber = node->asNumber();
        if (!rawNumber) return nullptr;
        const RationalNode* rational = rawNumber->asRational();
        if (!rational) return nullptr;
        return std::shared_ptr<const RationalNode>(node, rational);
    }

    RationalPtr SoftCasting::toRational(const NumberPtr node)
    {
        if (!node) return nullptr;
        const RationalNode* rational = node->asRational();
        if (!rational) return nullptr;
        return std::shared_ptr<const RationalNode>(node, rational);
    }

    VariablePtr SoftCasting::toVariable(const SymbolPtr node)
    {
        if (!node) return nullptr;
        const VariableNode* var = node->asVariable();
        if (!var) return nullptr;
        return std::shared_ptr<const VariableNode>(node, var);
    }

    VariablePtr SoftCasting::toVariable(const NodePtr node)
    {
        if (!node) return nullptr;
        const Symbol* symbol = node->asSymbol();
        if (!symbol) return nullptr;
        const VariableNode* var = symbol->asVariable();
        if (!var) return nullptr;
        return std::shared_ptr<const VariableNode>(node, var);
    }

    OpPtr SoftCasting::toOperator(const SymbolPtr node)
    {
        if (!node) return nullptr;
        const OperatorNode* op = node->asOperator();
        if (!op) return nullptr;
        return std::shared_ptr<const OperatorNode>(node, op);
    }

    OpPtr SoftCasting::toOperator(const NodePtr node)
    {
        if (!node) return nullptr;
        const Symbol* symbol = node->asSymbol();
        if (!symbol) return nullptr;
        const OperatorNode* op = symbol->asOperator();
        if (!op) return nullptr;
        return std::shared_ptr<const OperatorNode>(node, op);
    }


    Node::ConstPolynomial Node::extractMetadata(NodePtr node)
    {
        auto one = NodeFactory::One();
        if (node->type() != NodeType::Operator)
            return {node, one, one}; // {base, degree, coeff}

        const auto* op = node->asSymbol()->asOperator();

        if (op->getName() == "^")
        {
            if (auto exp = SoftCasting::toRawNumber(op->getArgument(1)))
                return {op->getArgument(0), exp, one};
            return {node, one, one};
        }

        if (op->getName() == "*")
        {
            const auto& args = op->getArguments();
            if (args.empty())
                return {node, one, one};

            // peel off leading numeric coeff
            size_t startIdx = 0;
            NumberPtr coeff = one;
            if (auto num = SoftCasting::toRawNumber(args[0])) {
                coeff = num;
                startIdx = 1;
            }

            // if there was only a number, return it
            if (startIdx >= args.size())
                return {coeff, one, one};

            // if only one symbolic factor remains
            if (args.size() - startIdx == 1) {
                auto meta = extractMetadata(args[startIdx]);
                return {meta.node, meta.degree, coeff};
            }

            // multiple symbolic factors, get the heaviest one that is in the back
            auto tailMeta = extractMetadata(args.back());
            if (tailMeta.node->type() == NodeType::Variable || tailMeta.node->type() == NodeType::Operator) {
                return {tailMeta.node, tailMeta.degree, coeff};
            }

            return {node, one, coeff};
        }

        return {node, one, one};
    }

    int Node::nodeRank(NodePtr node)
    {
        if (node->type() == NodeType::ConcreteScalar)
            return 0;
        else if (node->type() == NodeType::SymbolicConstant || node->type() == NodeType::RawSymbol)
            return 1;
        else if (node->type() == NodeType::Variable)
            return 2;
        else if(node->type() == NodeType::Operator)
            return 3;
        else
            return 9999; //fallback
    }

    static int compareRaw(NodePtr a, NodePtr b, bool reverseAlphabet)
    {
        if (a == b) return 0;

        int rankA = Node::nodeRank(a);
        int rankB = Node::nodeRank(b);
        if (rankA != rankB)
            return rankA - rankB;

        if (a->type() == NodeType::ConcreteScalar)
            return SoftCasting::toNumber(a)->compare(SoftCasting::toNumber(b));

        if (a->type() == NodeType::Variable || a->type() == NodeType::SymbolicConstant)
            return a->asSymbol()->getName().compare(b->asSymbol()->getName()) * (reverseAlphabet? -1:1);

        if (a->type() == NodeType::Operator)
        {
            const auto* opA = a->asSymbol()->asOperator();
            const auto* opB = b->asSymbol()->asOperator();

            int comp = opA->getName().compare(opB->getName()) * (reverseAlphabet? -1:1);
            if (comp != 0) return comp;

            if(opA->getArguments().size() != opB->getArguments().size())
                return opA->getArguments().size() - opB->getArguments().size();

            size_t minSize = opA->getArguments().size();
            for (size_t i = 0; i < minSize; i++)
            {
                comp = Node::compare(opA->getArgument(i), opB->getArgument(i),reverseAlphabet);
                if (comp != 0) return comp;
            }
            return static_cast<int>(opA->getArguments().size()) - static_cast<int>(opB->getArguments().size());
        }
        return 0;
    }

    // returns a negative number if a<b, 0 if a=b, positive if a>b (In the structural sense, not nesecarily numerically)
    int Node::compare(NodePtr a, NodePtr b,bool reverseAlphabet)
    {
        if (a == b) return 0; // don't waste time

        auto polyA = extractMetadata(a);
        auto polyB = extractMetadata(b);

        int rankA = nodeRank(polyA.node);
        int rankB = nodeRank(polyB.node);

        if (rankA != rankB)
            return rankA - rankB;

        if (polyA.node->type() == NodeType::ConcreteScalar)
            return SoftCasting::toNumber(polyA.node)->compare(SoftCasting::toNumber(polyB.node));

        if (polyA.node->type() == NodeType::Variable || polyA.node->type() == NodeType::SymbolicConstant)
        {
            int comp = polyA.degree->compare(polyB.degree);
            if (comp != 0) return comp;

            comp = polyA.node->asSymbol()->getName().compare(polyB.node->asSymbol()->getName()) * (reverseAlphabet? -1:1);
            if (comp != 0) return comp;

            comp = polyA.coeff->compare(polyB.coeff);
            if (comp != 0) return comp;
            // tie breaker total ordering
            return compareRaw(a, b,reverseAlphabet);
        }

        // operator case, fallback to compareRaw
        int comp = compareRaw(polyA.node, polyB.node,reverseAlphabet);
        if (comp != 0) return comp;

        comp = polyA.degree->compare(polyB.degree);
        if (comp != 0) return comp;

        comp = polyA.coeff->compare(polyB.coeff);
        if (comp != 0) return comp;

        return compareRaw(a, b,reverseAlphabet);
    }



    size_t Node::nodeDepth(NodePtr a)
    {
        if (a->type() == NodeType::ConcreteScalar || a->type() == NodeType::SymbolicConstant || a->type() == NodeType::Variable)
            return 1;

        auto op = SoftCasting::toOperator(a);
        if(!op)
            return 1;
        
        size_t depth = 1;

        for(const auto& arg:op->getArguments())
        {
            size_t argDepth = nodeDepth(arg);
            depth = std::max(argDepth,depth);
        }

        return depth + 1;
    }

    bool Node::moreComplexStructure(NodePtr a, NodePtr b)
    {
        if (a == b) return false;
        if (!a) return false;
        if (!b) return true;

        int rankA = Node::nodeRank(a);
        int rankB = Node::nodeRank(b);
        if (rankA != rankB)
            return rankA > rankB;

        auto opA = SoftCasting::toOperator(a);
        auto opB = SoftCasting::toOperator(b);

        if (opA && opB)
        {
            
            static auto isHeavyPower = [](OpPtr op) -> bool {
                if (op->getName() != "^") return false;
                auto expRat = SoftCasting::toRational(op->getArgument(1));
                return !expRat || !expRat->isInteger() || expRat->getNumerator() < 0;
            };
            bool heavyA = isHeavyPower(opA);
            bool heavyB = isHeavyPower(opB);
            if (heavyA != heavyB)
                return heavyA;

            int depthA = nodeDepth(opA);
            int depthB = nodeDepth(opB);
            if (depthA != depthB)
                return depthA > depthB;

            size_t sizeA = opA->getDescendantsAsSet().size();
            size_t sizeB = opB->getDescendantsAsSet().size();
            if (sizeA != sizeB)
                return sizeA > sizeB;

            const auto &argsA = opA->getArguments();
            const auto &argsB = opB->getArguments();
            size_t minArgs = std::min(argsA.size(), argsB.size());
            for (size_t i = 0; i < minArgs; ++i) {
                if (argsA[i] != argsB[i])
                    return moreComplexStructure(argsA[i], argsB[i]);
            }
            if (argsA.size() != argsB.size())
                return argsA.size() > argsB.size();
        }
        return canonicalMore(a,b);
    }


    Environment::Environment(const vector<std::string> &tokens)
    {
        std::map<NodePtr, NodePtr> mapping;

        for (size_t i = 0; i < tokens.size() - 1; i += 2)
        {
            NodePtr lhs = Parser(tokens[i]).buildAST();
            NodePtr rhs = Parser(tokens[i + 1]).buildAST();

            if (!lhs || !lhs->isSubstitutable()) {
                throw std::runtime_error("Invalid assignment target! Left-hand side must be substitutable.");
            }

            auto [iterator, success] = mapping.insert({lhs, rhs});
            if (!success) {
                throw std::runtime_error("Duplicate mapping detected! Target already assigned.");
            }
        }

        if (tokens.size() > 1 && tokens.size() % 2 == 1)
        {
            NodePtr lhs = Parser(tokens[tokens.size() - 1]).buildAST();
            
            if (!lhs || !lhs->isSubstitutable()) {
                throw std::runtime_error("Invalid assignment target! Left-hand side must be substitutable.");
            }

            auto [iterator, success] = mapping.insert({lhs, NodeFactory::makeNumber(0)});
            if (!success) {
                throw std::runtime_error("Duplicate mapping detected! Target already assigned.");
            }
        }

        setMap(mapping);
    }

    Environment::Environment(const std::map<std::string, NodePtr> &genericMapping)
    {
        std::map<NodePtr, NodePtr> mapping;

        for(auto kvp:genericMapping)
        {
            NodePtr parsed = Parser(kvp.first).buildAST();
            mapping[parsed] = kvp.second;
        }
        setMap(mapping);
    }


    Environment::Environment(const std::map<NodePtr, NodePtr> &mapping){setMap(mapping);}

    NodePtr Environment::lookup(const std::string &str) const
    {
        auto node = Parser(str).buildAST();
        return lookup(node);
    }

    void Environment::setMap(const std::map<NodePtr, NodePtr> &inputs) {

        std::map<NodePtr, NodePtr> mapping;
        
        for (const auto& [lhs, rhs] : inputs) {
            if (!lhs || !lhs->isSubstitutable()) {
                throw std::runtime_error("Invalid assignment target! Left-hand side must be substitutable.");
            }

            auto [iterator, success] = mapping.insert({lhs, rhs});
            if (!success) {
                throw std::runtime_error("Duplicate mapping detected! Variable or operator already assigned.");
            }
        }

        std::set<NodePtr> visited;
        std::set<NodePtr> inProgress;

        auto hasInfiniteLoop = [&](auto& self, const NodePtr& currentVar) -> bool {
            if (!currentVar) return false;
            
            if (inProgress.count(currentVar)) return true;
            if (visited.count(currentVar)) return false;

            inProgress.insert(currentVar);

            auto it = mapping.find(currentVar);
            if (it != mapping.end()) {
                const NodePtr& expression = it->second;

                for (const auto& [otherVar, _] : mapping) {
                    // dont check against yourself
                    if (currentVar == otherVar) continue;

                    if (expression && expression->owns(otherVar)) {
                        if (self(self, otherVar)) return true;
                    }
                }
            }

            inProgress.erase(currentVar);
            visited.insert(currentVar);
            return false;
        };

        // check against cycles that can't be resolved in a finite amount of steps
        for (const auto& [var, _] : mapping) {
            if (hasInfiniteLoop(hasInfiniteLoop, var)) {
                throw std::runtime_error("Infinite evaluation loop detected! Do better.");
            }
        }

        this->map = mapping;
    }

    OperatorNode::OperatorNode(const vector<NodePtr> &args, const std::shared_ptr<const OpDefinition> &op) 
        : Symbol(op ? op->getName() : "OP"), op(op),arguments(args){} 
 
 
    NodePtr OperatorNode::remakeWithArgsFromInterval(size_t start, size_t end) const
    {
        vector<NodePtr> args;
        args.reserve(end-start);

        for(size_t i = start;i<end;i++)
            args.push_back(arguments[i]);

        auto res = NodeFactory::makeOperator(name,args);
        return res->getDefinition()->localCollapseStructure(res);
    }

    NodePtr OperatorNode::remakeWithoutArgument(size_t elementIndex) const
    {
        vector<NodePtr> args;
        args.reserve(arguments.size() - 1);

        for(int i=0;i<arguments.size();i++)
        {
            if(i==elementIndex)
                continue;
            args.push_back(arguments[i]);
        }
        auto res = NodeFactory::makeOperator(name,args);
        return res->getDefinition()->localCollapseStructure(res);
    }

    OperatorNode::OperatorNode(const OperatorNode& other) 
        : Symbol(other), op(other.op) ,arguments(other.arguments){}
    
    void OperatorNode::collectDescendants(vector<NodePtr>* out, std::unordered_set<NodePtr>& visited, bool(*predicate)(NodePtr)) const
    {
        for (const auto& arg : arguments)
        {
            if (!visited.insert(arg).second)
                continue; // visited this node

            if (predicate!=nullptr && predicate(arg) && out)
                out->push_back(arg);

            if (auto opArg = SoftCasting::toOperator(arg))
                opArg->collectDescendants(out, visited, predicate);
        }
    }


    vector<NodePtr> OperatorNode::getDescendants(bool(*predicate)(NodePtr)) const
    {
        vector<NodePtr> descendants;
        std::unordered_set<NodePtr> visited;
        
        collectDescendants(&descendants, visited,predicate);
        
        std::sort(descendants.begin(),descendants.end(),canonicalLess);

        return descendants;
    }

    std::unordered_set<NodePtr> OperatorNode::getDescendantsAsSet(bool(*predicate)(NodePtr)) const
    {
        std::unordered_set<NodePtr> visited;
        
        collectDescendants(nullptr, visited,predicate);
        
        if(predicate != nullptr)
        {
           for (auto it = visited.begin(); it != visited.end(); ) {
                if (!predicate(*it)) {
                    it = visited.erase(it); // if it doesn't satisfy the predicate, remove it
                } else {
                    ++it;
                }
            }
        }


        return visited;
    }

    bool OperatorNode::owns(const NodePtr other) const
    {
        if(this == other.get())
            return true;
        for(const auto& arg:arguments)
        {
            if(arg->owns(other))
                return true;
        }
        return false;
    }
    bool OperatorNode::isSubstitutable() const
    {
        return op->hasProperty(OpProperty::FUNCTIONAL_MAPPING);
    }
    // method that applies properties of the operator to streamline its arguments
    // for example, sorts the arguments of commutative operators
    OpPtr OperatorNode::unify(OpPtr opToSimplify)
    {

        if(!opToSimplify)
            return nullptr;

        if (Config::DEBUG_MODE) std::cout << "Pre unification: " << opToSimplify->getPostFix() << std::endl;
        // unify children (during expansion/simplification, they may become disorderly again despite the bottom up approach)

        vector<NodePtr> unifiedArgs;
        unifiedArgs.reserve(opToSimplify->getArguments().size());
        for(auto& arg : opToSimplify->getArguments())
            if(auto innerOp = SoftCasting::toOperator(arg))
                unifiedArgs.push_back(unify(innerOp));
            else
                unifiedArgs.push_back(arg);

        auto unified = NodeFactory::getWithArguments(opToSimplify,unifiedArgs);

        bool associative = opToSimplify->getDefinition()->hasProperty(OpProperty::TRUE_ASSOCIATIVE);
        bool commutative = opToSimplify->getDefinition()->hasProperty(OpProperty::COMMUTATIVE);


        if(associative)
        {
            vector<NodePtr> flattenedArgs = {};
            flattenedArgs.reserve(unifiedArgs.size() * 2);
            for(const auto& arg : unifiedArgs)
            {
                auto op = SoftCasting::toOperator(arg);
                if(op && op->sameOperator(opToSimplify))
                {
                    const OperatorNode* innerOp = arg->asSymbol()->asOperator();
                    for(const auto& innerArg : innerOp->arguments)
                    {
                        flattenedArgs.push_back(innerArg);
                    }
                }
                else
                    flattenedArgs.push_back(arg);
            }
            opToSimplify = NodeFactory::getWithArguments(unified,flattenedArgs);
        }

        if(commutative)
        {
            auto format = opToSimplify->getDefinition()->getSortingFormat();
            vector<NodePtr> sortedArgs = opToSimplify->getArguments(); // non reference
            if(format == SyntaxRule::SortingFormat::ASCEND)
                std::sort(sortedArgs.begin(), sortedArgs.end(), canonicalLess);
            else if(format == SyntaxRule::SortingFormat::LEX_PRESERVING_DESCEND)
                std::sort(sortedArgs.begin(), sortedArgs.end(), canonicalMoreReverseAlphabet);
            else
                std::sort(sortedArgs.begin(), sortedArgs.end(), canonicalMore);
            opToSimplify = NodeFactory::getWithArguments(opToSimplify,sortedArgs);
        }
        if(Config::DEBUG_MODE) std::cout << "Post unification: " << opToSimplify->getPostFix() << std::endl;

        return opToSimplify;
    }

    NodePtr OperatorNode::localSimplify(OpPtr opToSimplify)
    {   
        if(!opToSimplify)
            return nullptr;
        return opToSimplify->getDefinition()->localCollapseStructure(opToSimplify);
    }

    NodePtr OperatorNode::simplify(OpPtr opToSimplify)
    {
        if(!opToSimplify)
            return nullptr;
        if (Config::DEBUG_MODE) std::cout << "Pre simplification: " << opToSimplify->getPostFix() << std::endl;
        opToSimplify = unify(opToSimplify);
        // simplify locally then try recursively
        auto cleaned = localSimplify(opToSimplify);
        opToSimplify = SoftCasting::toOperator(cleaned);
        
        if(!opToSimplify)
            return cleaned;

        vector<NodePtr> simplifiedArgs;
        simplifiedArgs.reserve(opToSimplify->getArguments().size());

        for(auto& arg : opToSimplify->getArguments())
        {
            if(auto innerOperator = SoftCasting::toOperator(arg)) {
                simplifiedArgs.push_back(simplify(innerOperator));
            } else {
                simplifiedArgs.push_back(arg);
            }
        }
        
        opToSimplify = NodeFactory::getWithArguments(opToSimplify,simplifiedArgs);
        opToSimplify = unify(opToSimplify);
    
        // second shallow cleaning, ensures compressions that can only be found after simplifying children are found
        auto postChildClean = opToSimplify->localSimplify(opToSimplify);
        opToSimplify = SoftCasting::toOperator(postChildClean);
        
        if(!opToSimplify)
            return postChildClean;

        auto final = opToSimplify->getDefinition()->simplify(opToSimplify);
        opToSimplify = SoftCasting::toOperator(final);
        if(!opToSimplify)
            return final;
    
        final = localSimplify(unify(opToSimplify)); // final unification

        if (Config::DEBUG_MODE) std::cout << "Post simplification: " << final->getPostFix() << std::endl;
        return final;
    }



    NodePtr OperatorNode::expand(OpPtr opToExpand)
    {
        if(!opToExpand)
            return nullptr;

        if (Config::DEBUG_MODE) std::cout << "Pre expansion: " << opToExpand->getPostFix() << std::endl;
        opToExpand = unify(opToExpand);
        // simplify locally then try recursively
        auto cleaned = localSimplify(opToExpand);
        opToExpand = SoftCasting::toOperator(cleaned);
        
        if(!opToExpand)
            return cleaned;

        vector<NodePtr> simplifiedArgs;
        simplifiedArgs.reserve(opToExpand->getArguments().size());

        for(auto& arg : opToExpand->getArguments())
        {
            if(auto innerOperator = SoftCasting::toOperator(arg)) {
                simplifiedArgs.push_back(expand(innerOperator));
            } else {
                simplifiedArgs.push_back(arg);
            }
        }
        
        opToExpand = NodeFactory::getWithArguments(opToExpand,simplifiedArgs);
        opToExpand = unify(opToExpand);
    
        // second shallow cleaning, ensures compressions that can only be found after expanding children are found
        auto postChildClean = opToExpand->getDefinition()->localCollapseStructure(opToExpand);
        opToExpand = SoftCasting::toOperator(postChildClean);
        
        if(!opToExpand)
            return postChildClean;

        auto final = opToExpand->getDefinition()->expand(opToExpand);
        opToExpand = SoftCasting::toOperator(final);
        if(!opToExpand)
            return final;

        final = localSimplify(unify(opToExpand)); // final unification

        if (Config::DEBUG_MODE) std::cout << "Post expansion: " << final->getPostFix() << std::endl;
        return opToExpand;
    }
    NodePtr OperatorNode::canonicalize(OpPtr opToSimplify)
    {
        NodePtr expanded = expand(opToSimplify); 
        
        opToSimplify = SoftCasting::toOperator(expanded);
        if(!opToSimplify)
            return expanded;
            
        return simplify(opToSimplify); 
    }

    NodePtr OperatorNode::factorize(OpPtr opToFactorize, Config::FactoringSettings settings)
    {
        opToFactorize = unify(opToFactorize);

        vector<NodePtr> factorizedArgs;
        factorizedArgs.reserve(opToFactorize->getArguments().size());

        for(auto& arg : opToFactorize->getArguments())
        {
            if(auto innerOperator = SoftCasting::toOperator(arg)) {
                factorizedArgs.push_back(factorize(innerOperator,settings));
            } else {
                factorizedArgs.push_back(arg);
            }
        }

        opToFactorize = NodeFactory::getWithArguments(opToFactorize,factorizedArgs);
        opToFactorize = unify(opToFactorize);
        auto res = opToFactorize->getDefinition()->factorize(opToFactorize,settings);
        opToFactorize = SoftCasting::toOperator(res);
        if(!opToFactorize)
            return res;
        res = simplify(opToFactorize);
        
        return res;
    }

    InfFloat OperatorNode::approximate(OpPtr opToApproximate)
    {
        vector<InfFloat> approximateArgs; // they will be NumberPtrs
        approximateArgs.reserve(opToApproximate->getArguments().size());
        for(auto& arg : opToApproximate->getArguments())
        {
            if(auto innerOperator = SoftCasting::toOperator(arg)) {
                approximateArgs.push_back(approximate(innerOperator));
            } else if(auto innerNum = SoftCasting::toNumber(arg)){
                approximateArgs.push_back(innerNum->getValue());
            }
            else
                throw std::runtime_error("Cannot approximate: '" + arg->toString() + "' as a floating point number.");
        }

        auto finalApprox = opToApproximate->getDefinition()->approximate(approximateArgs);

        return finalApprox;
    }

    const std::string OperatorNode::toString() const
    {
        return op->toString(arguments);
    }

    const std::string OperatorNode::toLaTeX(const LaTeXSettings &settings) const
    {
        return op->toLaTeX(arguments,settings);
    }

    bool OperatorNode::sameOperator(const NodePtr other) const
    {
        auto sym = SoftCasting::toSymbol(other);
        return sym && getName() == sym->getName();
    }

    const std::string Symbol::toLaTeX(const LaTeXSettings &settings) const
    {
        if (name.size() <= 1)
            return name;

        std::stringstream ss(name);
        std::string token;
        vector<std::string> split;
        while (std::getline(ss, token, '_'))
        {
            if (!token.empty())
                split.push_back(token);
        }

        if (split.empty())
            return "";

        auto formatPart = [](const std::string& part) -> std::string {
            return (part.size() == 1) ? part : "\\textrm{" + part + "}";
        };

        std::string res = formatPart(split[0]);

        for (size_t i = 1; i < split.size(); ++i)
        {
            res += "_{" + formatPart(split[i]);
        }
        res += std::string(split.size() - 1, '}');

        return res;
    }


};