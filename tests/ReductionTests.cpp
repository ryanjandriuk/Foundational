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
	Object x('x'), y('y');
	PropositionalFunction p('P');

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
	ExpectReduction(L"De Morgan OR", NOT(OR(a, b)), AND(NOT(a), NOT(b)));
	ExpectReduction(L"De Morgan AND", NOT(AND(a, b)), OR(NOT(a), NOT(b)));
	ExpectReduction(L"logical implication", IMPLIES(a, b), OR(NOT(a), b));
	ExpectReduction(L"quantifier negation", NOT(FOR_ALL(x, p(x))), FOR_SOME(x, NOT(p(x))));
	ExpectReduction(L"quantifier independence", FOR_ALL(x, p(y)), p(y));

	return failures == 0 ? 0 : 1;
}