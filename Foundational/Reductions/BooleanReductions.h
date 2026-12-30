#pragma once
#include "../Statements.h"
#include "../StatementUtil.h"
#include "../ReductionInfo.h"

FOUNDATIONAL_NAMESPACE_BEGIN

	// Each rule rewrites the node in place and reports whether it acted. Rules
	// for OR also apply their dual to AND.
	ReductionInfo ReduceDoubleNegation(Node&); // ~~A = A
	ReductionInfo ReduceAssociativity(Node&); // A + (B + C) = A + B + C
	ReductionInfo ReduceIdentity(Node&); // A + FALSE = A
	ReductionInfo ReduceAnnulment(Node&); // A + TRUE = TRUE
	ReductionInfo ReduceIdempotence(Node&); // A + A = A
	ReductionInfo ReduceComplement(Node&); // A + ~A = TRUE
	ReductionInfo ReduceDeMorgan(Node&); // ~(A + B) = ~A~B
	ReductionInfo ReduceSingularAbsorption(Node&); // A + AB = A, A + ~AB = A + B
	ReductionInfo ReduceGroupAbsorption(Node&); // AB + ABC = AB
	ReductionInfo ReducePredistributiveAbsorption(Node&); // AB... + ~AC + ~BC + ... = AB... + C
	ReductionInfo ReduceRedundancy(Node&); // AB + A~B = A, AB + AC + B~C = AC + B~C
	ReductionInfo DistributeAnds(Node&); // A(B + C) = AB + AC

	bool CollapseSingleTerm(Node&); // replaces an AND or OR of one term with the term

FOUNDATIONAL_NAMESPACE_END
