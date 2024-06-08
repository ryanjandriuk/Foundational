#pragma once
#include "../Statements.h"
#include "../StatementUtil.h"
#include "../ReductionInfo.h"

WNSTN_FOUNDATIONAL_BEGIN_NAMESPACE

	// ZEROTH ORDER
	ReductionInfo BA_REDUCTION_DoubleNegation(Node&);
	ReductionInfo BA_REDUCTION_GatherAssociativity(Node&);
	ReductionInfo BA_REDUCTION_Identity(Node&);
	ReductionInfo BA_REDUCTION_Annulment(Node&);
	bool BA_REDUCTION_Cleanup(Node&); // cleans up singular boolean op nodes like AND(A), OR(A) => A, A
	ReductionInfo BA_REDUCTION_Idempotent(Node&);
	ReductionInfo BA_REDUCTION_Complement(Node&);
	ReductionInfo BA_REDUCTION_DeMorgans(Node&);
	ReductionInfo BA_REDUCTION_SingularAbsorption(Node&); // for structures like A+AB = A, A+~(A)B=A+B
	ReductionInfo BA_REDUCTION_GroupAbsorption(Node&); // for structures like AB+ABC = AB
	ReductionInfo BA_REDUCTION_PredistributiveAbsorption(Node&); // AB... + ~AC + ~BC + ... = AB... + C
	ReductionInfo BA_REDUCTION_DistributeAnds(Node&); // A(B+C)=AB+AC
	ReductionInfo BA_REDUCTION_Redundancy(Node&); // AB + B~C + AC = B~C + AC, A~B + AB = A
	bool BA_REDUCTION_AttemptNegation(Node&);
	

WNSTN_FOUNDATIONAL_END_NAMESPACE