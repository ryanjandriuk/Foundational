#include "Reductions.h"
#include "Statements.h"
#include "Tableau.h"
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
				std::vector<Node> other_terms = node.subnodes;
				other_terms.erase(other_terms.begin() + i);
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

	std::vector<Context> ContextsOf(const std::vector<Node>& terms)
	{
		std::vector<Context> contexts;
		contexts.reserve(terms.size());
		for (const Node& term : terms)
		{
			contexts.push_back(term.GatherContext());
		}
		return contexts;
	}

	// Looks for idempotent terms in part, then in any subnode whose other terms do
	// not mention the quantified object or an object that may depend on it. In
	// AbEc((P(a)P(b)) + Q(c)), each b may have its own c, so P(a) must stay.
	bool ReduceIdempotenceWithin(
		const Object& quantified_object,
		const QuantifierStatementInfo& qs_info,
		const Node& original,
		Node& part)
	{
		bool acted = false;
		const bool is_nested = &part != qs_info.quantified_statement;

		if (original.QuantifierOperation() == part.type)
		{
			const std::vector<Context> contexts = ContextsOf(part.subnodes);
			for (std::size_t i = 0; i < part.subnodes.size(); i++)
			{
				if (!AllOfQuantType(contexts[i], qs_info, original.type)) continue;

				for (std::size_t j = 0; j < part.subnodes.size(); j++)
				{
					if (i == j || !AllOfQuantType(contexts[j], qs_info, original.type)) continue;

					for (const Object& obj : contexts[j])
					{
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

		if (part.IsAND() || part.IsOR())
		{
			for (Node& subnode : part.subnodes)
			{
				const bool others_depend_on_object = std::any_of(
					part.subnodes.begin(),
					part.subnodes.end(),
					[&](const Node& other)
					{
						return &other != &subnode
							&& (CheckForObj(other, quantified_object)
								|| !AllOfQuantType(other.GatherContext(), qs_info, original.type));
					});
				if (!others_depend_on_object)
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
			const std::vector<Context> contexts = ContextsOf(quant_statement.subnodes);
			const auto uses_object = [&](const Context& context) { return context.contains(quantified_object); };
			const auto use_count = std::count_if(contexts.begin(), contexts.end(), uses_object);

			for (std::size_t i = 0; i < quant_statement.subnodes.size(); i++)
			{
				if (!AllOfQuantType(contexts[i], quant_info, node.type)) continue;

				for (std::size_t j = 0; j < quant_statement.subnodes.size(); j++)
				{
					if (i == j || !AllOfQuantType(contexts[j], quant_info, node.type)) continue;

					// Ax(P(x) + P(y) + Q) = P(y) + Q, but only if Q is independent of x
					if (use_count > uses_object(contexts[i]) + uses_object(contexts[j])) continue;

					for (const Object& obj : contexts[i])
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

		const std::set<Object> bound_objects = node.GetQuantifiedStatement().QuantifiedObjects();
		for (const Object& obj : node.GetQuantifiedStatement().GatherContext())
		{
			if (bound_objects.contains(obj))
				continue;

			Node reduction = node.GetQuantifiedStatement().GenerateQuantifiedStatement(Object(obj), Object(quantified_object));
			if (HasCounterexample(reduction, node.IsExistentialQuant()))
				continue;

			std::optional<Node> reduc_copy;
			if (detail::ReductionTraceEnabled())
			{
				reduc_copy.emplace(reduction);
			}
			ReductionOptions options = detail::CurrentReductionOptions();
			options.search_for_proofs = false;
			ReductionInfo rred = reduction.Reduce(options);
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

ReductionInfo ReduceByContradiction(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::ProofByContradiction;
	info.RecordInfo(node);
	if (node.IsQuantifier())
	{
		for (const bool value : { true, false })
		{
			if (HasCounterexample(node, value)) continue;

			const auto contradictions = Refute(value ? NOT(node) : node);
			if (!contradictions) continue;

			node = Proposition(value);
			info.acted = true;
			info.RecordInfo(node);
			for (const Contradiction& contradiction : *contradictions)
			{
				info.RecordInfo(contradiction.statement);
				info.RecordInfo(contradiction.opposite);
			}
			return info;
		}
	}
	info.RecordInfo(node);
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
