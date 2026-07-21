#include "SetTheory.h"

WNSTN_FOUNDATIONAL_BEGIN_NAMESPACE

const Object x('x');
const Object y('y');
const Object z('z');
const Object u('u');

const Predicate In(L"\x2208", InlineRelationToString);
const Predicate Subset(L"\x2282", InlineRelationToString);

const Node AxiomOfUnion = FOR_ALL(z, FOR_SOME(y, FOR_ALL(x,
	DOUBLE_IMPLIES(
		In(x, y),
		FOR_SOME(u, AND(In(x, u), In(u, z)))
	)
)));

const Node DefinitionOfSubset = DOUBLE_IMPLIES(
	Subset(x, y),
	FOR_ALL(z, IMPLIES(In(z, x), In(z, y)))
);

const Node AxiomOfPowerset = FOR_ALL(z, FOR_SOME(y, FOR_SOME(x,
	DOUBLE_IMPLIES(
		In(x, y),
		Subset(x, z)
	)
)));

WNSTN_FOUNDATIONAL_END_NAMESPACE