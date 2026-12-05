#include "Utilities.hpp"
#include "NodeFactory.hpp"
#include "../src/AST/Parsing/Parser.hpp"
#include <unordered_set>

namespace AST
{

// trial division algorithm
void Utilities::primeFactorize(InfInt n, vector<InfInt>& out) {
    if (n <= 1) return;

    // strip out evens for tiny optimization
    while (n % 2 == 0) {
        out.push_back(2);
        n /= 2;
    }

    // check numbers up to sqrt(n), multiplication is a binary operation, and so for any pair of two factors, at least one is smaller than sqrt(n)
    // this can be trivially proven by contradiction
    for (InfInt i = 3; i * i <= n; i += 2) {
        while (n % i == 0) {
            out.push_back(i);
            n /= i;
        }
    }

    if (n > 1) {
        out.push_back(n);
    }
}

void Utilities::simplifyRoot(unsigned long long rootSize, const InfInt& inRadicand, InfInt &outCoeff, InfInt &outRadicand)
{
    outCoeff = 1;
    outRadicand = 1;

    if (inRadicand == 0) {
        outCoeff = 0;
        outRadicand = 0;
        return;
    }

    vector<InfInt> factors;
    primeFactorize(inRadicand, factors);

    // group identical primes and extract roots
    size_t i = 0;
    while (i < factors.size()) {
        InfInt currentPrime = factors[i];
        unsigned long long count = 0;

        while (i < factors.size() && factors[i] == currentPrime) {
            count++;
            i++;
        }

        unsigned long long pulledOut = count / rootSize;
        unsigned long long leftInside = count % rootSize;

        for (unsigned long long k = 0; k < pulledOut; ++k) {
            outCoeff *= currentPrime;
        }

        for (unsigned long long k = 0; k < leftInside; ++k) {
            outRadicand *= currentPrime;
        }
    }
}

struct FactoredView
{
    NodePtr base;
    NodePtr exponent;
};

FactoredView normalizeFactor(const NodePtr& node) {
    if (auto op = SoftCasting::toOperator(node); op && op->getName() == "^") { 
        return { op->getArgument(0), op->getArgument(1)};
    }
    
    return { node, NodeFactory::One() };
}

std::unordered_map<NodePtr,NodePtr> Utilities::extractFactors(const NodePtr& node,const NodeContext& context)
{
    auto op = SoftCasting::toOperator(node);

    // decompose internal sums by peeling away internal gcd
    if (op && op->getName() == "+" && op->getArguments().size() >= 2)
    {
        vector<NodePtr> innerLeft;
        NodePtr innerGcd = symbolicGcd(op->getArguments(), innerLeft,context);
        if (innerGcd && innerGcd != context.nodeFactory.One() && innerGcd != node)
        {
            NodePtr innerSum = OperatorNode::canonicalize(context.nodeFactory.makeOperator("+", innerLeft),context);

            // normalize sign, if the first term is "negative", negate the whole thing so the shared factor can be "positive"
            if (auto sumOp = SoftCasting::toOperator(innerSum); sumOp && sumOp->getName() == "+" && !sumOp->getArguments().empty())
            {
                const auto &firstTerm = sumOp->getArgument(0);
                bool firstIsNeg = false;

                if (auto r = SoftCasting::toRational(firstTerm); r && r->getFraction() < 0) {
                    firstIsNeg = true;
                } else if (auto mul = SoftCasting::toOperator(firstTerm); mul && mul->getName() == "*") {
                    for (const auto &arg : mul->getArguments()) {
                        if (auto r = SoftCasting::toRational(arg); r && r->getFraction() < 0) {
                            firstIsNeg = true;
                            break;
                        }
                    }
                }

                if (firstIsNeg) {
                    auto negOne = context.nodeFactory.makeNumber(-1);
                    innerGcd = OperatorNode::simplify(context.nodeFactory.makeOperator("*", {negOne, innerGcd}),context);
                    innerSum = OperatorNode::canonicalize(context.nodeFactory.makeOperator("*", {negOne, innerSum}),context);
                }
            }

            auto res = extractFactors(innerGcd,context);
            auto normSum = normalizeFactor(innerSum);
            res[normSum.base] = normSum.exponent;
            return res;
        }
        
    }


    if (!op || op->getName() != "*")
    {
        auto normal = normalizeFactor(node);
        return {{normal.base, normal.exponent}}; 
    }

    auto simplified = OperatorNode::localSimplify(op,context); // forces numeric coeff to be collapsed
    OpPtr normalizedProduct = SoftCasting::toOperator(simplified); 

    if(!normalizedProduct)
    {   
        auto normal = normalizeFactor(simplified);
        return {{normal.base,normal.exponent}};
    }

    std::unordered_map<NodePtr,NodePtr> res;
    
    for(const auto& arg : normalizedProduct->getArguments())
    {
        auto normal = normalizeFactor(arg);
        
        auto existing = res.find(normal.base);
        if (existing != res.end()) {
            OpPtr combinedExp = context.nodeFactory.makeOperator("+", {existing->second, normal.exponent}); 
            res[normal.base] = OperatorNode::simplify(combinedExp,context);
        } else {
            res[normal.base] = normal.exponent;
        }
    }

    return res;
}

// modifies the factors too
InfRational extractCoeff(std::unordered_map<NodePtr,NodePtr>& factors)
{
    // extract baseline rational coeff
    InfRational commonCoeff(1);
    for (auto it = factors.begin(); it != factors.end(); )
    {
        if (auto rational = SoftCasting::toRational(it->first); rational && it->second == NodeFactory::One()) {
            commonCoeff *= rational->getFraction();
            it = factors.erase(it); // remove it from symbolic factors
        } else {
            ++it;
        }
    }

    return commonCoeff;
}

NodePtr Utilities::symbolicGcd(const vector<NodePtr> &arguments, vector<NodePtr> &factorsLeft,const NodeContext& context)
{
    // ensure there is something to factor
    auto one = NodeFactory::One();

    if(arguments.empty())
    {
        factorsLeft.clear();
        return one;
    }
    if(arguments.size() == 1)
    {
        factorsLeft = {one};
        return arguments[0];
    }

    
    // argument -> factor -> highest common degree
    vector<std::unordered_map<NodePtr,NodePtr>> factorsCache(arguments.size());

    factorsCache[0] = {extractFactors(arguments[0],context)};
    // extract the baseline factors from the first argument
    std::unordered_map<NodePtr,NodePtr> factors  = factorsCache[0];

    // extract baseline rational coeff
    InfRational commonCoeff = extractCoeff(factors);

    // determine the gcd, the greatest common divisors

    for(size_t i=1;i<arguments.size();i++)
    {
        // caches factors for all the arguments in order, reused later again
        factorsCache[i] = extractFactors(arguments[i],context);
        std::unordered_map<NodePtr,NodePtr> innerFactors = factorsCache[i];

        InfRational currentCoeff(1);
        for (auto it = innerFactors.begin(); it != innerFactors.end(); )
        {
            if (auto rational = SoftCasting::toRational(it->first); rational && it->second == one) {
                currentCoeff *= rational->getFraction();
                it = innerFactors.erase(it); // remove it from symbolic factors
                continue;
            } 

            // if this factor isn't in the shared factors, insert it with exponent 0 to pretend the other had it raised to 0
            if(factors.find(it->first) == factors.end())
            {
                if(isNegative(it->second))
                {
                    factors[it->first] = NodeFactory::Zero();
                    for(size_t j=0;j<i;j++)
                    {
                        factorsCache[j].emplace(it->first,NodeFactory::Zero()); // cache it in the other entries too, so that it can be safely looked up
                    }
                }
            }
            ++it;
        }

        commonCoeff = InfRational(
            gcd(numerator(commonCoeff), numerator(currentCoeff)), 
            lcm(denominator(commonCoeff), denominator(currentCoeff))
        ); // accumulate into the commonCoeff through the gcd formula for rational numbers

        // now process purely symbolic terms safely
        for (auto it = factors.begin(); it != factors.end(); )
        {
            const NodePtr& base = it->first;
            const NodePtr& currentExp = it->second;

            auto match = innerFactors.find(base);

            if(match == innerFactors.end())
            { 
                if (isNegative(currentExp)) 
                {
                    // the minimum exponent is now 0 since 1 = x^0 instead of the negative
                    factorsCache[i][base] = NodeFactory::Zero();
                    ++it;
                } else {
                    it = factors.erase(it);// this factor is completely missing, it must be deleted from the shared factor map
                }
                continue;
            }

            const NodePtr& matchingExp = match->second;

            if (currentExp == matchingExp) {
                ++it; // Identical AST nodes (diff is 0), keep currentExp
                continue;
            }

            NodePtr delta = nullptr;
            auto currRat = SoftCasting::toRational(currentExp);
            auto matchRat = SoftCasting::toRational(matchingExp);

            if (currRat && matchRat) {
                // skip the recursion
                delta = context.nodeFactory.makeNumber(currRat->getFraction() - matchRat->getFraction());
            } else {
                // factor out to inspect the remainder
                vector<NodePtr> deltaRemainder;
                symbolicGcd({currentExp, matchingExp}, deltaRemainder,context);
                delta = OperatorNode::canonicalize(context.nodeFactory.makeOperator("-", deltaRemainder),context);
            }

            
            if(RationalPtr deltaNumber = SoftCasting::toRational(delta))
            {
                if(deltaNumber->getFraction() > 0) // the exponent present in the factor map is too large
                    it->second = matchingExp;
                // in other cases, the currentExp remains since it is smaller or equal
                ++it; // next factor
            }
            else
                it = factors.erase(it); // if the difference can't be ordered, just don't try to claim that factor, pop it out

        }
        if(factors.empty() && commonCoeff == 1) { // nothing left to compare, there are no common factors
            factorsLeft = arguments;
            return one;
        }
    }


    
    // rebuild factors left after dividing the gcd out
    factorsLeft.clear();
    factorsLeft.reserve(arguments.size());

    for (size_t i=0; i<arguments.size();i++)
    {
        std::unordered_map<NodePtr, NodePtr>& argFactors = factorsCache[i]; // reuse cache
        

        InfRational myCoeff(1);
        for (auto it = argFactors.begin(); it != argFactors.end(); )
        {
            if (auto rational = SoftCasting::toRational(it->first); rational && it->second == one) {
                myCoeff *= rational->getFraction();
                it = argFactors.erase(it);
            } else {
                ++it;
            }
        }
        InfRational remainingCoeff = myCoeff / commonCoeff;
        
        vector<NodePtr> dividedTerms;
        if(remainingCoeff != 1)
            dividedTerms.push_back(context.nodeFactory.makeNumber(remainingCoeff));
        
        // subtract the symbolic gcd's exponent from the existing exponent to find the quotient
        for (const auto& [gcdBase, gcdExp] : factors)
        {
            auto match = argFactors.find(gcdBase);
            // Guaranteed to find a match because gcdBase is a common divisor
            
            NodePtr remainingExp = OperatorNode::canonicalize(context.nodeFactory.makeOperator("-", {match->second, gcdExp}),context);
            
            if (RationalPtr expNum = SoftCasting::toRational(remainingExp); expNum && expNum->getFraction() == 0) {
                // exponent became zero, it's unneeded now
                argFactors.erase(match);
            } else {
                // update to the quotient's exponent
                match->second = remainingExp;
            }
        }

        // rebuild the divided argument back into an expression
        for (auto& [base, exp] : argFactors) {
            if (RationalPtr expNum = SoftCasting::toRational(exp); expNum && expNum->getFraction() == 1) {
                dividedTerms.push_back(std::move(base)); // if the exponent is 1, no need for a power node
            } else {
                dividedTerms.push_back(context.nodeFactory.makeOperator("^", {std::move(base), std::move(exp)}));
            }
        }

        if (dividedTerms.empty()) {
            factorsLeft.push_back(one); // base case if there's nothing left after division, leave a 1 (like xy + x -> x(y+1))
        } else {
            factorsLeft.push_back(OperatorNode::simplify(context.nodeFactory.makeOperator("*", dividedTerms),context));
        }
    }


    // rebuild the shared factors for the gcd itself
    vector<NodePtr> sharedFactors;
    sharedFactors.reserve(factors.size() + 1);

    if (commonCoeff != 1) {
        sharedFactors.push_back(context.nodeFactory.makeNumber(commonCoeff));
    }

    for (auto& [base, exp] : factors) 
    {
        if (RationalPtr expNum = SoftCasting::toRational(exp); expNum && expNum->getFraction() == 1) {
            sharedFactors.push_back(std::move(base));
        } else {
            sharedFactors.push_back(context.nodeFactory.makeOperator("^", {std::move(base), std::move(exp)}));
        }
    }
   
    NodePtr gcd = OperatorNode::simplify(context.nodeFactory.makeOperator("*",sharedFactors),context);
    return gcd;
}

NodePtr Utilities::fromMonomial(const NodePtr &base,const NodeContext& context, const UnivariatePolynomial::MonomialData &data)
{
    auto raised = context.nodeFactory.makeOperator("^",{base,context.nodeFactory.makeNumber(data.degree)});
    auto multiplied = context.nodeFactory.makeOperator("*",{data.coeff,raised});

    return OperatorNode::simplify(multiplied,context);
}

NodePtr Utilities::fromUnivariate(const UnivariatePolynomial &in,const NodeContext& context)
{
    NodePtr base = in.base;

    if(in.terms.empty())
        return nullptr;
    

    const NodePtr zero = context.nodeFactory.Zero();
    const NodePtr one = context.nodeFactory.One();

    vector<NodePtr> nodesToAdd;
    nodesToAdd.reserve(in.terms.size());

    for(const auto& term: in.terms)
    {
        if (term.coeff == zero)
            continue;

        if (term.degree == 0) {
            nodesToAdd.push_back(term.coeff);
            continue;
        }
        NodePtr varPart = (term.degree == 1)? base: context.nodeFactory.makeOperator("^", {base, context.nodeFactory.makeNumber(term.degree)});

        if (term.coeff == one) {
            nodesToAdd.push_back(std::move(varPart));
        } else {
            nodesToAdd.push_back(context.nodeFactory.makeOperator("*", {term.coeff, std::move(varPart)}));
        }
    }

    if(nodesToAdd.size() == 1)
        return nodesToAdd[0];

    OpPtr addition = context.nodeFactory.makeOperator("+",nodesToAdd);

    return OperatorNode::simplify(addition,context);
}

std::optional<Utilities::UnivariatePolynomial> Utilities::toUnivariate(NodePtr in, NodePtr base,const NodeContext& context)
{
    if(!in || !base)
        return std::nullopt; // guard

    if(in == base) // architecture guarantee if they have the same structure
        return std::optional<UnivariatePolynomial>({base, {{context.nodeFactory.One(),1}}});

    // check if the input contains the base, if it doesn't, treat the input as a constant
    if(!in->owns(base))
        return std::optional<UnivariatePolynomial>({base, {{in,0}}});

    auto op = SoftCasting::toOperator(in);
    if(!op)
        return std::nullopt;

    op = OperatorNode::unify(op,context); // guarantee sorting by complexity for addition / multiplication, and guarantee flattening

    if (op->getName() == "+") {
        UnivariatePolynomial result{base, {}};
        result.terms.reserve(op->getArguments().size());
        std::map<InfInt, NodePtr, std::greater<InfInt>> coeffMap;
        for (const auto& arg : op->getArguments()) {
            auto subPoly = toUnivariate(arg, base,context);
            if (!subPoly)
                return std::nullopt;

            for (const auto& term : subPoly->terms) {
                auto [it, inserted] = coeffMap.try_emplace(term.degree, term.coeff);
                if (!inserted) {
                    it->second = context.nodeFactory.makeOperator("+", {it->second, term.coeff});
                }
            }
        }

        for (auto& [degree, coeff] : coeffMap) {
            if(auto op = SoftCasting::toOperator(coeff))
                coeff = OperatorNode::simplify(op,context);

            if (coeff != context.nodeFactory.Zero()) {
                result.terms.push_back({std::move(coeff), degree});
            }
        }

        if (result.terms.empty()) {
            result.terms.push_back({context.nodeFactory.Zero(), 0});
        }

        return result;
    }

    if (op->getName() == "*") {
        NodePtr coeff = context.nodeFactory.One();
        std::optional<UnivariatePolynomial> basePart = std::nullopt;

        for (const auto& child : op->getArguments()) {
            if (!child->owns(base)) {
                coeff = context.nodeFactory.makeOperator("*",{coeff, child}); // accumulate constant factors
            } else {
                if (basePart) 
                    return std::nullopt; 
                basePart = toUnivariate(child, base,context);
                if (!basePart)
                    return std::nullopt;
            }
        }

        for (auto& term : basePart->terms) {
            term.coeff = OperatorNode::simplify(context.nodeFactory.makeOperator("*", {coeff, term.coeff}),context);
        }



        return basePart;
    }

    // base^exp where exp does not depend on the base
    if (op->getName() == "^") {
        if (op->getArgument(0) != base)
           return std::nullopt; // rejects (x + 1)^2 if (x + 1) isn't explicitly the base
        
        auto rationalExp = SoftCasting::toRational(op->getArgument(1));
        if(!rationalExp) // exponent must be rational
            return std::nullopt;

        auto denominator = rationalExp->getDenominator();
        auto numerator = rationalExp->getNumerator();
        if(denominator != 1 || numerator < 0) // the exponent must be a natural number including zero
            return std::nullopt;

        return UnivariatePolynomial{base, {{context.nodeFactory.One(), numerator}}};
    }

    // anything else that does contain the base, like sin(x) or ln(x), is not a polynomial
    return std::nullopt;
}

std::optional<Utilities::UnivariatePolynomial> Utilities::tryConvertToUnivariate(OpPtr in,const NodeContext& context, Config::BasePickingSettings settings)
{
    // not even a polynomial, just treat the whole expression as a trvial one
    if (in->getName() != "+")
        return toUnivariate(in, in,context);

    std::unordered_set<NodePtr> seenBases;
    vector<UnivariatePolynomial> valids;

    static auto isSymbol = [](NodePtr a){return SoftCasting::toSymbol(a) != nullptr;};

    auto candidates = in->getDescendants(isSymbol);

    for (const auto &desc : candidates)
    {
        if (SoftCasting::toRational(desc)) // extra guard, should never fire
            continue;
        auto op = SoftCasting::toOperator(desc);
        if (op && (op->getName()== "*" || op->getName() == "^"))  // skip other arithmetic nodes besides +, it's not worth it
        {
            continue;
        }

        if (!seenBases.insert(desc).second)
            continue; // already tested this base

        std::optional<UnivariatePolynomial> poly = toUnivariate(in, desc,context);
        
        // reject trivial polynomials
        if (!poly || poly->terms.empty())
            continue;
        if (poly->terms[0].degree == 0 || poly->terms[0].coeff == context.nodeFactory.Zero())
            continue;

        valids.push_back(std::move(*poly));
    }
    if (valids.empty())
        return toUnivariate(in, in,context);

    // filter for the smallest degree still above the minimum prefered degree
    // this is so that expensive algorithms can get the minimally complex polynomial
    // but specific ones like quadratic formula get a better one
    size_t bestIdx = 0;

    static auto isBetter = [](const UnivariatePolynomial &curr, const UnivariatePolynomial &best, const Config::BasePickingSettings& settings) -> bool {
        const InfInt &currDeg = curr.terms[0].degree;
        const InfInt &bestDeg = best.terms[0].degree;

        bool currMeetsMin = settings.preferMin && (currDeg >= settings.preferredMinimumDegree);
        bool bestMeetsMin = settings.preferMin && (bestDeg >= settings.preferredMinimumDegree);

        // if a candidate hits the minimum, prefer it
        if (currMeetsMin != bestMeetsMin) {
            return currMeetsMin;
        }

        

        if (currDeg != bestDeg) {
            if (currMeetsMin) // if both meet preferedMinimum, prefer smallest degree, then monic, then more complex structured base
                {return currDeg < bestDeg;}
            else // if neither meets preferedMinimum, prefer largest degree (closest to minimum), then monic, then more complex structured base
                {return currDeg > bestDeg;}
        }
        bool currMonic = (curr.terms[0].coeff == NodeFactory::One());
        bool bestMonic = (best.terms[0].coeff ==  NodeFactory::One());
        if(currMonic != bestMonic)
            return currMonic && !bestMonic;
    
        if (settings.preferComplexBases) {
            auto termCount = [](NodePtr n) -> size_t {
                auto op = SoftCasting::toOperator(n);
                return (op && op->getName() == "+") ? op->getArguments().size() : 1;
            };

            size_t currTerms = termCount(curr.terms[0].coeff);
            size_t bestTerms = termCount(best.terms[0].coeff);
            if (currTerms != bestTerms) {
                return currTerms > bestTerms;
            }

            if (curr.base != best.base &&
                (curr.base->type() != NodeType::Variable || best.base->type() != NodeType::Variable)) {
                return Node::moreComplexStructure(curr.base, best.base);
            }
        }
       
            
        if (curr.terms[0].coeff != best.terms[0].coeff) {
            bool currCoeffMoreComplex = Node::moreComplexStructure(curr.terms[0].coeff, best.terms[0].coeff);
            return settings.preferComplexBases ? currCoeffMoreComplex : !currCoeffMoreComplex;
        }
        
        if(curr.base->type() == NodeType::Variable && best.base->type() == NodeType::Variable)
            return Node::canonicalLess(curr.base,best.base);

        return Node::moreComplexStructure(curr.base,best.base);
    };

    for (size_t i = 1; i < valids.size(); ++i)
    {
        if(isBetter(valids[i],valids[bestIdx],settings))
        {
            bestIdx = i;
        }
    }

    return std::move(valids[bestIdx]);
}

std::optional<Utilities::UnivariatePolynomial> Utilities::factorByGrouping(const UnivariatePolynomial &a, UnivariatePolynomial &factorsLeft,const NodeContext& context)
{
    const size_t n = a.terms.size();
    if (n < 4) return std::nullopt;

    for (size_t i = 2; i <= n / 2; ++i)
    {
        if (n % i != 0) continue;
        auto commonBlock = factorByGrouping(a, factorsLeft,context, i);
        if (commonBlock)
            return commonBlock;
    }
    return std::nullopt;
}

std::optional<Utilities::UnivariatePolynomial> Utilities::factorByGrouping(const UnivariatePolynomial &a, UnivariatePolynomial &factorsLeft,const NodeContext& context, size_t sliceSize)
{
    const size_t n = a.terms.size();
    if (sliceSize < 2 || sliceSize > n / 2 || n % sliceSize != 0)
        return std::nullopt;

    factorsLeft = {};

    vector<NodePtr> window;
    window.reserve(sliceSize);

    vector<NodePtr> gcdTerms;
    gcdTerms.reserve(n / sliceSize);

    NodePtr commonSlice = nullptr;

    for (size_t i = 0; i < n; i += sliceSize)
    {
        window.clear();
        for (size_t j = i; j < i + sliceSize; ++j)
        {
            window.push_back(fromMonomial(a.base,context, a.terms[j]));
        }

        vector<NodePtr> factorsAfterGCD;
        NodePtr gcd = symbolicGcd(window, factorsAfterGCD,context);
        if (!gcd) gcd = context.nodeFactory.One();

        NodePtr currentSlice = OperatorNode::simplify(context.nodeFactory.makeOperator("+", factorsAfterGCD),context);

        if (!commonSlice)
        {
            commonSlice = currentSlice;
            gcdTerms.push_back(gcd);
        }
        else if (currentSlice == commonSlice)
        {
            gcdTerms.push_back(gcd);
        }
        else
        {
            // Check if currentSlice == -commonSlice
            NodePtr sumCheck = OperatorNode::simplify(context.nodeFactory.makeOperator("+", {commonSlice, currentSlice}),context);
            if (sumCheck == context.nodeFactory.Zero())
            {
                NodePtr negatedGcd = OperatorNode::simplify(context.nodeFactory.makeOperator("*", {NodeFactory::NegOne(), gcd}),context);
                gcdTerms.push_back(negatedGcd);
            }
            else // if the slices no longer match, that means commit this 
            {
                return std::nullopt; // slices dont match means exit
            }
        }
    }

    NodePtr gcdAddition = OperatorNode::simplify(context.nodeFactory.makeOperator("+", gcdTerms),context);

    auto outerPoly = toUnivariate(gcdAddition, a.base,context);
    auto innerPoly = toUnivariate(commonSlice, a.base,context);

    if (!outerPoly || !innerPoly)
        return std::nullopt;

    factorsLeft = std::move(*outerPoly);
    return innerPoly;
}

std::optional<std::pair<Utilities::UnivariatePolynomial, Utilities::UnivariatePolynomial>>
Utilities::polyLongDiv(const UnivariatePolynomial &p, const UnivariatePolynomial &q,const NodeContext& context, bool pseudo)
{
    if (p.terms.empty() || q.terms.empty() || p.base != q.base || !p.base)
        return std::nullopt;

    auto isZero = [](const UnivariatePolynomial &poly) {
        return poly.terms.empty() ||
               (poly.terms.size() == 1 && poly.terms[0].degree == 0 && poly.terms[0].coeff == NodeFactory::Zero());
    };

    if (isZero(q))
        return std::nullopt;

    UnivariatePolynomial rem = p;
    UnivariatePolynomial quo{p.base, {}};

    const InfInt &degQ = q.terms[0].degree;
    NodePtr leadQ = q.terms[0].coeff;
    std::map<InfInt, NodePtr, std::greater<InfInt>> termMap;
    while (!isZero(rem) && rem.terms[0].degree >= degQ)
    {
        InfInt degDiff = rem.terms[0].degree - degQ;
        NodePtr coeffQuo = pseudo ? rem.terms[0].coeff : OperatorNode::canonicalize(context.nodeFactory.makeOperator("/", {rem.terms[0].coeff, leadQ}),context);

        quo.terms.push_back({coeffQuo, degDiff});

        termMap.clear();
        
        for (size_t i = 1; i < rem.terms.size(); ++i) {
            termMap[rem.terms[i].degree] = pseudo ? OperatorNode::simplify(context.nodeFactory.makeOperator("*", {leadQ, rem.terms[i].coeff}),context): rem.terms[i].coeff;
        }
        for (size_t i = 1; i < q.terms.size(); ++i) {
            InfInt targetDeg = q.terms[i].degree + degDiff;
            NodePtr subTerm = context.nodeFactory.makeOperator("*", {coeffQuo, q.terms[i].coeff});
            auto it = termMap.find(targetDeg);
            if (it == termMap.end()) {
                termMap[targetDeg] = OperatorNode::canonicalize(context.nodeFactory.makeOperator("*", {context.nodeFactory.makeNumber(-1), subTerm}),context);
            } else {
                it->second = OperatorNode::canonicalize(context.nodeFactory.makeOperator("-", {it->second, subTerm}),context);
            }
        }

        rem.terms.clear();
        for (auto &[deg, coeff] : termMap) {
            if (coeff != context.nodeFactory.Zero()) {
                rem.terms.push_back({coeff, deg});
            }
        }
        if (rem.terms.empty()) {
            rem.terms.push_back({context.nodeFactory.Zero(), 0});
        }
    }

    if (quo.terms.empty()) {
        quo.terms.push_back({context.nodeFactory.Zero(), 0});
    }

    return std::make_pair(std::move(quo), std::move(rem));
}


std::optional<Utilities::UnivariatePolynomial> Utilities::polyGCD(UnivariatePolynomial a, UnivariatePolynomial b,const NodeContext& context) {
    auto isZero = [](const UnivariatePolynomial &poly) {
        return poly.terms.empty() || 
               (poly.terms.size() == 1 && poly.terms[0].degree == 0 && poly.terms[0].coeff == NodeFactory::Zero());
    };

    bool aIsZero = isZero(a);
    
    if(aIsZero && isZero(b))
        return std::nullopt;
    if(aIsZero)
    {
        a = std::move(b);
        b.terms.clear();
    }
    // perform polynomial long division over and over on the remainder 
    while (!isZero(b)) 
    {
        // if the remainder dropped degree, gcd is 1
        if (b.terms.size() == 1 && b.terms[0].degree == 0) {
            return UnivariatePolynomial{a.base, {{context.nodeFactory.One(), 0}}};
        }

        auto res = Utilities::polyLongDiv(a, b,context,true); // use psuedo division to avoid expression swelling
        if (!res) return std::nullopt;

        a = std::move(b);
        b = std::move(res->second);

        // clear fractional denominators to prevent expression swelling
        if (!isZero(b)) {
            vector<NodePtr> bCoeffs;
            bCoeffs.reserve(b.terms.size());
            for (const auto &t : b.terms) bCoeffs.push_back(t.coeff);

            vector<NodePtr> cleanCoeffs;
            if (auto g = Utilities::symbolicGcd(bCoeffs, cleanCoeffs,context); g && g != context.nodeFactory.One()) {
                for (size_t i = 0; i < b.terms.size(); ++i)
                    b.terms[i].coeff = cleanCoeffs[i];
            }
        }
    }



    vector<NodePtr> coeffs;
    coeffs.reserve(a.terms.size());
    for (const auto &term : a.terms) {
        coeffs.push_back(term.coeff);
    }

    vector<NodePtr> simplestCoeffs;
    NodePtr gcd = Utilities::symbolicGcd(coeffs, simplestCoeffs,context);

    if (gcd && gcd != context.nodeFactory.One()) {
        for (size_t i = 0; i < a.terms.size(); ++i) {
            a.terms[i].coeff = simplestCoeffs[i];
        }
    }

    return a;
}

std::optional<NodePtr> Utilities::coeffGCD(const UnivariatePolynomial &a, UnivariatePolynomial &reduced,const NodeContext& context)
{
    if (a.terms.empty())
        return std::nullopt;

    if (a.terms.size() == 1) {
        reduced = {a.base, {{context.nodeFactory.One(), a.terms[0].degree}}};
        return a.terms[0].coeff;
    }

    // collect all coeffs and run simple symbolic gcd first
    vector<NodePtr> coeffs;
    coeffs.reserve(a.terms.size());
    for (const auto &term : a.terms)
        coeffs.push_back(term.coeff);

    vector<NodePtr> dividedCoeffs;
    NodePtr rawGcd = symbolicGcd(coeffs, dividedCoeffs,context);

    // find a shared variable in the coeffs
    NodePtr sharedVar = nullptr;
    if (auto firstOp = SoftCasting::toOperator(dividedCoeffs[0])) {
        auto candidates = firstOp->getDescendants([](NodePtr n) {
            return SoftCasting::toSymbol(n) != nullptr;
        });

        for (const auto &sym : candidates) {
            if (sym == a.base) continue;

            bool validForAll = true;
            for (size_t i =1;i < dividedCoeffs.size();++i) {
                auto& c = dividedCoeffs[i];
                if (!c->owns(sym) || !toUnivariate(c, sym,context)) {
                    validForAll = false;
                    break;
                }
            }
            if (validForAll) {
                sharedVar = sym;
                break;
            }
        }

    }

    // if a shared variable exists, repeatedly take the gcd of each pair of coeffs in order
    NodePtr polyContentGcd = context.nodeFactory.One();
    if (sharedVar) {
        auto accPoly = toUnivariate(dividedCoeffs[0], sharedVar,context);
        for (size_t i = 1; i < dividedCoeffs.size() && accPoly; ++i) {
            auto nextPoly = toUnivariate(dividedCoeffs[i], sharedVar,context);
            if (!nextPoly) {
                accPoly = std::nullopt;
                break;
            }
            accPoly = polyGCD(*accPoly, *nextPoly,context);
            // early exit if gcd drops to degree 0
            if (accPoly && accPoly->terms.size() == 1 && accPoly->terms[0].degree == 0) {
                accPoly = std::nullopt;
                break;
            }
        }

        if (accPoly) {
            UnivariatePolynomial primitiveAcc;
            if (auto accContent = Utilities::coeffGCD(*accPoly, primitiveAcc,context); accContent) {
                *accPoly = std::move(primitiveAcc);
            }

            polyContentGcd = Utilities::fromUnivariate(*accPoly,context);
            for (size_t i = 0; i < dividedCoeffs.size(); ++i) {
                auto coeffPoly = Utilities::toUnivariate(dividedCoeffs[i], sharedVar,context);
                auto divRes = coeffPoly ? Utilities::polyLongDiv(*coeffPoly, *accPoly,context) : std::nullopt;
                if (!divRes) {
                    polyContentGcd = context.nodeFactory.One(); // fallback safely if division fails
                    break;
                }
                dividedCoeffs[i] = Utilities::fromUnivariate(divRes->first,context);
            }

            
        }
    }

    // combine the two gcds
    NodePtr totalGcd = OperatorNode::simplify(context.nodeFactory.makeOperator("*", {rawGcd, polyContentGcd}),context);

    // populate reduced
    reduced.base = a.base;
    reduced.terms.clear();
    reduced.terms.reserve(a.terms.size());
    for (size_t i = 0; i < a.terms.size(); ++i) {
        reduced.terms.push_back({dividedCoeffs[i], a.terms[i].degree});
    }

    return totalGcd;
}


// uses Yun's algorithm
vector<Utilities::RepeatedFactor> Utilities::factorOutRepeated(
    const UnivariatePolynomial &in, UnivariatePolynomial &outputAfterDividing,const NodeContext& context)
{
    if (in.terms.empty() || in.terms[0].degree <= 1) {
        return {};
    }

    // take an opaque polynomial derivative so that it can be used for the gcd
    // it's faster to compute it directly in the polynomial space, since (f(x)+g(x))' = f'(x)+g'(x) and (x^n)' = n*x^(n-1)
    UnivariatePolynomial derivative;
    derivative.terms.reserve(in.terms.size());
    derivative.base = in.base;

    for (const auto &term : in.terms) {
        if (term.degree == 0) continue;
        NodePtr newCoeff = OperatorNode::simplify(context.nodeFactory.makeOperator("*", {context.nodeFactory.makeNumber(term.degree), term.coeff}),context);
        derivative.terms.push_back({newCoeff, term.degree - 1});
    }

    if (derivative.terms.empty()) {
        return {};
    }

    // find gcd of the input and its derivative to extract all the multiple factors
    auto gcd = polyGCD(in, derivative,context);
    if (!gcd || gcd->terms.empty() || gcd->terms[0].degree == 0) {
        return {};
    }

    // divide f(x)/f'(x) to get the part with no duplicates
    auto noDuplicates = polyLongDiv(in, *gcd,context);
    if (!noDuplicates) return {};

    UnivariatePolynomial w = std::move(noDuplicates->first);
    UnivariatePolynomial g = std::move(*gcd);

    vector<RepeatedFactor> results;
    InfInt multiplicity = 1;

    static auto isConstant = [](const UnivariatePolynomial &p) {
        return p.terms.empty() || p.terms[0].degree == 0;
    };
    
    // peel away the multiplicities in the common factor, so that this function can return the factored version immediately
    // instead of x^20 + ... + 1, just (x+1)^20
    // when the remainder is constant, the final multiplicity has been extracted
    while (!isConstant(w)) {
        // find the next gcd
        auto nextGcd = polyGCD(w, g,context);
        if (!nextGcd) break;

        // perform the reduction again to turn x^20 + ... + 1 -> (x+1)(x^19 + ... + 1)
        auto exactFactorDiv = polyLongDiv(w, *nextGcd,context);
        if (!exactFactorDiv) break;

        if (!isConstant(exactFactorDiv->first)) {
            results.push_back({std::move(exactFactorDiv->first), multiplicity});
        }

        // Advance g = g / gcd(w, g) and w = gcd(w, g)
        auto nextGDiv = polyLongDiv(g, *nextGcd,context);
        if (!nextGDiv) break;

        g = std::move(nextGDiv->first);
        w = std::move(*nextGcd);
        multiplicity += 1;
    }

    // Repeated divisions in the loop accumulate scalar drift in g and results, since any scalar multiple of a polynomial can divide another offset with the inverse scalar.
    // Normalizing each extracted factor so there is no common scalar inside, then offsetting the whole thing outside guarantees a canonical representation.
    // To calculate that unaccounted offset, divide the original leading coeff of the unfactored polynomial by the product of all normalized leading coeffs (raised to their multiplicity).
    NodePtr leadingProduct = context.nodeFactory.One();
    for (auto &rf : results) {
        UnivariatePolynomial primitiveFactor;
        if (auto content = coeffGCD(rf.poly, primitiveFactor,context); content && *content != context.nodeFactory.One()) {
            rf.poly = std::move(primitiveFactor);
        }
        leadingProduct = OperatorNode::simplify(
            context.nodeFactory.makeOperator("*", {
                leadingProduct,
                context.nodeFactory.makeOperator("^", {rf.poly.terms[0].coeff, context.nodeFactory.makeNumber(rf.multiplicity)})
        }),context);
    }

    // Recover the exact constant remainder by dividing the original leading coefficient
    // by the product of the reduced factors' leading coefficients
    NodePtr exactScalar = OperatorNode::simplify(
        context.nodeFactory.makeOperator("/", {in.terms[0].coeff, leadingProduct}),context);
    outputAfterDividing = {in.base, {{exactScalar, 0}}};
    return results;

}


NodePtr Utilities::constructASTFromPolyDiv(const std::pair<UnivariatePolynomial, UnivariatePolynomial> &divisionRes, const UnivariatePolynomial& divisor,const NodeContext& context)
{
    NodePtr quotient = fromUnivariate(divisionRes.first,context);
    NodePtr remainder = fromUnivariate(divisionRes.second,context);

    NodePtr dividingTree = fromUnivariate(divisor,context);

    return OperatorNode::simplify(context.nodeFactory.makeOperator("+", {quotient, context.nodeFactory.makeOperator("/", {remainder,dividingTree})}),context);
}

std::optional<Utilities::UnivariatePolynomial> Utilities::reduceByDegreeGcd(const UnivariatePolynomial &poly,const NodeContext& context, InfInt targetDegree)
{
    if (!poly.base || poly.terms.size() < 2)
        return std::nullopt;
    

    InfInt degreeGcd = 0;
    for (const auto &term : poly.terms) {
        if (term.degree == 0) continue;
        degreeGcd = (degreeGcd == 0) ? term.degree : gcd(degreeGcd, term.degree);
        if (degreeGcd == 1)
            return std::nullopt; // Cannot compress degrees further
    }

    if (targetDegree > 0) // cuttoff negatives
    {
        if (poly.terms[0].degree % targetDegree != 0)
            return std::nullopt;
        InfInt subPower = poly.terms[0].degree / targetDegree;
        if (degreeGcd % subPower != 0)
            return std::nullopt;
        degreeGcd = subPower;
    }

    
    // substitute only if the gcd is non trivial and the polynomial's degree after subbing is not linear or constant
    if (degreeGcd <= 1 || poly.terms[0].degree / degreeGcd < 2)
        return std::nullopt;


    UnivariatePolynomial reduced;
    reduced.base = context.nodeFactory.makeOperator("^", {poly.base, context.nodeFactory.makeNumber(degreeGcd)}); // raise the base itself to the gcd
    reduced.terms.reserve(poly.terms.size());

    for (const auto &term : poly.terms) {
        reduced.terms.push_back({term.coeff, term.degree / degreeGcd});
    }

    return reduced;
}


NodePtr Utilities::quadraticFormula(const UnivariatePolynomial &quadratic,const NodeContext& context, Config::FactoringSettings settings)
{
    if (!quadratic.base || quadratic.terms.empty() || quadratic.terms.size() > 3 || quadratic.terms[0].degree != 2)
        return nullptr;

    NodePtr a = quadratic.terms[0].coeff;
    NodePtr b = context.nodeFactory.Zero();
    NodePtr c = context.nodeFactory.Zero();

    for (size_t i = 1; i < quadratic.terms.size(); ++i) {
        if (quadratic.terms[i].degree == 1)
            b = quadratic.terms[i].coeff;
        else if (quadratic.terms[i].degree == 0) 
            c = quadratic.terms[i].coeff;
        else
            return nullptr; // disallowed
    }
    static NodeFactory templateFactory(64 * 1024); // 64 KiB, never cleared
    static NodeContext templateCtx{templateFactory};

    static const NodePtr discriminantTemplate = Parser("__b__^2-4*__a__*__c__").buildAST(templateCtx);
        
    auto discriminant = context.nodeFactory.substitute(discriminantTemplate,templateCtx,Environment(std::map<std::string,NodePtr>{{"__a__",a},{"__b__",b},{"__c__",c}},context));

    if (auto op = SoftCasting::toOperator(discriminant))
        discriminant = OperatorNode::canonicalize(op, context);
    if (auto op = SoftCasting::toOperator(discriminant))
        discriminant = OperatorNode::factorize(op, context,settings);

    discriminant = OperatorNode::simplify(context.nodeFactory.makeOperator("sqrt",{discriminant}),context);

    if(!settings.complex && discriminant->owns(NodeFactory::getConstant("i")))
        return nullptr;

    static const NodePtr branch1 = Parser("(-__b__+__DELTA__)/(2*__a__)").buildAST(templateCtx);
    static const NodePtr branch2 = Parser("(-__b__-__DELTA__)/(2*__a__)").buildAST(templateCtx);


    auto firstBranch = context.nodeFactory.substitute(branch1,templateCtx,Environment(std::map<std::string,NodePtr>{{"__a__",a},{"__b__",b},{"__DELTA__",discriminant}},context));
    auto secondBranch = context.nodeFactory.substitute(branch2,templateCtx, Environment(std::map<std::string,NodePtr>{{"__a__",a},{"__b__",b},{"__DELTA__",discriminant}},context));

    if (auto op = SoftCasting::toOperator(firstBranch))
        firstBranch = OperatorNode::canonicalize(op,context);
    if (auto op = SoftCasting::toOperator(secondBranch))
        secondBranch = OperatorNode::canonicalize(op,context);

    auto diffA = OperatorNode::canonicalize(context.nodeFactory.makeOperator("-",{quadratic.base,firstBranch}),context);
    auto diffB = OperatorNode::canonicalize(context.nodeFactory.makeOperator("-",{quadratic.base,secondBranch}),context);

    vector<NodePtr> factors;
    if(a == context.nodeFactory.One())
        factors = {diffA, diffB};
    else
        factors = {a, diffA, diffB};

    auto finalRes = OperatorNode::simplify(context.nodeFactory.makeOperator("*", factors),context);

    bool cleanRationalRoots = (SoftCasting::toRational(discriminant) != nullptr);
    if(!settings.selective || cleanRationalRoots)
        return finalRes;

    auto original = fromUnivariate(quadratic,context);

    if ( !Node::moreComplexStructure(finalRes, original))
        return finalRes;

    return nullptr;
}
}
