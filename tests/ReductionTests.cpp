#include "Foundational/Foundational.h"
#include <iostream>

using namespace Foundational;

namespace
{
	int failures = 0;

	void ExpectReduction(const wchar_t* description, Node input, const Node& expected)
	{
		Node actual = input;
		actual.Reduce();
		if (actual != expected)
		{
			std::wcerr << description << L"\nExpected: " << expected
				<< L"\nActual:   " << actual << L"\n";
			++failures;
		}

		Node untraced = input;
		const ReductionInfo untraced_info = untraced.Reduce({ ReductionTraceMode::None });
		if (untraced != expected)
		{
			std::wcerr << description << L" (untraced)\nExpected: " << expected
				<< L"\nActual:   " << untraced << L"\n";
			++failures;
		}
		if (!untraced_info.substeps.empty() || !untraced_info.info.empty()
			|| !untraced_info.ToString().empty())
		{
			std::wcerr << description << L": untraced reduction retained trace data\n";
			++failures;
		}
	}
}

int main()
{
	Proposition a('a'), b('b'), c('c'), d('d'), e('e');
	Proposition truth(true), falsity(false);
	Object x('x'), y('y'), z('z'), o('o');
	PropositionalFunction p('P'), q('Q'), r('R'), s('S');

	ExpectReduction(L"double negation", NOT(NOT(b)), b);
	ExpectReduction(L"AND associativity", AND(AND(a, b, c), e, d), AND(a, b, c, d, e));
	ExpectReduction(L"OR associativity", OR(OR(a, b, c), e, d), OR(a, b, c, d, e));
	ExpectReduction(L"AND identity", AND(truth, a), a);
	ExpectReduction(L"OR identity", OR(falsity, a), a);
	ExpectReduction(L"OR annulment", OR(truth, b), truth);
	ExpectReduction(L"AND annulment", AND(falsity, b), falsity);
	ExpectReduction(L"AND idempotence", AND(a, a, b, b), AND(a, b));
	ExpectReduction(L"OR idempotence", OR(a, a, b, b), OR(a, b));
	ExpectReduction(L"AND idempotence keeps repeated parameters", AND(p(x, y, y), p(x, y, y)), p(x, y, y));
	ExpectReduction(L"OR idempotence keeps repeated parameters", OR(p(x, y, x), p(x, y, x)), p(x, y, x));
	ExpectReduction(L"OR complement", OR(a, NOT(a)), truth);
	ExpectReduction(L"AND complement", AND(a, NOT(a)), falsity);
	ExpectReduction(L"OR absorption", OR(a, AND(a, b)), a);
	ExpectReduction(L"AND absorption", AND(a, OR(a, b)), a);
	ExpectReduction(L"OR group absorption", OR(AND(a, b), AND(a, b, c)), AND(a, b));
	ExpectReduction(L"OR redundancy after singleton cleanup", OR(AND(a, b), AND(a, NOT(b)), AND(NOT(a), b)), OR(a, b));
	ExpectReduction(L"De Morgan OR", NOT(OR(a, b)), AND(NOT(a), NOT(b)));
	ExpectReduction(L"De Morgan AND", NOT(AND(a, b)), OR(NOT(a), NOT(b)));
	ExpectReduction(L"logical implication", IMPLIES(a, b), OR(NOT(a), b));
	ExpectReduction(L"quantifier negation", NOT(FOR_ALL(x, p(x))), FOR_SOME(x, NOT(p(x))));
	ExpectReduction(L"quantifier independence", FOR_ALL(x, p(y)), p(y));
	ExpectReduction(L"universal quantified idempotence", FOR_ALL(x, AND(p(x), p(y))), FOR_ALL(x, p(x)));
	ExpectReduction(L"existential quantified idempotence", FOR_SOME(x, OR(p(x), p(y))), FOR_SOME(x, p(x)));
	ExpectReduction(L"nested universal quantified idempotence", FOR_ALL(x, FOR_ALL(y, AND(p(x, y), p(y, y)))), FOR_ALL(x, FOR_ALL(y, p(x, y))));
	ExpectReduction(L"nested universal quantified idempotence with free object", FOR_ALL(x, FOR_ALL(z, AND(p(x, z), p(y, z)))), FOR_ALL(x, FOR_ALL(z, p(x, z))));
	ExpectReduction(L"nested universal quantified idempotence from inner quantifier", FOR_ALL(z, FOR_ALL(x, AND(p(x, z), p(y, z)))), FOR_ALL(z, FOR_ALL(x, p(x, z))));
	ExpectReduction(L"quantified idempotence within conjunction", FOR_ALL(x, FOR_ALL(y, AND(p(x, y), p(o, y), q(x, y)))), FOR_ALL(x, FOR_ALL(y, AND(p(x, y), q(x, y)))));
	ExpectReduction(L"no quantified idempotence across disjunction", FOR_ALL(x, FOR_ALL(y, OR(AND(p(x, y), p(o, y)), q(x, y)))), FOR_ALL(x, FOR_ALL(y, OR(AND(p(x, y), p(o, y)), q(x, y)))));
	ExpectReduction(L"quantified idempotence with unrelated conjunct", FOR_ALL(x, AND(p(x), p(o), q(x))), FOR_ALL(x, AND(p(x), q(x))));
	ExpectReduction(L"no quantified idempotence under disjunction", FOR_ALL(x, OR(AND(p(x), p(o)), q(x))), FOR_ALL(x, OR(AND(p(x), p(o)), q(x))));
	ExpectReduction(L"quantified idempotence through existential", FOR_ALL(x, FOR_SOME(y, AND(p(x), p(o), q(y)))), FOR_ALL(x, FOR_SOME(y, AND(p(x), q(y)))));
	ExpectReduction(L"mixed quantifiers block quantified idempotence", FOR_ALL(x, FOR_SOME(y, AND(p(x, y), p(o, y), q(x, y)))), FOR_ALL(x, FOR_SOME(y, AND(p(x, y), p(o, y), q(x, y)))));
	ExpectReduction(L"quantified absorption keeps independent terms", FOR_ALL(x, FOR_ALL(z, OR(p(x), p(y), q(z)))), FOR_ALL(z, OR(p(y), q(z))));
	ExpectReduction(L"no universal quantified absorption beside dependent terms", FOR_ALL(x, OR(p(x), p(y), q(x))), FOR_ALL(x, OR(p(x), p(y), q(x))));
	ExpectReduction(L"no existential quantified absorption beside dependent terms", FOR_SOME(x, AND(p(x), p(y), q(x))), FOR_SOME(x, AND(p(x), p(y), q(x))));
	ExpectReduction(L"no quantified absorption across an existential", FOR_ALL(x, FOR_SOME(y, FOR_ALL(z, OR(s(y, z), r(x, z), r(z, z))))), FOR_ALL(x, FOR_SOME(y, FOR_ALL(z, OR(s(y, z), r(x, z), r(z, z))))));
	ExpectReduction(L"no nested quantified idempotence across an existential", FOR_ALL(x, FOR_SOME(y, FOR_ALL(z, OR(s(y, z), AND(r(x, z), r(z, z)))))), FOR_ALL(x, FOR_SOME(y, FOR_ALL(z, OR(s(y, z), AND(r(x, z), r(z, z)))))));
	ExpectReduction(L"no nested quantified idempotence beside a dependent existential", FOR_ALL(x, FOR_SOME(y, FOR_ALL(z, OR(AND(r(z, x), r(z, o)), s(z, y))))), FOR_ALL(x, FOR_SOME(y, FOR_ALL(z, OR(AND(r(z, x), r(z, o)), s(z, y))))));
	ExpectReduction(L"no quantified idempotence through a shadowed object", FOR_SOME(x, FOR_ALL(x, OR(p(x), p(y), q(x)))), FOR_SOME(x, FOR_ALL(x, OR(p(x), p(y), q(x)))));
	ExpectReduction(L"innermost binding decides an object's quantifier type", FOR_SOME(z, FOR_SOME(y, FOR_ALL(y, OR(r(y, y), r(y, z))))), FOR_SOME(z, FOR_SOME(y, FOR_ALL(y, OR(r(y, y), r(y, z))))));
	ExpectReduction(L"group absorption after complement removal", NOT(OR(AND(a, b, c), AND(a, b), NOT(c))), OR(AND(NOT(a), c), AND(NOT(b), c)));
	ExpectReduction(L"empty OR", Node(NodeType::BooleanOr, {}), falsity);
	ExpectReduction(L"empty AND", Node(NodeType::BooleanAnd, {}), truth);
	ExpectReduction(L"negated empty OR", NOT(Node(NodeType::BooleanOr, {})), truth);
	ExpectReduction(L"empty OR as an operand", OR(a, Node(NodeType::BooleanOr, {})), a);

	return failures == 0 ? 0 : 1;
}