#include "Foundational/Foundational.h"
#include <iostream>
#include <sstream>

using namespace Foundational;

namespace
{
	using ReductionRule = ReductionInfo (*)(Node&);

	int failures = 0;

	void Fail(const wchar_t* description, const wchar_t* reason)
	{
		std::wcerr << description << L": " << reason << L"\n";
		++failures;
	}

	void ExpectRule(
		const wchar_t* description,
		ReductionRule rule,
		ReductionType expected_type,
		Node input,
		const Node& expected,
		bool expected_acted = true)
	{
		Node actual = input;
		const ReductionInfo info = rule(actual);

		if (info.type != expected_type)
		{
			Fail(description, L"reported the wrong reduction type");
		}
		if (info.acted != expected_acted)
		{
			Fail(description, expected_acted ? L"did not report a reduction" : L"reported an unexpected reduction");
		}
		if (actual != expected)
		{
			std::wcerr << description << L"\nExpected: " << expected
				<< L"\nActual:   " << actual << L"\n";
			++failures;
		}
	}

	void ExpectCollapse(const wchar_t* description, Node input, const Node& expected, bool expected_acted)
	{
		Node actual = input;
		const bool acted = CollapseSingleTerm(actual);
		if (acted != expected_acted || actual != expected)
		{
			std::wcerr << description << L"\nExpected: " << expected
				<< L" (acted=" << expected_acted << L")\nActual:   " << actual
				<< L" (acted=" << acted << L")\n";
			++failures;
		}
	}
}

int main()
{
	Proposition a('a'), b('b'), c('c'), d('d'), e('e');
	Proposition truth(true), falsity(false);
	Object x('x'), y('y'), z('z');
	PropositionalFunction p('P'), q('Q');

	ExpectRule(L"double negation", ReduceDoubleNegation, ReductionType::DoubleNegation, NOT(NOT(a)), a);
	ExpectRule(L"double-negation no-op", ReduceDoubleNegation, ReductionType::DoubleNegation, NOT(a), NOT(a), false);
	ExpectRule(L"AND associativity", ReduceAssociativity, ReductionType::Associativity, AND(a, AND(b, c), d), AND(a, b, c, d));
	ExpectRule(L"OR associativity", ReduceAssociativity, ReductionType::Associativity, OR(a, OR(b, c), d), OR(a, b, c, d));
	ExpectRule(L"nested OR associativity", ReduceAssociativity, ReductionType::Associativity, OR(OR(OR(a, b), c), d), OR(a, b, c, d));
	ExpectRule(L"nested AND associativity", ReduceAssociativity, ReductionType::Associativity, AND(AND(AND(a, b), c), AND(d, AND(a, c))), AND(a, b, c, d, a, c));
	ExpectRule(L"associativity stops at other operators", ReduceAssociativity, ReductionType::Associativity, OR(OR(AND(a, OR(b, c)), c), d), OR(AND(a, OR(b, c)), c, d));
	ExpectRule(L"mixed associativity no-op", ReduceAssociativity, ReductionType::Associativity, AND(a, OR(b, c)), AND(a, OR(b, c)), false);
	ExpectRule(L"AND identity", ReduceIdentity, ReductionType::Identity, AND(a, truth, b), AND(a, b));
	ExpectRule(L"OR identity", ReduceIdentity, ReductionType::Identity, OR(a, falsity, b), OR(a, b));
	ExpectRule(L"AND identity with adjacent constants", ReduceIdentity, ReductionType::Identity, AND(a, truth, truth, b), AND(a, b));
	ExpectRule(L"OR identity with adjacent constants", ReduceIdentity, ReductionType::Identity, OR(a, falsity, falsity), a);
	ExpectRule(L"AND identity of only constants", ReduceIdentity, ReductionType::Identity, AND(truth, truth), truth);
	ExpectRule(L"OR identity of only constants", ReduceIdentity, ReductionType::Identity, OR(falsity, falsity, falsity), falsity);
	ExpectRule(L"identity no-op", ReduceIdentity, ReductionType::Identity, AND(a, b), AND(a, b), false);
	ExpectRule(L"OR annulment", ReduceAnnulment, ReductionType::Annulment, OR(a, truth, b), truth);
	ExpectRule(L"AND annulment", ReduceAnnulment, ReductionType::Annulment, AND(a, falsity, b), falsity);
	ExpectRule(L"annulment no-op", ReduceAnnulment, ReductionType::Annulment, OR(a, b), OR(a, b), false);
	ExpectCollapse(L"single AND cleanup", Node(NodeType::BooleanAnd, {a}), a, true);
	ExpectCollapse(L"single OR cleanup", Node(NodeType::BooleanOr, {a}), a, true);
	ExpectCollapse(L"multi-term cleanup no-op", AND(a, b), AND(a, b), false);
	ExpectRule(L"AND idempotence", ReduceIdempotence, ReductionType::Idempotence, AND(a, b, a, b), AND(a, b));
	ExpectRule(L"OR idempotence", ReduceIdempotence, ReductionType::Idempotence, OR(a, b, a, b), OR(a, b));
	ExpectRule(L"idempotence no-op", ReduceIdempotence, ReductionType::Idempotence, AND(a, b), AND(a, b), false);
	ExpectRule(L"OR complement", ReduceComplement, ReductionType::Complement, OR(a, NOT(a), b), truth);
	ExpectRule(L"AND complement", ReduceComplement, ReductionType::Complement, AND(a, NOT(a), b), falsity);
	ExpectRule(L"complement no-op", ReduceComplement, ReductionType::Complement, OR(a, b), OR(a, b), false);
	ExpectRule(L"De Morgan OR", ReduceDeMorgan, ReductionType::DeMorgan, NOT(OR(a, b, c)), AND(NOT(a), NOT(b), NOT(c)));
	ExpectRule(L"De Morgan AND", ReduceDeMorgan, ReductionType::DeMorgan, NOT(AND(a, b, c)), OR(NOT(a), NOT(b), NOT(c)));
	ExpectRule(L"De Morgan no-op", ReduceDeMorgan, ReductionType::DeMorgan, NOT(a), NOT(a), false);

	ExpectRule(L"singular OR absorption", ReduceSingularAbsorption, ReductionType::SingularAbsorption, OR(a, AND(a, b)), a);
	ExpectRule(L"singular OR complement absorption", ReduceSingularAbsorption, ReductionType::SingularAbsorption, OR(NOT(a), AND(a, b)), OR(NOT(a), b));
	ExpectRule(L"singular AND absorption", ReduceSingularAbsorption, ReductionType::SingularAbsorption, AND(a, OR(a, b)), a);
	ExpectRule(L"singular AND complement absorption", ReduceSingularAbsorption, ReductionType::SingularAbsorption, AND(NOT(a), OR(a, b)), AND(NOT(a), b));
	ExpectRule(L"singular absorption no-op", ReduceSingularAbsorption, ReductionType::SingularAbsorption, OR(a, AND(b, c)), OR(a, AND(b, c)), false);
	ExpectRule(L"group OR absorption", ReduceGroupAbsorption, ReductionType::GroupAbsorption, OR(AND(a, b), AND(a, b, c), AND(a, b, d)), AND(a, b));
	ExpectRule(L"group AND absorption", ReduceGroupAbsorption, ReductionType::GroupAbsorption, AND(OR(a, b), OR(a, b, c), OR(a, b, d)), OR(a, b));
	ExpectRule(L"group OR absorption keeps one duplicate", ReduceGroupAbsorption, ReductionType::GroupAbsorption, OR(AND(a, b), AND(b, a), c), OR(AND(a, b), c));
	ExpectRule(L"group AND absorption keeps one duplicate", ReduceGroupAbsorption, ReductionType::GroupAbsorption, AND(OR(a, b), OR(b, a), c), AND(OR(a, b), c));
	ExpectRule(L"group absorption no-op", ReduceGroupAbsorption, ReductionType::GroupAbsorption, OR(AND(a, b), AND(a, c)), OR(AND(a, b), AND(a, c)), false);
	ExpectRule(
		L"predistributive OR absorption",
		ReducePredistributiveAbsorption,
		ReductionType::PredistributiveAbsorption,
		OR(AND(a, b, c, d), AND(NOT(a), e), AND(NOT(b), e), AND(NOT(c), e), AND(NOT(d), e)),
		OR(AND(a, b, c, d), e));
	ExpectRule(
		L"predistributive AND absorption",
		ReducePredistributiveAbsorption,
		ReductionType::PredistributiveAbsorption,
		AND(OR(a, b, c, d), OR(NOT(a), e), OR(NOT(b), e), OR(NOT(c), e), OR(NOT(d), e)),
		AND(OR(a, b, c, d), e));
	ExpectRule(L"predistributive absorption no-op", ReducePredistributiveAbsorption, ReductionType::PredistributiveAbsorption, OR(AND(a, b), AND(NOT(a), c)), OR(AND(a, b), AND(NOT(a), c)), false);
	ExpectRule(L"predistributive joint residuals no-op", ReducePredistributiveAbsorption, ReductionType::PredistributiveAbsorption, OR(AND(a, b, d), AND(NOT(a), NOT(b), c), AND(NOT(d), c)), OR(AND(a, b, d), AND(NOT(a), NOT(b), c), AND(NOT(d), c)), false);
	ExpectRule(L"predistributive common residual no-op", ReducePredistributiveAbsorption, ReductionType::PredistributiveAbsorption, OR(AND(a, b, c), AND(NOT(a), NOT(b), d), AND(NOT(a), NOT(c), d)), OR(AND(a, b, c), AND(NOT(a), NOT(b), d), AND(NOT(a), NOT(c), d)), false);
	{
		std::vector<Node> absorberTerms;
		std::vector<Node> inputTerms;
		for (int i = 0; i < 40; ++i)
		{
			const std::wstring name = L"x" + std::to_wstring(i);
			Proposition term(name.c_str());
			absorberTerms.push_back(term);
			inputTerms.push_back(AND(NOT(term), e));
		}

		const Node absorber = AND(absorberTerms);
		inputTerms.insert(inputTerms.begin(), absorber);
		ExpectRule(
			L"predistributive absorption scales beyond bitmask width",
			ReducePredistributiveAbsorption,
			ReductionType::PredistributiveAbsorption,
			OR(inputTerms),
			OR(absorber, e));
	}
	ExpectRule(L"distribution", DistributeAnds, ReductionType::Distribution, AND(a, OR(b, c)), OR(AND(b, a), AND(c, a)));
	ExpectRule(L"distribution no-op", DistributeAnds, ReductionType::Distribution, OR(a, AND(b, c)), OR(a, AND(b, c)), false);
	ExpectRule(L"two-term OR redundancy", ReduceRedundancy, ReductionType::Redundancy, OR(AND(a, b), AND(a, NOT(b))), a);
	ExpectRule(L"two-term AND redundancy", ReduceRedundancy, ReductionType::Redundancy, AND(OR(a, b), OR(a, NOT(b))), a);
	ExpectRule(L"outside OR redundancy", ReduceRedundancy, ReductionType::Redundancy, OR(AND(a, b), AND(a, NOT(c)), AND(b, c)), OR(AND(a, NOT(c)), AND(b, c)));
	ExpectRule(L"outside AND redundancy", ReduceRedundancy, ReductionType::Redundancy, AND(OR(a, b), OR(NOT(a), c), OR(b, c)), AND(OR(NOT(a), c), OR(a, b)));
	ExpectRule(L"redundancy no-op", ReduceRedundancy, ReductionType::Redundancy, OR(AND(a, b), AND(a, c)), OR(AND(a, b), AND(a, c)), false);
	{
		const Node nested = AND(a, AND(a, b));
		const Node pair = AND(AND(a, b), AND(a, b, c));
		ExpectRule(L"singular OR absorption stops at a shortened term", ReduceSingularAbsorption, ReductionType::SingularAbsorption, OR(a, AND(NOT(a), OR(c, a))), OR(a, OR(c, a)));
		ExpectRule(L"singular AND absorption stops at a shortened term", ReduceSingularAbsorption, ReductionType::SingularAbsorption, AND(a, OR(NOT(a), AND(c, a))), AND(a, AND(c, a)));
		ExpectRule(L"singular absorption stops at the last term", ReduceSingularAbsorption, ReductionType::SingularAbsorption, OR(nested, AND(nested, c)), nested);
		ExpectRule(L"group absorption stops at the last term", ReduceGroupAbsorption, ReductionType::GroupAbsorption, OR(pair, AND(AND(a, b), AND(a, b, c), d)), pair);
		ExpectRule(L"OR identity stops at the last term", ReduceIdentity, ReductionType::Identity, OR(falsity, AND(a, falsity)), AND(a, falsity));
		ExpectRule(L"AND identity stops at the last term", ReduceIdentity, ReductionType::Identity, AND(truth, OR(a, truth)), OR(a, truth));
		ExpectRule(L"idempotence keeps repeated parameters", ReduceIdempotence, ReductionType::Idempotence, OR(p(x, y, x), p(x, y, x)), p(x, y, x));
	}

	ExpectRule(L"universal independence", ReduceQuantifierIndependence, ReductionType::QuantifierIndependence, FOR_ALL(x, p(y)), p(y));
	ExpectRule(L"existential independence", ReduceQuantifierIndependence, ReductionType::QuantifierIndependence, FOR_SOME(x, p(y)), p(y));
	ExpectRule(L"independence no-op", ReduceQuantifierIndependence, ReductionType::QuantifierIndependence, FOR_ALL(x, p(x)), FOR_ALL(x, p(x)), false);
	ExpectRule(L"negated universal", ReduceQuantifierNegation, ReductionType::QuantifierNegation, NOT(FOR_ALL(x, p(x))), FOR_SOME(x, NOT(p(x))));
	ExpectRule(L"negated existential", ReduceQuantifierNegation, ReductionType::QuantifierNegation, NOT(FOR_SOME(x, p(x))), FOR_ALL(x, NOT(p(x))));
	ExpectRule(L"quantifier negation no-op", ReduceQuantifierNegation, ReductionType::QuantifierNegation, NOT(p(x)), NOT(p(x)), false);
	ExpectRule(L"compound universal OR", ReduceCompoundQuantifiers, ReductionType::CompoundQuantifiers, OR(FOR_ALL(x, p(x)), q(y)), FOR_ALL(x, OR(p(x), q(y))));
	ExpectRule(L"compound existential AND", ReduceCompoundQuantifiers, ReductionType::CompoundQuantifiers, AND(FOR_SOME(x, p(x)), q(y)), FOR_SOME(x, AND(p(x), q(y))));
	ExpectRule(L"compound quantifier no-op", ReduceCompoundQuantifiers, ReductionType::CompoundQuantifiers, OR(a, b), OR(a, b), false);
	ExpectRule(L"universal quantified idempotence", ReduceQuantifiedIdempotence, ReductionType::QuantifiedIdempotence, FOR_ALL(x, AND(p(x), p(y))), FOR_ALL(x, p(x)));
	ExpectRule(L"existential quantified idempotence", ReduceQuantifiedIdempotence, ReductionType::QuantifiedIdempotence, FOR_SOME(x, OR(p(x), p(y))), FOR_SOME(x, p(x)));
	ExpectRule(L"quantified idempotence no-op", ReduceQuantifiedIdempotence, ReductionType::QuantifiedIdempotence, FOR_ALL(x, OR(p(x), p(y))), FOR_ALL(x, OR(p(x), p(y))), false);
	ExpectRule(L"universal quantified absorption", ReduceQuantifiedAbsorption, ReductionType::QuantifiedAbsorption, FOR_ALL(x, OR(p(x), p(y))), FOR_ALL(x, p(y)));
	ExpectRule(L"existential quantified absorption", ReduceQuantifiedAbsorption, ReductionType::QuantifiedAbsorption, FOR_SOME(x, AND(p(x), p(y))), FOR_SOME(x, p(y)));
	ExpectRule(L"quantified absorption no-op", ReduceQuantifiedAbsorption, ReductionType::QuantifiedAbsorption, FOR_ALL(x, AND(p(x), p(y))), FOR_ALL(x, AND(p(x), p(y))), false);
	ExpectRule(L"universal quantified annulment", ReduceQuantifiedAnnulment, ReductionType::QuantifiedAnnulment, FOR_ALL(x, AND(p(x), NOT(p(y)))), FOR_ALL(x, falsity));
	ExpectRule(L"proof by contradiction", ReduceByContradiction, ReductionType::ProofByContradiction, FOR_SOME(x, FOR_ALL(y, OR(NOT(p(x)), p(y)))), truth);
	ExpectRule(L"refutation by contradiction", ReduceByContradiction, ReductionType::ProofByContradiction, FOR_ALL(x, FOR_SOME(y, AND(p(x), NOT(p(y))))), falsity);
	ExpectRule(L"proof by contradiction no-op", ReduceByContradiction, ReductionType::ProofByContradiction, FOR_ALL(x, p(x)), FOR_ALL(x, p(x)), false);
	ExpectRule(L"existential quantified annulment", ReduceQuantifiedAnnulment, ReductionType::QuantifiedAnnulment, FOR_SOME(x, OR(p(x), NOT(p(y)))), FOR_SOME(x, truth));
	{
		Node quantified = FOR_ALL(x, AND(p(x), NOT(p(y))));
		std::wostringstream output;
		std::wstreambuf* previous_output = std::wcout.rdbuf(output.rdbuf());
		const ReductionInfo info = ReduceQuantifiedAnnulment(quantified);
		std::wcout.rdbuf(previous_output);

		if (!output.str().empty())
		{
			Fail(L"quantified annulment output", L"wrote to stdout during a normal reduction");
		}
		if (info.substeps.empty())
		{
			Fail(L"quantified annulment trace", L"discarded the substituted expression's reduction steps");
		}
	}

	ExpectRule(L"implication definition", ExpandImplication, ReductionType::ImplicationDefinition, IMPLIES(a, b), OR(NOT(a), b));
	ExpectRule(L"implication definition no-op", ExpandImplication, ReductionType::ImplicationDefinition, OR(a, b), OR(a, b), false);
	ExpectRule(L"equivalence definition", ExpandEquivalence, ReductionType::EquivalenceDefinition, IFF(a, b), AND(IMPLIES(a, b), IMPLIES(b, a)));
	ExpectRule(L"equivalence definition no-op", ExpandEquivalence, ReductionType::EquivalenceDefinition, OR(a, b), OR(a, b), false);

	return failures == 0 ? 0 : 1;
}
