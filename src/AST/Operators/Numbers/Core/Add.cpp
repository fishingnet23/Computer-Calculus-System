#include "../../../include/NodeFactory.hpp"
#include "../../../include/Utilities.hpp"
#include "Add.hpp"
#include "Multiply.hpp"
#include "Exponentiate.hpp"
namespace AST
{
    Add::Add():OpDefinition({OpProperty::COMMUTATIVE,OpProperty::TRUE_ASSOCIATIVE}){}

    InfFloat Add::approximate(const vector<InfFloat>& values,const NodeContext& context) const
    {
        
        InfFloat f("0");

        for (const auto& arg : values) {
            f+=arg;
        }
        return f;
    }

    ScalarNodePtr Add::simplify(ScalarOpPtr opNode,const NodeContext& context) const
    {
        const auto& oldArgs = opNode->getArguments<NodeKind::Number>();

        constexpr int IDENTITY_ELEMENT = 0;

        std::map<std::pair<ScalarNodePtr,InfRational>, InfRational> map; 
        InfRational constant(IDENTITY_ELEMENT); // default value

        for(auto arg : oldArgs)
        {
            InfRational coeff(1); 
            InfRational degree(1);
            ScalarNodePtr nodeToInsert = arg;

            if(auto rational = SoftCasting::toRational(arg)) {
                constant += rational->getFraction();
                continue;
            }

            // extract coefficient
            if(auto op = SoftCasting::toOperator(nodeToInsert); op && op->is<Multiply>()) {
                if(auto coeffNode = SoftCasting::toRational(op->getArgument(0))) {
                    coeff = coeffNode->getFraction();
                    nodeToInsert = ScalarNodePtr{op->remakeWithoutArgument(0,context).get()};
                    
                    // unwrap if it's one node left AND a multiplication
                    if(auto checkOp = SoftCasting::toOperator(nodeToInsert); checkOp && checkOp->is<Multiply>() && checkOp->getArguments().size() == 1) {
                        nodeToInsert = checkOp->getArgument<NodeKind::Number>(0);
                    }
                }
            }

            // extract degree (after coeffecient)
            if(auto op = SoftCasting::toOperator(nodeToInsert); op && op->is<Exponentiate>()) {
                auto exponent = op->getArgument(1);
                if(auto expRat = SoftCasting::toRational(exponent)) {
                    degree = expRat->getFraction();
                    nodeToInsert = op->getArgument<NodeKind::Number>(0); // strip to core base
                }
            }

            // now the node is in polynomial form, store by degree -> coeff mapping
            std::pair nodeAndDegree = {nodeToInsert, degree};
            map[nodeAndDegree] += coeff; 
        }

        

        // simplify the map
        std::map<std::pair<ScalarNodePtr,InfRational>, InfRational> simplifiedMap; 
        for(auto& [nodeAndDegree,coeff]:map)
        {
            const auto& node = nodeAndDegree.first;
            const auto& degree = nodeAndDegree.second;

            if(coeff == 0) // 0x^n -> 0
                continue;
            else if(degree == 0) { //n*x^0 -> n
                constant+=coeff;
                continue;
            }
            else if(degree == 1)
                if(auto rational = SoftCasting::toRational(node)) {
                    constant += coeff * rational->getFraction();
                    continue;
                }
            simplifiedMap[nodeAndDegree] = coeff; // copy nontrivial information
        }

        map.clear(); // clear the outdated map

        // rebuild the simplified arguments using the cached information
        vector<ScalarNodePtr> reconstructed;
        reconstructed.reserve(oldArgs.size());

        // if the constant will actually matter, insert it first
        if(constant != IDENTITY_ELEMENT)
            reconstructed.push_back(context.nodeFactory.makeNumber(constant));
        
        for(auto& [nodeAndDegree,coeff]:simplifiedMap)
        {
            const auto& node = nodeAndDegree.first;
            const auto& degree = nodeAndDegree.second;

            if(coeff == 1 && degree == 1)
                reconstructed.push_back(node);
            else if(coeff == 1 && degree != 1)
                reconstructed.push_back(context.nodeFactory.makeOperator<NodeKind::Number>("^",{node, context.nodeFactory.makeNumber(degree)}));
            else if(coeff != 1 && degree == 1)
                reconstructed.push_back(context.nodeFactory.makeOperator<NodeKind::Number>("*",{context.nodeFactory.makeNumber(coeff), node}));
            else
                reconstructed.push_back(context.nodeFactory.makeOperator<NodeKind::Number>("*",{context.nodeFactory.makeNumber(coeff),context.nodeFactory.makeOperator<NodeKind::Number>("^",{node, context.nodeFactory.makeNumber(degree)})}));
        }        

        opNode = context.nodeFactory.getWithArguments<NodeKind::Number>(opNode,reconstructed); // wash away the old structure at this node

        return localCollapseStructure(opNode,context); // final collapse handling in case of a malformed operation
        // particularly, constants that only flattened out during reconstruction, such as in the degree = 1 or degree = 0 case
    }
    ScalarNodePtr Add::expand(ScalarOpPtr opNode,const NodeContext& context) const
    {
        return opNode;
    }
    ScalarNodePtr Add::localCollapseStructure(ScalarOpPtr opNode, const NodeContext& context) const
    {
        const auto& oldArgs = opNode->getArguments<NodeKind::Number>();

        vector<ScalarNodePtr> newArgs;
        newArgs.reserve(oldArgs.size());
        InfRational constant(0);
        for(const auto& node: oldArgs)
        {
            if(const auto& number = SoftCasting::toRational(node))
            {
                if(number->getFraction() == 0)
                    continue;
                constant += number->getFraction();
                continue;
            }

            newArgs.push_back(node);
        }

        if (newArgs.empty())
            return context.nodeFactory.makeNumber(constant);
        if(constant != 0)
            newArgs.push_back(context.nodeFactory.makeNumber(constant));
        if(newArgs.size() == 1)
            return newArgs[0]; // collapse to child

        opNode = context.nodeFactory.getWithArguments<NodeKind::Number>(opNode,newArgs);
        return opNode;
    }
    std::string Add::toString(const ArgRange<NodeKind::Number> &args) const
    {
        std::string str;
        
        if(args.empty())
            return str;
        str = args[0]->toString();

        for(size_t i = 1;i<args.size();i++)
        {
            auto inner = args[i]->toString();
            if(!inner.empty() && inner[0] == '-')
                str += inner;
            else
                str+="+" + inner;
        }

        return str;
    }

    std::string Add::toLaTeX(const ArgRange<NodeKind::Number> &args, const LaTeXSettings &settings) const
    {
        std::string str = "";
        if(args.size() == 0)
            return str;
        str += args[0]->toLaTeX(settings);

        for(size_t i = 1;i<args.size();i++)
        {
            auto inner = args[i]->toLaTeX(settings);
            if(inner.size() > 0 && inner[0] == '-')
                str += inner;
            else
                str+="+" + inner;
        }

        return str;
    }

    ScalarNodePtr Add::factorize(ScalarOpPtr opNode,const NodeContext& context, Config::FactoringSettings settings) const
    {
        const auto& arguments = opNode->getArguments<NodeKind::Number>();

       
        vector<ScalarNodePtr> finalFactors;

        // extract gcd and store factors left after division by the gcd
        vector<ScalarNodePtr> factorsLeft;

        StepTimer st{"symbolic gcd step"};
        ScalarNodePtr gcd = Utilities::symbolicGcd(arguments, factorsLeft,context); 
        
        // defaults if gcd is 1
        ScalarNodePtr remainingSum = opNode;

        auto buildResult = [&]()
        {
            finalFactors.push_back(remainingSum);
            return OperatorNode::simplify(context.nodeFactory.makeOperator<NodeKind::Number>("*", finalFactors),context);
        };

        if (gcd && gcd != NodeFactory::One())
        {
            // reconstuct a new sum from the divided factors
            auto rawSum = context.nodeFactory.makeOperator<NodeKind::Number>("+", factorsLeft);
            remainingSum = OperatorNode::simplify(rawSum,context);

            finalFactors.push_back(gcd);
        }

        ScalarOpPtr sum = SoftCasting::toOperator<NodeKind::Number>(remainingSum);

        if(!sum)
            return buildResult();

        st = {"try convert to univariate step 1"};
        // pick the lowest possible degree that can actually have repeated factors, 2
        auto polynomialRemainder = Utilities::tryConvertToUnivariate(sum, context,{true,1});

        if(!polynomialRemainder)
        {
            return buildResult();
        }

        // get coeff gcd of the polynomial, since now everything is grouped by degree

        st.lap("coeff gcd step");
        Utilities::UnivariatePolynomial reducedRemainder;
        if (auto contentGcd = Utilities::coeffGCD(*polynomialRemainder, reducedRemainder,context);
            contentGcd && *contentGcd != NodeFactory::One())
        {
            *polynomialRemainder = std::move(reducedRemainder);
            remainingSum = Utilities::fromUnivariate(*polynomialRemainder,context);
            finalFactors.push_back(*contentGcd);

            if (!SoftCasting::toOperator(remainingSum))
                return buildResult();
        }

        st.lap("factor out repeated step");
        Utilities::UnivariatePolynomial noDuplicates;

        auto repeatedFactors = Utilities::factorOutRepeated(*polynomialRemainder, noDuplicates,context);
        if (!repeatedFactors.empty()) {
            for (const auto &repeated : repeatedFactors) {
                ScalarNodePtr factorNode = Utilities::fromUnivariate(repeated.poly,context);
                if (repeated.multiplicity > 1) {
                    factorNode = context.nodeFactory.makeOperator<NodeKind::Number>("^", {factorNode, context.nodeFactory.makeNumber(repeated.multiplicity)});
                }
                finalFactors.push_back(factorNode);
            }
            *polynomialRemainder = std::move(noDuplicates);
            remainingSum = Utilities::fromUnivariate(*polynomialRemainder,context);

            if(auto op = SoftCasting::toOperator(remainingSum))
            {
                remainingSum = OperatorNode::canonicalize(op,context);
                polynomialRemainder = Utilities::toUnivariate(remainingSum, polynomialRemainder->base,context);
                if(!polynomialRemainder)
                    return buildResult();
            }
        }        

        st.lap("factor by grouping step");
        // factor by grouping
        Utilities::UnivariatePolynomial factorsLeftAfterGrouping;
        auto groupedCommon = Utilities::factorByGrouping(*polynomialRemainder, factorsLeftAfterGrouping,context);
        if (groupedCommon) 
        {
            finalFactors.push_back(Utilities::fromUnivariate(*groupedCommon,context));
            *polynomialRemainder = std::move(factorsLeftAfterGrouping);
            remainingSum = Utilities::fromUnivariate(*polynomialRemainder,context);

            // Sync remainingSum and polynomialRemainder in case canonicalize simplifies it
            if (auto op = SoftCasting::toOperator(remainingSum)) {
                remainingSum = OperatorNode::canonicalize(op,context);
                auto newRemainder = Utilities::toUnivariate(remainingSum, polynomialRemainder->base,context);
                if (newRemainder)
                    *polynomialRemainder = std::move(*newRemainder);
                else
                    remainingSum = Utilities::fromUnivariate(*polynomialRemainder,context);
            }
        }

        // after the expensive algorithms, get the highest degree view of the polynomial

        st.lap("most complex poly view");
        Utilities::UnivariatePolynomial mostComplexPolynomialView = std::move(*polynomialRemainder);
        if(auto op = SoftCasting::toOperator<NodeKind::Number>(remainingSum))
            if(auto res = Utilities::tryConvertToUnivariate(op,context, Config::BasePickingSettings{false}))
                mostComplexPolynomialView = *res;

       
        if (!mostComplexPolynomialView.terms.empty() && mostComplexPolynomialView.terms[0].degree > 2) {
            if (auto reduced = Utilities::reduceByDegreeGcd(mostComplexPolynomialView,context,2)) {
                mostComplexPolynomialView = std::move(*reduced);
            }
        }

        st.lap("quadratic formula");
        auto quadratic = Utilities::quadraticFormula(mostComplexPolynomialView,context, settings);
        if (quadratic) {
            remainingSum = quadratic;
            mostComplexPolynomialView = {mostComplexPolynomialView.base,{{NodeFactory::Zero(),0}}};
        }
        
        auto remainingOp = SoftCasting::toOperator<NodeKind::Number>(remainingSum);
        if(!remainingOp)
            return buildResult();
        

        st.lap("recurse down into coeffs step");
        auto freshPoly = Utilities::tryConvertToUnivariate(remainingOp,context,{true,1,true});
        if(!freshPoly)
            return buildResult();
        // if there is still an addition left, recursively split and factor into the coeffs
        if(freshPoly->terms[0].degree == 1)
        {
            bool validChangeHappened = false;
            for (auto& term : freshPoly->terms) {
                auto coeffAdd = SoftCasting::toOperator<NodeKind::Number>(term.coeff);
                if (!coeffAdd || !coeffAdd->is<Add>()) 
                    continue;
                ScalarNodePtr factoredCoeff = this->factorize(coeffAdd, context, settings); // recursive step
                if (factoredCoeff != term.coeff) {
                    term.coeff = factoredCoeff;
                    validChangeHappened = true;
                }
            }

            ScalarNodePtr groupedForm = Utilities::fromUnivariate(*freshPoly, context);
            if (validChangeHappened || groupedForm != remainingSum) {
                remainingSum = groupedForm;
                return buildResult();
            }

        }

        st.lap("end step");
        return buildResult();
    }

    ScalarOpPtr Add::buildInverseOf(ScalarOpPtr opToInvert,const NodeContext& context) const
    {
        if(opToInvert->getDefinition()->getName() != getName())
            return nullptr; // not the same operator

        const auto& args = opToInvert->getArguments<NodeKind::Number>();
        vector<ScalarNodePtr> newArgs;
        newArgs.reserve(args.size());

        // The addition operator is invertible by negating all of its arguments, 
        // so we can build the inverse by negating all of the arguments of the inputted operator

        // Adding the new operator and this operator will always simplify to 0, the addative identiy.
        for(const auto& arg: args)
        {
            auto negated = context.nodeFactory.makeOperator<NodeKind::Number>("*",{NodeFactory::NegOne(),arg});
            newArgs.push_back(negated);
        }

        return context.nodeFactory.makeOperator<NodeKind::Number>(getName(),newArgs);
    }
}
