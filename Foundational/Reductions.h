#pragma once
#include "Statements.h"
#include "ReductionInfo.h"

FOUNDATIONAL_NAMESPACE_BEGIN
	
	// FIRST ORDER:
	ReductionInfo QUANT_REDUCTION_Independence(Node&); // when a quantified statement becomes independent of the quantifier
	bool QUANT_CheckUniqueQuants(Node&, Object); // check a node + subnodes for the given quantifiable object and replace it with unique ones
	ReductionInfo BA_REDUCTION_NegationOfQuantifier(Node&);
	ReductionInfo BA_REDUCTION_CompoundQuantifiers(Node&);
	ReductionInfo QUANT_REDUCTION_Idempotent(Node&); // Ax(P(x)P(y)) = AxP(x), Ex(P(x) + P(y)) = ExP(x)
	ReductionInfo QUANT_REDUCTION_Complement(Node&); // Ax(P(x)~P(y)) = FALSE, Ex(P(x) + ~P(y)) = TRUE; Reduce() uses annulment, which covers these
	ReductionInfo QUANT_REDUCTION_Absorption(Node&); // Ax(P(x) + P(y)) = P(y), Ex(P(x)P(y)) = P(y)
	ReductionInfo QUANT_REDUCTION_Annulment(Node&); // Ax(...) = FALSE if some instance is FALSE, Ex(...) = TRUE if some instance is TRUE

	// DEFINITIONS:
	ReductionInfo DEF_LogicalImplication(Node&);
	ReductionInfo DEF_LogicalEquivalence(Node&);

FOUNDATIONAL_NAMESPACE_END

#include "Reductions/BAReductions.h"