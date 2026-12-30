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
		Node actual = input.Copy();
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

	void ExpectCleanup(const wchar_t* description, Node input, const Node& expected, bool expected_acted)
	{
		Node actual = input.Copy();
		const bool acted = BA_REDUCTION_Cleanup(actual);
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

	// Boolean algebra: basic structural rules.
	ExpectRule(L"double negation", BA_REDUCTION_DoubleNegation, ReductionType::DOUBLE_NEGATION, NOT(NOT(a)), a);
	ExpectRule(L"double-negation no-op", BA_REDUCTION_DoubleNegation, ReductionType::DOUBLE_NEGATION, NOT(a), NOT(a), false);
	ExpectRule(L"AND associativity", BA_REDUCTION_GatherAssociativity, ReductionType::GATHER_ASSOCIATIVITY, AND(a, AND(b, c), d), AND(a, b, c, d));
	ExpectRule(L"OR associativity", BA_REDUCTION_GatherAssociativity, ReductionType::GATHER_ASSOCIATIVITY, OR(a, OR(b, c), d), OR(a, b, c, d));
	ExpectRule(L"mixed associativity no-op", BA_REDUCTION_GatherAssociativity, ReductionType::GATHER_ASSOCIATIVITY, AND(a, OR(b, c)), AND(a, OR(b, c)), false);
	ExpectRule(L"AND identity", BA_REDUCTION_Identity, ReductionType::IDENTITY, AND(a, truth, b), AND(a, b));
	ExpectRule(L"OR identity", BA_REDUCTION_Identity, ReductionType::IDENTITY, OR(a, falsity, b), OR(a, b));
	ExpectRule(L"identity no-op", BA_REDUCTION_Identity, ReductionType::IDENTITY, AND(a, b), AND(a, b), false);
	ExpectRule(L"OR annulment", BA_REDUCTION_Annulment, ReductionType::ANNULMENT, OR(a, truth, b), truth);
	ExpectRule(L"AND annulment", BA_REDUCTION_Annulment, ReductionType::ANNULMENT, AND(a, falsity, b), falsity);
	ExpectRule(L"annulment no-op", BA_REDUCTION_Annulment, ReductionType::ANNULMENT, OR(a, b), OR(a, b), false);
	ExpectCleanup(L"single AND cleanup", Node(NodeType::BooleanAnd, {a}), a, true);
	ExpectCleanup(L"single OR cleanup", Node(NodeType::BooleanOr, {a}), a, true);
	ExpectCleanup(L"multi-term cleanup no-op", AND(a, b), AND(a, b), false);
	ExpectRule(L"AND idempotence", BA_REDUCTION_Idempotent, ReductionType::IDEMPOTENT, AND(a, b, a, b), AND(a, b));
	ExpectRule(L"OR idempotence", BA_REDUCTION_Idempotent, ReductionType::IDEMPOTENT, OR(a, b, a, b), OR(a, b));
	ExpectRule(L"idempotence no-op", BA_REDUCTION_Idempotent, ReductionType::IDEMPOTENT, AND(a, b), AND(a, b), false);
	ExpectRule(L"OR complement", BA_REDUCTION_Complement, ReductionType::COMPLEMENT, OR(a, NOT(a), b), truth);
	ExpectRule(L"AND complement", BA_REDUCTION_Complement, ReductionType::COMPLEMENT, AND(a, NOT(a), b), falsity);
	ExpectRule(L"complement no-op", BA_REDUCTION_Complement, ReductionType::COMPLEMENT, OR(a, b), OR(a, b), false);
	ExpectRule(L"De Morgan OR", BA_REDUCTION_DeMorgans, ReductionType::DEMORGANS, NOT(OR(a, b, c)), AND(NOT(a), NOT(b), NOT(c)));
	ExpectRule(L"De Morgan AND", BA_REDUCTION_DeMorgans, ReductionType::DEMORGANS, NOT(AND(a, b, c)), OR(NOT(a), NOT(b), NOT(c)));
	ExpectRule(L"De Morgan no-op", BA_REDUCTION_DeMorgans, ReductionType::DEMORGANS, NOT(a), NOT(a), false);

	// Boolean algebra: absorption, distribution, and redundancy.
	ExpectRule(L"singular OR absorption", BA_REDUCTION_SingularAbsorption, ReductionType::SINGULAR_ABSORPTION, OR(a, AND(a, b)), a);
	ExpectRule(L"singular OR complement absorption", BA_REDUCTION_SingularAbsorption, ReductionType::SINGULAR_ABSORPTION, OR(NOT(a), AND(a, b)), OR(NOT(a), b));
	ExpectRule(L"singular AND absorption", BA_REDUCTION_SingularAbsorption, ReductionType::SINGULAR_ABSORPTION, AND(a, OR(a, b)), a);
	ExpectRule(L"singular AND complement absorption", BA_REDUCTION_SingularAbsorption, ReductionType::SINGULAR_ABSORPTION, AND(NOT(a), OR(a, b)), AND(NOT(a), b));
	ExpectRule(L"singular absorption no-op", BA_REDUCTION_SingularAbsorption, ReductionType::SINGULAR_ABSORPTION, OR(a, AND(b, c)), OR(a, AND(b, c)), false);
	ExpectRule(L"group OR absorption", BA_REDUCTION_GroupAbsorption, ReductionType::GROUP_ABSORPTION, OR(AND(a, b), AND(a, b, c), AND(a, b, d)), AND(a, b));
	ExpectRule(L"group AND absorption", BA_REDUCTION_GroupAbsorption, ReductionType::GROUP_ABSORPTION, AND(OR(a, b), OR(a, b, c), OR(a, b, d)), OR(a, b));
	ExpectRule(L"group OR absorption keeps one duplicate", BA_REDUCTION_GroupAbsorption, ReductionType::GROUP_ABSORPTION, OR(AND(a, b), AND(b, a), c), OR(AND(a, b), c));
	ExpectRule(L"group AND absorption keeps one duplicate", BA_REDUCTION_GroupAbsorption, ReductionType::GROUP_ABSORPTION, AND(OR(a, b), OR(b, a), c), AND(OR(a, b), c));
	ExpectRule(L"group absorption no-op", BA_REDUCTION_GroupAbsorption, ReductionType::GROUP_ABSORPTION, OR(AND(a, b), AND(a, c)), OR(AND(a, b), AND(a, c)), false);
	ExpectRule(
		L"predistributive OR absorption",
		BA_REDUCTION_PredistributiveAbsorption,
		ReductionType::PREDISTRIBUTIVE_ABSORPTION,
		OR(AND(a, b, c, d), AND(NOT(a), e), AND(NOT(b), e), AND(NOT(c), e), AND(NOT(d), e)),
		OR(AND(a, b, c, d), e));
	ExpectRule(
		L"predistributive AND absorption",
		BA_REDUCTION_PredistributiveAbsorption,
		ReductionType::PREDISTRIBUTIVE_ABSORPTION,
		AND(OR(a, b, c, d), OR(NOT(a), e), OR(NOT(b), e), OR(NOT(c), e), OR(NOT(d), e)),
		AND(OR(a, b, c, d), e));
	ExpectRule(L"predistributive absorption no-op", BA_REDUCTION_PredistributiveAbsorption, ReductionType::PREDISTRIBUTIVE_ABSORPTION, OR(AND(a, b), AND(NOT(a), c)), OR(AND(a, b), AND(NOT(a), c)), false);
	ExpectRule(L"predistributive joint residuals no-op", BA_REDUCTION_PredistributiveAbsorption, ReductionType::PREDISTRIBUTIVE_ABSORPTION, OR(AND(a, b, d), AND(NOT(a), NOT(b), c), AND(NOT(d), c)), OR(AND(a, b, d), AND(NOT(a), NOT(b), c), AND(NOT(d), c)), false);
	ExpectRule(L"predistributive common residual no-op", BA_REDUCTION_PredistributiveAbsorption, ReductionType::PREDISTRIBUTIVE_ABSORPTION, OR(AND(a, b, c), AND(NOT(a), NOT(b), d), AND(NOT(a), NOT(c), d)), OR(AND(a, b, c), AND(NOT(a), NOT(b), d), AND(NOT(a), NOT(c), d)), false);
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
			BA_REDUCTION_PredistributiveAbsorption,
			ReductionType::PREDISTRIBUTIVE_ABSORPTION,
			OR(inputTerms),
			OR(absorber, e));
	}
	ExpectRule(L"distribution", BA_REDUCTION_DistributeAnds, ReductionType::DISTRIBUTE_ANDS, AND(a, OR(b, c)), OR(AND(b, a), AND(c, a)));
	ExpectRule(L"distribution no-op", BA_REDUCTION_DistributeAnds, ReductionType::DISTRIBUTE_ANDS, OR(a, AND(b, c)), OR(a, AND(b, c)), false);
	ExpectRule(L"two-term OR redundancy", BA_REDUCTION_Redundancy, ReductionType::REDUNDANCY, OR(AND(a, b), AND(a, NOT(b))), a);
	ExpectRule(L"two-term AND redundancy", BA_REDUCTION_Redundancy, ReductionType::REDUNDANCY, AND(OR(a, b), OR(a, NOT(b))), a);
	ExpectRule(L"outside OR redundancy", BA_REDUCTION_Redundancy, ReductionType::REDUNDANCY, OR(AND(a, b), AND(a, NOT(c)), AND(b, c)), OR(AND(a, NOT(c)), AND(b, c)));
	ExpectRule(L"outside AND redundancy", BA_REDUCTION_Redundancy, ReductionType::REDUNDANCY, AND(OR(a, b), OR(NOT(a), c), OR(b, c)), AND(OR(NOT(a), c), OR(a, b)));
	ExpectRule(L"redundancy no-op", BA_REDUCTION_Redundancy, ReductionType::REDUNDANCY, OR(AND(a, b), AND(a, c)), OR(AND(a, b), AND(a, c)), false);
	{
		Node unchanged = a;
		if (BA_REDUCTION_AttemptNegation(unchanged) || unchanged != a)
		{
			Fail(L"attempt-negation no-op", L"unexpectedly changed an atomic proposition");
		}
	}	{
		Node reducible = OR(AND(a, b), AND(a, NOT(b)));
		if (!BA_REDUCTION_AttemptNegation(reducible) || reducible != a)
		{
			Fail(L"attempt-negation reduction", L"did not select the smaller equivalent expression");
		}
	}

	// A rule that is left with a single term becomes that term, and must not
	// go on to treat the term's own operands or parameters as operands of itself.
	{
		const Node nested = AND(a, AND(a, b));
		const Node pair = AND(AND(a, b), AND(a, b, c));
		ExpectRule(L"singular OR absorption stops at a shortened term", BA_REDUCTION_SingularAbsorption, ReductionType::SINGULAR_ABSORPTION, OR(a, AND(NOT(a), OR(c, a))), OR(a, OR(c, a)));
		ExpectRule(L"singular AND absorption stops at a shortened term", BA_REDUCTION_SingularAbsorption, ReductionType::SINGULAR_ABSORPTION, AND(a, OR(NOT(a), AND(c, a))), AND(a, AND(c, a)));
		ExpectRule(L"singular absorption stops at the last term", BA_REDUCTION_SingularAbsorption, ReductionType::SINGULAR_ABSORPTION, OR(nested, AND(nested, c)), nested);
		ExpectRule(L"group absorption stops at the last term", BA_REDUCTION_GroupAbsorption, ReductionType::GROUP_ABSORPTION, OR(pair, AND(AND(a, b), AND(a, b, c), d)), pair);
		ExpectRule(L"OR identity stops at the last term", BA_REDUCTION_Identity, ReductionType::IDENTITY, OR(falsity, AND(a, falsity)), AND(a, falsity));
		ExpectRule(L"AND identity stops at the last term", BA_REDUCTION_Identity, ReductionType::IDENTITY, AND(truth, OR(a, truth)), OR(a, truth));
		ExpectRule(L"idempotence keeps repeated parameters", BA_REDUCTION_Idempotent, ReductionType::IDEMPOTENT, OR(p(x, y, x), p(x, y, x)), p(x, y, x));
	}

	// Quantifier movement and Boolean interaction.
	ExpectRule(L"universal independence", QUANT_REDUCTION_Independence, ReductionType::QUANTIFIER_INDEPENDENCE, FOR_ALL(x, p(y)), p(y));
	ExpectRule(L"existential independence", QUANT_REDUCTION_Independence, ReductionType::QUANTIFIER_INDEPENDENCE, FOR_SOME(x, p(y)), p(y));
	ExpectRule(L"independence no-op", QUANT_REDUCTION_Independence, ReductionType::QUANTIFIER_INDEPENDENCE, FOR_ALL(x, p(x)), FOR_ALL(x, p(x)), false);
	ExpectRule(L"negated universal", BA_REDUCTION_NegationOfQuantifier, ReductionType::NEGATION_OF_QUANTIFIER, NOT(FOR_ALL(x, p(x))), FOR_SOME(x, NOT(p(x))));
	ExpectRule(L"negated existential", BA_REDUCTION_NegationOfQuantifier, ReductionType::NEGATION_OF_QUANTIFIER, NOT(FOR_SOME(x, p(x))), FOR_ALL(x, NOT(p(x))));
	ExpectRule(L"quantifier negation no-op", BA_REDUCTION_NegationOfQuantifier, ReductionType::NEGATION_OF_QUANTIFIER, NOT(p(x)), NOT(p(x)), false);
	ExpectRule(L"compound universal OR", BA_REDUCTION_CompoundQuantifiers, ReductionType::COMPOUND_QUANTIFIERS, OR(FOR_ALL(x, p(x)), q(y)), FOR_ALL(x, OR(p(x), q(y))));
	ExpectRule(L"compound existential AND", BA_REDUCTION_CompoundQuantifiers, ReductionType::COMPOUND_QUANTIFIERS, AND(FOR_SOME(x, p(x)), q(y)), FOR_SOME(x, AND(p(x), q(y))));
	ExpectRule(L"compound quantifier no-op", BA_REDUCTION_CompoundQuantifiers, ReductionType::COMPOUND_QUANTIFIERS, OR(a, b), OR(a, b), false);
	ExpectRule(L"universal quantified idempotence", QUANT_REDUCTION_Idempotent, ReductionType::QUANT_IDEMPOTENT, FOR_ALL(x, AND(p(x), p(y))), FOR_ALL(x, p(x)));
	ExpectRule(L"existential quantified idempotence", QUANT_REDUCTION_Idempotent, ReductionType::QUANT_IDEMPOTENT, FOR_SOME(x, OR(p(x), p(y))), FOR_SOME(x, p(x)));
	ExpectRule(L"quantified idempotence no-op", QUANT_REDUCTION_Idempotent, ReductionType::QUANT_IDEMPOTENT, FOR_ALL(x, OR(p(x), p(y))), FOR_ALL(x, OR(p(x), p(y))), false);
	ExpectRule(L"universal quantified complement", QUANT_REDUCTION_Complement, ReductionType::QUANT_COMPLEMENT, FOR_ALL(x, AND(p(x), NOT(p(y)))), FOR_ALL(x, falsity));
	ExpectRule(L"existential quantified complement", QUANT_REDUCTION_Complement, ReductionType::QUANT_COMPLEMENT, FOR_SOME(x, OR(p(x), NOT(p(y)))), FOR_SOME(x, truth));
	ExpectRule(L"quantified complement no-op", QUANT_REDUCTION_Complement, ReductionType::QUANT_COMPLEMENT, FOR_ALL(x, OR(p(x), NOT(p(y)))), FOR_ALL(x, OR(p(x), NOT(p(y)))), false);
	ExpectRule(L"universal quantified absorption", QUANT_REDUCTION_Absorption, ReductionType::QUANT_ABSORPTION, FOR_ALL(x, OR(p(x), p(y))), FOR_ALL(x, p(y)));
	ExpectRule(L"existential quantified absorption", QUANT_REDUCTION_Absorption, ReductionType::QUANT_ABSORPTION, FOR_SOME(x, AND(p(x), p(y))), FOR_SOME(x, p(y)));
	ExpectRule(L"quantified absorption no-op", QUANT_REDUCTION_Absorption, ReductionType::QUANT_ABSORPTION, FOR_ALL(x, AND(p(x), p(y))), FOR_ALL(x, AND(p(x), p(y))), false);
	ExpectRule(L"universal quantified annulment", QUANT_REDUCTION_Annulment, ReductionType::QUANT_ANNULMENT, FOR_ALL(x, AND(p(x), NOT(p(y)))), FOR_ALL(x, falsity));
	ExpectRule(L"existential quantified annulment", QUANT_REDUCTION_Annulment, ReductionType::QUANT_ANNULMENT, FOR_SOME(x, OR(p(x), NOT(p(y)))), FOR_SOME(x, truth));
	{
		Node quantified = FOR_ALL(x, AND(p(x), NOT(p(y))));
		std::wostringstream output;
		std::wstreambuf* previous_output = std::wcout.rdbuf(output.rdbuf());
		const ReductionInfo info = QUANT_REDUCTION_Annulment(quantified);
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

	// Logical definitions.
	ExpectRule(L"implication definition", DEF_LogicalImplication, ReductionType::DEF_LOGICAL_IMPLICATION, IMPLIES(a, b), OR(NOT(a), b));
	ExpectRule(L"implication definition no-op", DEF_LogicalImplication, ReductionType::DEF_LOGICAL_IMPLICATION, OR(a, b), OR(a, b), false);
	ExpectRule(L"equivalence definition", DEF_LogicalEquivalence, ReductionType::DEF_LOGICAL_EQUIVALENCE, DOUBLE_IMPLIES(a, b), AND(IMPLIES(a, b), IMPLIES(b, a)));
	ExpectRule(L"equivalence definition no-op", DEF_LogicalEquivalence, ReductionType::DEF_LOGICAL_EQUIVALENCE, OR(a, b), OR(a, b), false);

	return failures == 0 ? 0 : 1;
}
