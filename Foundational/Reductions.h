#pragma once
#include "Statements.h"
#include "ReductionInfo.h"

FOUNDATIONAL_NAMESPACE_BEGIN

	// Quantifiers
	ReductionInfo ReduceQuantifierIndependence(Node&); // AxP = P if P does not mention x
	ReductionInfo ReduceQuantifierNegation(Node&); // ~AxP(x) = Ex~P(x), ~ExP(x) = Ax~P(x)
	ReductionInfo ReduceCompoundQuantifiers(Node&); // AxP(x) + Q = Ax(P(x) + Q), for either quantifier and AND or OR
	ReductionInfo ReduceQuantifiedIdempotence(Node&); // Ax(P(x)P(y)) = AxP(x), Ex(P(x) + P(y)) = ExP(x)
	ReductionInfo ReduceQuantifiedAbsorption(Node&); // Ax(P(x) + P(y)) = P(y), Ex(P(x)P(y)) = P(y)
	ReductionInfo ReduceQuantifiedAnnulment(Node&); // Ax(...) = FALSE if some instance is FALSE, Ex(...) = TRUE if some instance is TRUE

	// Definitions
	ReductionInfo ExpandImplication(Node&); // A => B = ~A + B
	ReductionInfo ExpandEquivalence(Node&); // A <=> B = (A => B)(B => A)

FOUNDATIONAL_NAMESPACE_END

#include "Reductions/BooleanReductions.h"
