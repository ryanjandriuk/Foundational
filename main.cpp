
#include "Foundational/Foundational.h"
#include "Foundational/SetTheory.h"
#include <iostream>
#include <chrono>
using namespace Winston::Math::Foundational;

unsigned long long GetTime()
{
	return std::chrono::duration_cast<std::chrono::microseconds>(
		std::chrono::system_clock::now().time_since_epoch()).count();
}

void TEST(const Node& x)
{
	std::wcout << ":: " << x << '\n';
	Node cpy__x = x.Copy(); 
	ReductionInfo info = cpy__x.Reduce();
	std::wcout << info.ToString() << '\n';
	std::wcout << "-> " << cpy__x << "\n\n";
}

void TEST(const Node& to_reduce, const Node& expected)
{
	std::wcout << ":: " << to_reduce << '\n';
	Node cpy__to_reduce = to_reduce.Copy();
	ReductionInfo info = cpy__to_reduce.Reduce();
	std::wcout << info.ToString() << '\n';
	if (cpy__to_reduce != expected)
	{
		std::wcout << "-> " << cpy__to_reduce << "\n";
		std::wcout << "ERROR: Expected: " << expected << '\n' << '\n';
		RY_DEBUGBREAK();
		return;
	}
	std::wcout << "-> " << cpy__to_reduce << "\n\n";
}

void LTEST(Node to_reduce)
{
	std::wcout << ":: " << to_reduce << '\n';
	to_reduce.LogReduce();
	std::wcout << "-> " << to_reduce << "\n\n";
}

void LTEST(Node to_reduce, const Node& expected)
{
	std::wcout << ":: " << to_reduce << '\n';
	to_reduce.LogReduce();
	if (to_reduce != expected)
	{
		std::wcout << "-> " << to_reduce << "\n";
		std::wcout << "ERROR: Expected: " << expected << '\n' << '\n';
		RY_DEBUGBREAK();
		return;
	}
	std::wcout << "-> " << to_reduce << "\n\n";
}
void TestCases0()
{
	Proposition a('a');
	Proposition b('b');
	Proposition c('c');
	Proposition d('d');
	Proposition e('e');
	Proposition f('f');
	Proposition g('g');

	Proposition F(false);
	Proposition T(true);


	std::wcout << "\nDouble Negation:\n";
	TEST(NOT(NOT(b)), b);

	std::wcout << "\nGather Associativity:\n";
	TEST(AND(AND(a, b, c), e, d), AND(a, b, c, d, e));
	TEST(OR(OR(a, b, c), e, d), OR(a, b, c, d, e));

	std::wcout << "\nIdentities:\n";
	TEST(AND(T, a), a);
	TEST(OR(F, a), a);
	TEST(AND(a, T), a);
	TEST(OR(a, F), a);

	std::wcout << "\nAnnulment:\n";
	TEST(OR(T, b), T);
	TEST(AND(F, b), F);

	std::wcout << "\nIdempotent:\n";
	TEST(AND(a, a, b, b), AND(a, b));
	TEST(OR(a, a, b, b), OR(a, b));

	std::wcout << "\nComplement:\n";
	TEST(OR(a, NOT(a)), T);
	TEST(AND(a, NOT(a)), F);

	std::wcout << "\nSingular Absorption:\n";
	TEST(OR(a, AND(a, b)), a);
	TEST(OR(NOT(a), AND(a, b)), OR(NOT(a), b));
	TEST(AND(a, OR(a, b)), a);
	TEST(AND(NOT(a), OR(a, b)), AND(NOT(a), b));

	std::wcout << "\nGroup Absorption:\n";
	TEST(OR(AND(a, b), AND(a, b, c)), AND(a, b));
	TEST(OR(AND(a, b, d), AND(b, d), AND(a, c)), OR(AND(b, d), AND(a, c)));
	TEST(AND(OR(a, b), OR(a, b, c)), OR(a, b));

	std::wcout << "\nDeMorgans:\n";
	TEST(NOT(OR(a, b)), AND(NOT(a), NOT(b)));
	TEST(NOT(AND(a, b)), OR(NOT(a), NOT(b)));

	//std::wcout << "\nDistribute:\n";
	//TEST(AND(a, OR(c, b)), OR(AND(a, c), AND(a, b)));
	//TEST(AND(OR(a, b), OR(c, d)));

	std::wcout << "\nRedundancy:\n";
	TEST(
		OR(AND(a, b), AND(a, NOT(c)), AND(b, c)), 
		OR(AND(a, NOT(c)), AND(b, c)));

	TEST(
		OR(AND(a, b, d), AND(a, d, NOT(c)), AND(b, c)),
		OR(AND(a, d, NOT(c)), AND(b, c)));

	TEST(OR(AND(a, b), AND(a, NOT(b))), a);
	TEST(
		AND(OR(a, b), OR(NOT(a), c), OR(b, c)), 
		OR(AND(a, c), AND(!a, b)));
	TEST(AND(OR(a, b), OR(a, NOT(b))), a);

	std::wcout << "\nRandom tests:\n\n";
	TEST(NOT(IMPLIES(AND(IMPLIES(a, b), IMPLIES(b, c)), IMPLIES(a, c))));

	std::wcout << IMPLIES(AND(
		IMPLIES(a, b), IMPLIES(b, c), IMPLIES(c, d), IMPLIES(d, e), IMPLIES(e, f), IMPLIES(f, g), IMPLIES(g, a)),
		a
	) << "\n";

	TEST(IMPLIES(AND(
		IMPLIES(a, b), IMPLIES(b, c), IMPLIES(c, d), IMPLIES(d, e), IMPLIES(e, f), IMPLIES(f, g), IMPLIES(g, a)),
		a
	));
	TEST(AND(NOT(a), NOT(b), OR(a, b)));


	TEST(OR(AND(a, b), AND(a, NOT(b)), AND(NOT(a), b)), OR(a, b));
	TEST(NOT(OR(AND(NOT(a), b), AND(NOT(a), NOT(b)), NOT(b))), AND(a, b));
	TEST(OR(AND(b, OR(a, c)), AND(a, NOT(b)), AND(b, NOT(c)), c), OR(a, b, c));
	TEST(OR(AND(c, b, a), AND(c, b, NOT(a)), AND(c, NOT(b), a), AND(c, NOT(b), NOT(a))), c);
	TEST(OR(AND(a, b, c, d), AND(a, b, c, NOT(d))), AND(a, b, c));
	TEST(OR(AND(a, b), NOT(a), NOT(b)), T);
	TEST(OR(AND(a, b), AND(a, b, c), AND(NOT(a), c), AND(NOT(a), c, d), AND(a, d), AND(a, d, b)));
	TEST(a * b + a * b * c + !a * c + !a * c * d + a * d + a * d * b);
	TEST(OR(a * b, c, a), a + c);
	TEST(OR(AND(a, b, c, d), !a * e, !b * e, !d * e, !c * e), OR(AND(a, b, c, d), e));
	TEST(OR(a * b, !(a * b) * c), OR(a * b, c));
	TEST(OR(a * b, c * d, !c * !a, !d * !a, !c * !b, !d * !b), TRUE);
	TEST(AND(a + b, c + d, !c + !a, !d + !a, !c + !b, !d + !b), FALSE);

}

int main()
{
	_setmode(_fileno(stdout), _O_U8TEXT);

	Proposition A('A'), B('B'), C('C'), D('D');

	Object x('x');
	Object y('y');
	Object z('z');
	Object o('o');
	Object w('w');
	Object a('a');
	Object b('b');
	Object c('c');
	Object d('d');

	PropositionalFunction P('P');
	PropositionalFunction Q('Q');
	PropositionalFunction R('R');
	PropositionalFunction S('S');
	PropositionalFunction E('E');
	Predicate In(L"\x2208", InlineRelationToString);
	Predicate LessThan(L"<", InlineRelationToString);

	TestCases0();

	/*
	std::wcout << "Compound Quantifiers\n";
	TEST(
		OR(Q(z), Q(y), FOR_ALL(x, P(x))),
		FOR_ALL(x, OR(Q(z), Q(y), P(x))));

	TEST(
		OR(FOR_ALL(x, P(x)), Q(y), Q(z)),
		FOR_ALL(x, OR(Q(z), Q(y), P(x))));

	TEST(AND(Q(z), Q(y), FOR_ALL(x, P(x))),
		FOR_ALL(x, AND(Q(z), Q(y), P(x))));
	TEST(AND(FOR_ALL(x, P(x)), Q(y), Q(z)),
		FOR_ALL(x, AND(P(x), Q(y), Q(z))));

	std::wcout << "Quantified Idempotent\n";
	TEST(
		FOR_ALL(x, AND(P(x), P(y))), 
		FOR_ALL(x, P(x)));

	TEST(
		FOR_SOME(x, OR(P(x), P(y))),
		FOR_SOME(x, P(x)));

	TEST(
		FOR_ALL(x, FOR_ALL(y, AND(P(x, y), P(y, y)))), 
		FOR_ALL(x, FOR_ALL(y, P(x, y))));

	TEST(
		FOR_ALL(x, FOR_ALL(z, AND(P(x, z), P(y, z)))),
		FOR_ALL(x, FOR_ALL(z, P(x, z))));

	TEST(
		FOR_ALL(z, FOR_ALL(x, AND(P(x, z), P(y, z)))), 
		FOR_ALL(z, FOR_ALL(x, P(x, z))));

	TEST(
		FOR_ALL(x, FOR_ALL(y, AND(P(x, y), P(o, y), Q(x, y)))),
		FOR_ALL(x, FOR_ALL(y, AND(P(x, y), Q(x, y))))
	);

	TEST(
		FOR_ALL(x, FOR_ALL(y, OR(AND(P(x, y), P(o, y)), Q(x, y)))),
		FOR_ALL(x, FOR_ALL(y, OR(AND(P(x, y), P(o, y)), Q(x, y))))
	);

	TEST(
		FOR_ALL(x, AND(P(x), P(o), Q(x))),
		FOR_ALL(x, AND(P(x), Q(x)))
	);

	TEST(
		FOR_ALL(x, OR(AND(P(x), P(o)), Q(x))),
		FOR_ALL(x, OR(AND(P(x), P(o)), Q(x)))
	);

	TEST(
		FOR_ALL(x, FOR_SOME(y, AND(P(x), P(o), Q(y)))),
		FOR_ALL(x, FOR_SOME(y, AND(P(x), Q(y))))
	);

	TEST(
		FOR_ALL(x, FOR_SOME(y, AND(P(x, y), P(o, y), Q(x, y)))),
		FOR_ALL(x, FOR_SOME(y, AND(P(x, y), P(o, y), Q(x, y))))
	);

	TEST(FOR_ALL(x, IMPLIES(P(x), FOR_SOME(y, P(y)))), TRUE);
	TEST(FOR_SOME(x, IMPLIES(P(x), FOR_SOME(y, P(y)))), TRUE);

	TEST(
		IMPLIES(IS_REFLEXIVE(P), P(y, y)),
		Proposition(true)
	);

	TEST(
		FOR_ALL(z, FOR_ALL(x, AND(OR(P(x), Q(z)), OR(P(y), Q(z))))),
		FOR_ALL(z, FOR_ALL(x, OR(P(x), Q(z))))
	);

	TEST(
		FOR_ALL(z, FOR_SOME(x, OR(AND(P(x), Q(z)), AND(P(y), Q(z))))),
		FOR_ALL(z, FOR_SOME(x, AND(P(x), Q(z))))
	);

	TEST(
		FOR_ALL(x, OR(P(x), P(y))),
		P(y)
	);

	TEST(
		FOR_ALL(x, OR(Q(x) * P(x), Q(y) * P(y))),
		Q(y) * P(y)
	); 
	
	TEST(
		FOR_ALL(x, OR(Q(z) * P(x), Q(z) * P(y))),
		Q(z) * P(y)
	);

	TEST(
		FOR_ALL(x, OR(P(y), P(x))),
		P(y)
	);

	TEST(
		FOR_SOME(x, AND(P(x), P(y))),
		P(y)
	);

	TEST(
		FOR_SOME(x, AND(P(y), P(x))),
		P(y)
	);

	TEST(
		IMPLIES(AND(FOR_ALL(x, IMPLIES(P(x), Q(x))), P(y)), Q(y)),
		TRUE
	);

	TEST(
		IMPLIES(
			AND(
				FOR_ALL(x, IMPLIES(P(x), Q(x))), 
				FOR_ALL(x, IMPLIES(Q(x), S(x))), 
				P(y)), 
			S(y))
	);

	TEST(
		OR(FOR_SOME(x, FOR_SOME(y, !E(x, y))), FOR_ALL(x, FOR_ALL(y, E(x, y))))
	);

	TEST(
		OR(FOR_SOME(x, !P(x)), FOR_ALL(y, P(y)))
	);

	TEST(
		OR(FOR_ALL(x, !P(x)), FOR_SOME(y, P(y)))
	);

	TEST(
		AND(FOR_SOME(x, !P(x)), FOR_ALL(y, P(y)))
	);

	TEST(
		AND(FOR_ALL(x, !P(x)), FOR_SOME(y, P(y)))
	);

	TEST(
		FOR_ALL(x, FOR_SOME(y, OR(P(x), !P(y))))
	);

	TEST(
		IMPLIES(
			FOR_SOME(x, FOR_ALL(y, OR(P(x) * Q(y), R(x) * S(y)))),
			FOR_ALL(z, FOR_SOME(w, OR(P(w)* Q(z), R(w)* S(z))))
		)
	);

	TEST(
		IMPLIES(
			FOR_ALL(z, FOR_SOME(w, OR(P(w)* Q(z), R(w)* S(z)))),
			FOR_SOME(x, FOR_ALL(y, OR(P(x)* Q(y), R(x)* S(y))))
		)
	);

	TEST(
		FOR_ALL(x, FOR_SOME(y, FOR_ALL(z, OR(AND(P(x, z), P(z, z)), Q(y, x))))),
		FOR_ALL(x, FOR_SOME(y, FOR_ALL(z, OR(AND(P(x, z), P(z, z)), Q(y, x)))))
	);

	TEST(
		FOR_ALL(x, FOR_SOME(y, FOR_ALL(z, OR(AND(P(z, x), P(x, x)), Q(y, x)))))
	);

	/*TEST(
		FOR_ALL(x, FOR_ALL(y, In(x, y)))
	);

	TEST(
		IS_TRANSITIVE(LessThan)
	);

	TEST(
		IMPLIES(
			FOR_ALL(z, FOR_SOME(w, OR(P(w)* Q(z), R(w)* S(z)))),
			FOR_SOME(x, FOR_ALL(y, OR(P(x)* Q(y), R(x)* S(y))))
		)
	);*/


	/*TEST(
		IMPLIES(LessThan(y, z),
			IMPLIES(AND(LessThan(x, y), IS_TRANSITIVE(LessThan)), LessThan(x, z))
		)
	);

	LTEST(
		IMPLIES(AxiomOfUnion,
			FOR_ALL(a, FOR_ALL(b, FOR_SOME(c,
				FOR_ALL(o,
					IMPLIES(OR(In(o, a), In(o, b)),
						In(o, c))
				)
			)))
		)
	);*/

	std::cin.get();
}