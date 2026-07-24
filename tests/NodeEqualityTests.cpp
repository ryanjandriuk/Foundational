#include "Foundational/Foundational.h"
#include <iostream>

using namespace Winston::Math::Foundational;

namespace
{
	int failures = 0;

	void Check(bool condition, const char* expression, int line)
	{
		if (!condition)
		{
			std::cerr << "Line " << line << ": " << expression << '\n';
			++failures;
		}
	}
}

#define CHECK(expression) Check((expression), #expression, __LINE__)

int main()
{
	Proposition a('a'), b('b'), c('c'), d('d');
	Object x('x'), y('y');
	PropositionalFunction p('P');

	CHECK(DOUBLE_IMPLIES(a, b) != DOUBLE_IMPLIES(c, d));
	CHECK(DOUBLE_IMPLIES(a, b) == DOUBLE_IMPLIES(b, a));
	CHECK(IMPLIES(a, b) != IMPLIES(b, a));
	CHECK(AND(a, b) == AND(b, a));
	CHECK(AND(a, a, b) != AND(a, b, b));

	CHECK(FOR_ALL(x, p(x)) == FOR_ALL(y, p(y)));
	CHECK(FOR_ALL(x, FOR_SOME(x, p(x))) == FOR_ALL(y, FOR_SOME(x, p(x))));
	CHECK(FOR_ALL(x, p(y)) != FOR_ALL(y, p(y)));

	Node shadowed = FOR_ALL(x, FOR_SOME(x, p(x)));
	shadowed.SetQuantifiedObject(y);
	CHECK(shadowed == FOR_ALL(y, FOR_SOME(x, p(x))));

	Node lifted = OR(FOR_ALL(x, p(x)), p(x));
	const ReductionInfo lift_reduction = BA_REDUCTION_CompoundQuantifiers(lifted);
	CHECK(lift_reduction.acted);
	CHECK(lifted.IsQuantifier());
	if (lifted.IsQuantifier())
	{
		Object fresh_object(lifted.GetQuantObject());
		CHECK(fresh_object != x);
		CHECK(lifted.GetQuantifiedStatement() == OR(p(fresh_object), p(x)));
	}

	CHECK(WffN(a) == 1);
	CHECK(WffN(AND(a, b)) == 2);
	CHECK(WffN(Node()) == 0);
	CHECK(Truth == Proposition(true));
	CHECK(Falsity == Proposition(false));

	return failures == 0 ? 0 : 1;
}