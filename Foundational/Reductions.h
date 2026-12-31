#pragma once
#include "Statements.h"
#include "ReductionInfo.h"

FOUNDATIONAL_NAMESPACE_BEGIN

	ReductionInfo ReduceQuantifierIndependence(Node&);
	ReductionInfo ReduceQuantifierNegation(Node&);
	ReductionInfo ReduceCompoundQuantifiers(Node&);
	ReductionInfo ReduceQuantifiedIdempotence(Node&); // Ax(P(x)P(y)) = AxP(x), Ex(P(x) + P(y)) = ExP(x)
	ReductionInfo ReduceQuantifiedAbsorption(Node&); // Ax(P(x) + P(y)) = P(y), Ex(P(x)P(y)) = P(y)
	ReductionInfo ReduceQuantifiedAnnulment(Node&);
	ReductionInfo ReduceByContradiction(Node&);

	ReductionInfo ExpandImplication(Node&);
	ReductionInfo ExpandEquivalence(Node&);

FOUNDATIONAL_NAMESPACE_END

#include "Reductions/BooleanReductions.h"
