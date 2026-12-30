#pragma once
#include "../Statements.h"
#include "../StatementUtil.h"
#include "../ReductionInfo.h"

FOUNDATIONAL_NAMESPACE_BEGIN

	ReductionInfo ReduceDoubleNegation(Node&);
	ReductionInfo ReduceAssociativity(Node&);
	ReductionInfo ReduceIdentity(Node&);
	ReductionInfo ReduceAnnulment(Node&);
	ReductionInfo ReduceIdempotence(Node&);
	ReductionInfo ReduceComplement(Node&);
	ReductionInfo ReduceDeMorgan(Node&);
	ReductionInfo ReduceSingularAbsorption(Node&);
	ReductionInfo ReduceGroupAbsorption(Node&);
	ReductionInfo ReducePredistributiveAbsorption(Node&); // AB... + ~AC + ~BC + ... = AB... + C
	ReductionInfo ReduceRedundancy(Node&); // AB + A~B = A, AB + AC + B~C = AC + B~C
	ReductionInfo DistributeAnds(Node&);

	bool CollapseSingleTerm(Node&);

FOUNDATIONAL_NAMESPACE_END
