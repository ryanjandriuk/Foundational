#include "Reductions.h"
#include "Statements.h"
#include <optional>

FOUNDATIONAL_NAMESPACE_BEGIN

ReductionInfo ReduceQuantifierIndependence(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::QuantifierIndependence;
	info.RecordInfo(node);
	if (node.IsQuantifier())
	{
		if (!CheckForObj(node.GetQuantifiedStatement(), node.GetQuantObject()))
		{
			node = std::move(node.GetQuantifiedStatement());
			info.acted = true;
		}
	}
	info.RecordInfo(node);

	return info;
}

ReductionInfo ReduceQuantifierNegation(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::QuantifierNegation;
	info.RecordInfo(node);
	if (node.IsNOT() && node.subnodes[0].IsQuantifier())
	{
		node = std::move(node.subnodes[0]);
		node.type = node.IsUniversalQuant() ? NodeType::ExistentialQuantifier : NodeType::UniversalQuantifier;
		node.GetQuantifiedStatement() = NOT(std::move(node.GetQuantifiedStatement()));
		info.acted = true;
	}
	info.RecordInfo(node);
	return info;
}

ReductionInfo ReduceCompoundQuantifiers(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::CompoundQuantifiers;
	info.RecordInfo(node);

	if (node.IsAND() || node.IsOR())
	{
		if (node.subnodes.size() == 1) return info;
		for (std::size_t i = 0; i < node.subnodes.size(); i++)
		{
			if (node.subnodes[i].IsQuantifier())
			{
				// get all other terms besides the quantifier
				std::vector<Node> other_terms = node.subnodes;
				other_terms.erase(other_terms.begin() + i);
				// Freshen the binder before moving sibling terms into its scope.
				// Without this, (Qx P(x)) OP R(x) captures the free x in R(x).
				Object quantified_object(node.subnodes[i].GetQuantObject());
				bool occurs_in_other_terms = false;
				for (Node& other_term : other_terms)
				{
					occurs_in_other_terms |= CheckForObj(other_term, quantified_object);
				}

				if (occurs_in_other_terms)
				{
					Object unique_object(Node::GetUniqueObject());
					Context context = node.GatherContext();
					while (context.contains(unique_object))
					{
						unique_object = Object(Node::GetUniqueObject());
					}

					node.subnodes[i].SetQuantifiedObject(unique_object);
				}

				// move all other terms inside the quantifier
				Node quantifier = std::move(node.subnodes[i]);
				other_terms.insert(other_terms.begin(), std::move(quantifier.GetQuantifiedStatement()));
				quantifier.GetQuantifiedStatement() = BooleanOperation(node.type, std::move(other_terms));
				node = std::move(quantifier);
				info.acted = true;
				break;
			}
		}
	}

	info.RecordInfo(node);
	return info;
}

namespace
{
	// true if obj may be substituted for the object bound by the quantifier.
	// For AxEyAz(...), z may depend on y, which depends on x, so z is not a
	// valid instance of x. Free objects and objects bound in the same block of
	// like quantifiers are.
	bool CanInstantiateWith(const Node& quantifier, const Object& obj)
	{
		bool same_block = true;
		const Node* inner = &quantifier.GetQuantifiedStatement();
		while (inner->IsQuantifier())
		{
			same_block &= inner->type == quantifier.type;
			if (!same_block && inner->GetQuantObject() == obj) return false;
			inner = &inner->GetQuantifiedStatement();
		}
		return true;
	}

	// Looks for idempotent terms in part, then in any subnode the quantifier could
	// be moved into because the other terms do not mention its object.
	bool ReduceIdempotenceWithin(
		const Object& quantified_object,
		const QuantifierStatementInfo& qs_info,
		const Node& original,
		Node& part)
	{
		bool acted = false;
		const bool is_nested = &part != qs_info.quantified_statement;

		// if the particle is of the given type, check for idempotence
		if (original.QuantifierOperation() == part.type)
		{
			for (std::size_t i = 0; i < part.subnodes.size(); i++)
			{
				for (std::size_t j = 0; j < part.subnodes.size(); j++)
				{
					if (i == j
						|| !AllOfQuantType(part.subnodes[i].GatherContext(), qs_info, original.type)
						|| !AllOfQuantType(part.subnodes[j].GatherContext(), qs_info, original.type))
					{
						continue;
					}

					for (Object obj : part.subnodes[j].GatherContext())
					{
						// a nested part holds only alongside its siblings, so obj
						// has to be a valid instance for the whole statement
						if (is_nested && !CanInstantiateWith(original, obj)) continue;

						if (part.subnodes[i].GenerateQuantifiedStatement(obj, quantified_object) == part.subnodes[j])
						{
							part.RemoveSubnode(j);
							CollapseSingleTerm(part);
							return true;
						}
					}
				}
			}
		}

		// check for another path under prenex law
		if (part.IsBooleanOperation())
		{
			for (Node& subnode : part.subnodes)
			{
				Node temp;
				temp.subnodes = util::Without(part.subnodes, subnode);
				if (!temp.GatherContext().contains(quantified_object))
				{
					acted |= ReduceIdempotenceWithin(quantified_object, qs_info, original, subnode);
				}
			}
		}

		return acted;
	}
}

ReductionInfo ReduceQuantifiedIdempotence(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::QuantifiedIdempotence;
	info.RecordInfo(node);
	if (node.IsQuantifier())
	{
		Object quantified_object = node.GetQuantObject();
		QuantifierStatementInfo quant_info = node.GetQuantifierStatementInfo();
		Node& quant_statement = *quant_info.quantified_statement;

		info.acted = ReduceIdempotenceWithin(quantified_object, quant_info, node, quant_statement);
	} 
	info.RecordInfo(node);

	return info;
}

ReductionInfo ReduceQuantifiedAbsorption(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::QuantifiedAbsorption;
	info.RecordInfo(node);
	if (node.IsQuantifier())
	{
		Object quantified_object = node.GetQuantObject();

		QuantifierStatementInfo quant_info = node.GetQuantifierStatementInfo();
		Node& quant_statement = *quant_info.quantified_statement;

		if ((node.IsUniversalQuant() && quant_statement.IsOR()) || (node.IsExistentialQuant() && quant_statement.IsAND()))
		{
			for (std::size_t i = 0; i < quant_statement.subnodes.size(); i++)
			{
				for (std::size_t j = 0; j < quant_statement.subnodes.size(); j++)
				{
					if (i == j
						|| !AllOfQuantType(quant_statement.subnodes[i].GatherContext(), quant_info, node.type)
						|| !AllOfQuantType(quant_statement.subnodes[j].GatherContext(), quant_info, node.type))
					{
						continue;
					}

					// Ax(P(x) + P(y) + Q) = P(y) + Q, but only if Q is independent of x
					bool others_use_object = false;
					for (std::size_t k = 0; k < quant_statement.subnodes.size(); k++)
					{
						if (k != i && k != j)
						{
							others_use_object |= CheckForObj(quant_statement.subnodes[k], quantified_object);
						}
					}
					if (others_use_object) continue;

					for (Object obj : quant_statement.subnodes[i].GatherContext())
					{
						if (!CanInstantiateWith(node, obj)) continue;

						if (quant_statement.subnodes[j].GenerateQuantifiedStatement(obj, quantified_object) ==
							quant_statement.subnodes[i])
						{
							quant_statement.subnodes.erase(quant_statement.subnodes.begin() + j);
							CollapseSingleTerm(quant_statement);
							info.acted = true;
							info.RecordInfo(node);
							return info;
						}
					}
				}
			}
		}
	}
	info.RecordInfo(node);

	return info;
}

ReductionInfo ReduceQuantifiedAnnulment(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::QuantifiedAnnulment;
	if (node.IsQuantifier())
	{
		Object quantified_object = node.GetQuantObject();

		for (Object obj : node.GetQuantifiedStatement().GatherContext())
		{
			if (node.GetQuantifiedStatement().QuantifiedObjects().contains(obj))
				continue;

			Node reduction = node.GetQuantifiedStatement().GenerateQuantifiedStatement(Object(obj), Object(quantified_object));
			// Reducing an instance is expensive, so rule out hopeless ones first.
			if (HasCounterexample(reduction, node.IsExistentialQuant()))
				continue;

			std::optional<Node> reduc_copy;
			if (detail::ReductionTraceEnabled())
			{
				reduc_copy.emplace(reduction);
			}
			ReductionInfo rred = reduction.Reduce(detail::CurrentReductionOptions());
			if ((NodeIsTrue(reduction) && node.IsExistentialQuant())
				|| (NodeIsFalse(reduction) && node.IsUniversalQuant()))
			{
				if (reduc_copy)
				{
					info.RecordInfo(std::move(*reduc_copy));
				}
				node.GetQuantifiedStatement() = Proposition(node.IsExistentialQuant());
				info.acted = true;

				for (const ReductionInfo& substep : rred.substeps)
				{
					info.RecordSubstep(substep);
				}
				info.RecordInfo(node);
				info.RecordInfo(Object(quantified_object));
				info.RecordInfo(Object(obj));
				break;
			}
		}
	}

	return info;
}

ReductionInfo ExpandImplication(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::ImplicationDefinition;
	info.RecordInfo(node);
	if (node.type == NodeType::BooleanImplies)
	{
		node.type = NodeType::BooleanOr;
		node.subnodes[0] = NOT(std::move(node.subnodes[0]));
		info.acted = true;
	}
	info.RecordInfo(node);
	return info;
}

ReductionInfo ExpandEquivalence(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::EquivalenceDefinition;
	info.RecordInfo(node);
	if (node.type == NodeType::BooleanEquivalent)
	{
		node = AND(
			IMPLIES(node.subnodes[0], node.subnodes[1]),
			IMPLIES(node.subnodes[1], node.subnodes[0]));
		info.acted = true;
		info.RecordInfo(node);
	}
	return info;
}

FOUNDATIONAL_NAMESPACE_END
