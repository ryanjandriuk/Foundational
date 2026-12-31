// Theorems numbered P18 to P44 are from Pelletier, "Seventy-Five Problems for
// Testing Automatic Theorem Provers" (1986).
#include "Foundational/Foundational.h"
#include <iostream>

using namespace Foundational;

namespace
{
	int failures = 0;

	void Fail(const char* description, const char* reason)
	{
		std::cerr << description << ": " << reason << '\n';
		++failures;
	}

	void ExpectProved(const char* description, const Node& theorem)
	{
		Node statement = theorem;
		statement.Reduce();
		if (statement != Truth) Fail(description, "not proved");

		Node negation = NOT(theorem);
		negation.Reduce({ ReductionTraceMode::None });
		if (negation != Falsity) Fail(description, "negation not refuted");
	}

	void ExpectNotDecided(const char* description, const Node& input)
	{
		Node statement = input;
		statement.Reduce({ ReductionTraceMode::None });
		if (statement == Truth) Fail(description, "wrongly proved");
		if (statement == Falsity) Fail(description, "wrongly refuted");
	}
}

int main()
{
	Object x('x'), y('y'), z('z'), w('w');
	Proposition p('p');
	Predicate P('P'), Q('Q'), R('R'), S('S'), F('F'), G('G'), H('H'), J('J');

	ExpectProved("excluded middle", OR(FOR_SOME(x, NOT(P(x))), FOR_ALL(y, P(y))));
	ExpectProved("quantifier exchange", IMPLIES(FOR_SOME(x, FOR_ALL(y, R(x, y))), FOR_ALL(y, FOR_SOME(x, R(x, y)))));
	ExpectProved("universal over AND", IFF(FOR_ALL(x, AND(P(x), Q(x))), AND(FOR_ALL(x, P(x)), FOR_ALL(x, Q(x)))));
	ExpectProved("existential over OR", IFF(FOR_SOME(x, OR(P(x), Q(x))), OR(FOR_SOME(x, P(x)), FOR_SOME(x, Q(x)))));

	ExpectProved("P18", FOR_SOME(y, FOR_ALL(x, IMPLIES(F(y), F(x)))));
	ExpectProved("P19", FOR_SOME(x, FOR_ALL(y, FOR_ALL(z, IMPLIES(IMPLIES(P(y), Q(z)), IMPLIES(P(x), Q(x)))))));
	ExpectProved("P20", IMPLIES(
		FOR_ALL(x, FOR_ALL(y, FOR_SOME(z, FOR_ALL(w, IMPLIES(AND(P(x), Q(y)), AND(R(z), S(w))))))),
		IMPLIES(FOR_SOME(x, FOR_SOME(y, AND(P(x), Q(y)))), FOR_SOME(z, R(z)))));
	ExpectProved("P21", IMPLIES(
		AND(FOR_SOME(x, IMPLIES(p, F(x))), FOR_SOME(x, IMPLIES(F(x), p))),
		FOR_SOME(x, IFF(p, F(x)))));
	ExpectProved("P22", IMPLIES(FOR_ALL(x, IFF(p, F(x))), IFF(p, FOR_ALL(x, F(x)))));
	ExpectProved("P23", IFF(FOR_ALL(x, OR(p, F(x))), OR(p, FOR_ALL(x, F(x)))));
	ExpectProved("P24", IMPLIES(
		AND(
			NOT(FOR_SOME(x, AND(S(x), Q(x)))),
			FOR_ALL(x, IMPLIES(P(x), OR(Q(x), R(x)))),
			IMPLIES(NOT(FOR_SOME(x, P(x))), FOR_SOME(x, Q(x))),
			FOR_ALL(x, IMPLIES(OR(Q(x), R(x)), S(x)))),
		FOR_SOME(x, AND(P(x), R(x)))));
	ExpectProved("P25", IMPLIES(
		AND(
			FOR_SOME(x, P(x)),
			FOR_ALL(x, IMPLIES(F(x), AND(NOT(G(x)), R(x)))),
			FOR_ALL(x, IMPLIES(P(x), AND(G(x), F(x)))),
			OR(FOR_ALL(x, IMPLIES(P(x), Q(x))), FOR_SOME(x, AND(P(x), R(x))))),
		FOR_SOME(x, AND(Q(x), P(x)))));
	ExpectProved("P30", IMPLIES(
		AND(
			FOR_ALL(x, IMPLIES(OR(F(x), G(x)), NOT(H(x)))),
			FOR_ALL(x, IMPLIES(IMPLIES(G(x), NOT(J(x))), AND(F(x), H(x))))),
		FOR_ALL(x, J(x))));
	ExpectProved("P31", IMPLIES(
		AND(
			NOT(FOR_SOME(x, AND(F(x), OR(G(x), H(x))))),
			FOR_SOME(x, AND(J(x), F(x))),
			FOR_ALL(x, IMPLIES(NOT(H(x)), R(x)))),
		FOR_SOME(x, AND(J(x), R(x)))));
	ExpectProved("P32", IMPLIES(
		AND(
			FOR_ALL(x, IMPLIES(AND(F(x), OR(G(x), H(x))), J(x))),
			FOR_ALL(x, IMPLIES(AND(J(x), H(x)), Q(x))),
			FOR_ALL(x, IMPLIES(R(x), H(x)))),
		FOR_ALL(x, IMPLIES(AND(F(x), R(x)), Q(x)))));
	ExpectProved("P35", FOR_SOME(x, FOR_SOME(y, IMPLIES(P(x, y), FOR_ALL(z, FOR_ALL(w, P(z, w)))))));
	ExpectProved("P39", NOT(FOR_SOME(x, FOR_ALL(y, IFF(F(y, x), NOT(F(y, y)))))));
	ExpectProved("P40", IMPLIES(
		FOR_SOME(y, FOR_ALL(x, IFF(F(x, y), F(x, x)))),
		NOT(FOR_ALL(x, FOR_SOME(y, FOR_ALL(z, IFF(F(z, y), NOT(F(z, x)))))))));
	ExpectProved("P41", IMPLIES(
		FOR_ALL(z, FOR_SOME(y, FOR_ALL(x, IFF(F(x, y), AND(F(x, z), NOT(F(x, x))))))),
		NOT(FOR_SOME(z, FOR_ALL(x, F(x, z))))));
	ExpectProved("P42", NOT(FOR_SOME(y, FOR_ALL(x, IFF(F(x, y), NOT(FOR_SOME(z, AND(F(x, z), F(z, x)))))))));
	ExpectProved("P44", IMPLIES(
		AND(
			FOR_ALL(x, IMPLIES(F(x), AND(
				FOR_SOME(y, AND(G(y), H(x, y))),
				FOR_SOME(y, AND(G(y), NOT(H(x, y))))))),
			FOR_SOME(x, AND(J(x), FOR_ALL(y, IMPLIES(G(y), H(x, y)))))),
		FOR_SOME(x, AND(J(x), NOT(F(x))))));

	ExpectNotDecided("invalid quantifier exchange", IMPLIES(FOR_ALL(y, FOR_SOME(x, R(x, y))), FOR_SOME(x, FOR_ALL(y, R(x, y)))));
	ExpectNotDecided("existential over AND", IMPLIES(AND(FOR_SOME(x, P(x)), FOR_SOME(x, Q(x))), FOR_SOME(x, AND(P(x), Q(x)))));
	ExpectNotDecided("an order that only infinite models satisfy", AND(
		FOR_ALL(x, FOR_SOME(y, R(x, y))),
		FOR_ALL(x, NOT(R(x, x))),
		IS_TRANSITIVE(R)));

	{
		Node statement = FOR_SOME(x, FOR_ALL(y, IMPLIES(P(x), P(y))));
		statement.Reduce({ ReductionTraceMode::None, false });
		if (statement == Truth) Fail("proof search option", "searched although it was turned off");
	}
	{
		Node drinker = FOR_SOME(x, FOR_ALL(y, IMPLIES(P(x), P(y))));
		const std::wstring trace = drinker.Reduce().ToString();
		if (trace.find(L"Proof by Contradiction") == std::wstring::npos
			|| trace.find(L"\xac" L"P(y_1(any_1)) and P(y_1(any_1))") == std::wstring::npos)
		{
			std::wcerr << trace << L'\n';
			Fail("trace", "does not show the contradiction");
		}
	}

	return failures == 0 ? 0 : 1;
}
