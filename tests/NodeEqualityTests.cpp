#include "Foundational/Foundational.h"
#include <cassert>

using namespace Winston::Math::Foundational;

int main()
{
	Proposition a('a'), b('b'), c('c'), d('d');
	Object x('x'), y('y');
	PropositionalFunction p('P');

	assert(DOUBLE_IMPLIES(a, b) != DOUBLE_IMPLIES(c, d));
	assert(DOUBLE_IMPLIES(a, b) == DOUBLE_IMPLIES(b, a));
	assert(IMPLIES(a, b) != IMPLIES(b, a));
	assert(AND(a, b) == AND(b, a));
	assert(AND(a, a, b) != AND(a, b, b));

	assert(FOR_ALL(x, p(x)) == FOR_ALL(y, p(y)));
	assert(FOR_ALL(x, FOR_SOME(x, p(x))) == FOR_ALL(y, FOR_SOME(x, p(x))));
	assert(FOR_ALL(x, p(y)) != FOR_ALL(y, p(y)));

	Node shadowed = FOR_ALL(x, FOR_SOME(x, p(x)));
	shadowed.SetQuantifiedObject(y);
	assert(shadowed == FOR_ALL(y, FOR_SOME(x, p(x))));

	Node lifted = OR(FOR_ALL(x, p(x)), p(x));
	assert(BA_REDUCTION_CompoundQuantifiers(lifted).acted);
	Object fresh_object(lifted.GetQuantObject());
	assert(fresh_object != x);
	assert(lifted.GetQuantifiedStatement() == OR(p(fresh_object), p(x)));

	return 0;
}
