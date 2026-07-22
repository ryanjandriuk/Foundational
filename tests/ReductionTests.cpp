#include "Foundational/Foundational.h"
#include <iostream>

using namespace Winston::Math::Foundational;

namespace
{
	int failures = 0;

	void ExpectReduction(const wchar_t* description, Node input, const Node& expected)
	{
		Node actual = input.Copy();
		actual.Reduce();
		if (actual != expected)
		{
			std::wcerr << description << L"\nExpected: " << expected
				<< L"\nActual:   " << actual << L"\n";
			++failures;
		}
	}
}

int main()
{
	Proposition a('a'), b('b'), c('c'), d('d'), e('e');
	Proposition truth(true), falsity(false);
	Object x('x'), y('y'), z('z'), o('o');
	PropositionalFunction p('P'), q('Q');

	ExpectReduction(L"double negation", NOT(NOT(b)), b);
	ExpectReduction(L"AND associativity", AND(AND(a, b, c), e, d), AND(a, b, c, d, e));
	ExpectReduction(L"OR associativity", OR(OR(a, b, c), e, d), OR(a, b, c, d, e));
	ExpectReduction(L"AND identity", AND(truth, a), a);
	ExpectReduction(L"OR identity", OR(falsity, a), a);
	ExpectReduction(L"OR annulment", OR(truth, b), truth);
	ExpectReduction(L"AND annulment", AND(falsity, b), falsity);
	ExpectReduction(L"AND idempotence", AND(a, a, b, b), AND(a, b));
	ExpectReduction(L"OR idempotence", OR(a, a, b, b), OR(a, b));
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

	return failures == 0 ? 0 : 1;
}