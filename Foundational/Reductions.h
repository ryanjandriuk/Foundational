#pragma once
#include "Statements.h"
#include "ReductionInfo.h"

FOUNDATIONAL_NAMESPACE_BEGIN
	
	// FIRST ORDER:
	ReductionInfo QUANT_REDUCTION_Independence(Node&); // when a quantified statement becomes independent of the quantifier
	bool QUANT_CheckUniqueQuants(Node&, Object); // check a node + subnodes for the given quantifiable object and replace it with unique ones
	ReductionInfo BA_REDUCTION_NegationOfQuantifier(Node&);
	ReductionInfo BA_REDUCTION_CompoundQuantifiers(Node&);
	ReductionInfo QUANT_REDUCTION_Idempotent(Node&); // TODO: DESCRIPTION
	ReductionInfo QUANT_REDUCTION_Complement(Node&); // TODO: REMOVE? ALL COMPLEMENT CASES COVERED BY ANNULMENT
	ReductionInfo QUANT_REDUCTION_Absorption(Node&); // TODO: DESCRIPTION
	ReductionInfo QUANT_REDUCTION_Annulment(Node&); // TODO: DESCRIPTION

	// DEFINITIONS:
	ReductionInfo DEF_LogicalImplication(Node&);
	ReductionInfo DEF_LogicalEquivalence(Node&);

FOUNDATIONAL_NAMESPACE_END

#include "Reductions/BAReductions.h"