#pragma once
#include "Reductions.h"
#include "Statements.h"

WNSTN_FOUNDATIONAL_BEGIN_NAMESPACE

Object x('x');
Object y('y');
Object z('z');
Object u('u');

Predicate In(L"\x2208", InlineRelationToString);
Predicate Subset(L"\x2282", InlineRelationToString);

Node AxiomOfUnion = FOR_ALL(z, FOR_SOME(y, FOR_ALL(x,
	DOUBLE_IMPLIES(
		In(x, y),
		FOR_SOME(u, AND(In(x, u), In(u, z)))
	)
)));

Node DefinitionOfSubset = DOUBLE_IMPLIES(
	Subset(x, y),
	FOR_ALL(z, IMPLIES(In(z, x), In(z, y)))
);

Node AxiomOfPowerset = FOR_ALL(z, FOR_SOME(y, FOR_SOME(x,
	DOUBLE_IMPLIES(
		In(x, y),
		Subset(x, z)
	)
)));

WNSTN_FOUNDATIONAL_END_NAMESPACE