#include "Reductions.h"
#include "Statements.h"

WNSTN_FOUNDATIONAL_BEGIN_NAMESPACE

ReductionInfo QUANT_REDUCTION_Independence(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::QUANTIFIER_INDEPENDENCE;
	info.info.push_back(node);
	if (node.IsQuantifier())
	{
		if (!CheckForObj(node.GetQuantifiedStatement(), node.GetQuantObject()))
		{
			node = node.GetQuantifiedStatement();
			info.acted = true;
		}
	}
	info.info.push_back(node);

	return info;
}
ReductionInfo BA_REDUCTION_NegationOfQuantifier(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::NEGATION_OF_QUANTIFIER;
	info.info.push_back(node);
	if (node.IsNOT())
	{
		if (node.subnodes[0].IsUniversalQuant())
		{
			node = node.subnodes[0];
			node.type = NodeType::ExistentialQuantifier;
			node.GetQuantifiedStatement() = NOT(node.GetQuantifiedStatement());
			info.acted = true;
		}

		if (node.subnodes[0].IsExistentialQuant())
		{
			node = node.subnodes[0];
			node.type = NodeType::UniversalQuantifier;
			node.GetQuantifiedStatement() = NOT(node.GetQuantifiedStatement());
			info.acted = true;
		}
	}
	info.info.push_back(node);
	return info;
}
bool QUANT_CheckUniqueQuants(Node& node, Object obj)
{
	bool acted = false;

	if (node.IsQuantifier() && node.GetQuantObject() == obj)
	{
		node.SetQuantifiedObject(Object::GetUniqueObject());
		acted = true;
	}

	for (Node& subnode : node.subnodes)
	{
		acted |= QUANT_CheckUniqueQuants(subnode, obj);
	}

	return acted;
}



ReductionInfo BA_REDUCTION_CompoundQuantifiers(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::COMPOUND_QUANTIFIERS;
	info.info.push_back(node);

	if (node.IsAND() || node.IsOR())
	{
		if (node.subnodes.size() == 1) return info;
		for (int i = 0; i < node.subnodes.size(); i++)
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

				for (Node& other_term : other_terms)
				{
					QUANT_CheckUniqueQuants(other_term, node.subnodes[i].GetQuantObject());
				}
					
				// move all other terms inside the quantifier
				if (node.IsAND())
				{
					node.subnodes[i].GetQuantifiedStatement() = AND(node.subnodes[i].GetQuantifiedStatement(), other_terms);
				}
				else if (node.IsOR())
				{
					node.subnodes[i].GetQuantifiedStatement() = OR(node.subnodes[i].GetQuantifiedStatement(), other_terms);
				}

				// finally, remove other terms from node.subnodes
				node = node.subnodes[i];

				BA_REDUCTION_Cleanup(node);

				info.acted = true;
			}
		}
	}

	info.info.push_back(node);
	return info;
}

// PRETTY SURE THIS PATTERN OF RECURSIVELY CHECKING 
// FOR CASES UNDER PRENEX LAW NEEDS TO BE IMPLEMENTED 
// THROUGHOUT THE OTHER REDUCTIONS
bool r_QUANT_REDUCTION_Idempotent(
	const Object& quanted_obj,
	const QuantifierStatementInfo& qs_info,
	const Node& original,
	Node& part)
{
	bool acted = false;

	// if the particle is of the given type, check for idempotence
	if (original.QuantifierOperation() == part.type)
	{
		for (int i = 0; i < part.subnodes.size(); i++)
		{
			for (int j = 0; j < part.subnodes.size(); j++)
			{
				if (i == j
					|| !AllOfQuantType(part.subnodes[i].GatherContext(), qs_info, original.type)
					|| !AllOfQuantType(part.subnodes[j].GatherContext(), qs_info, original.type))
				{
					continue;
				}

				for (Object obj : part.subnodes[j].GatherContext())
				{
					if (part.subnodes[i].GenerateQuantifiedStatement(obj, quanted_obj) == part.subnodes[j])
					{
						part.RemoveSubnode(j);
						acted = true;
						if (BA_REDUCTION_Cleanup(part))
						{
							return acted;
						}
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
			if (!temp.GatherContext().contains(quanted_obj))
			{
				acted |= r_QUANT_REDUCTION_Idempotent(quanted_obj, qs_info, original, subnode);
			}
		}
	}

	return acted;
}
ReductionInfo QUANT_REDUCTION_Idempotent(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::QUANT_IDEMPOTENT;
	info.info.push_back(node);
	if (node.IsQuantifier())
	{
		Object quanted_obj = node.GetQuantObject();
		QuantifierStatementInfo quant_info = node.GetQuantifierStatementInfo();
		Node& quant_statement = *quant_info.quantified_statement;

		info.acted = false;// r_QUANT_REDUCTION_Idempotent(quanted_obj, quant_info, node, quant_statement);
	} 
	info.info.push_back(node);

	return info;
}
ReductionInfo QUANT_REDUCTION_Complement(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::QUANT_COMPLEMENT;
	info.info.push_back(node);

	if (node.IsQuantifier())
	{
		Object quanted_obj = node.GetQuantObject();

		QuantifierStatementInfo quant_info = node.GetQuantifierStatementInfo();
		Node& quant_statement = *quant_info.quantified_statement;

		if ((node.IsUniversalQuant() && quant_statement.IsAND()) || (node.IsExistentialQuant() && quant_statement.IsOR()))
		{
			for (int i = 0; i < quant_statement.subnodes.size(); i++)
			{
				for (int j = i + 1; j < quant_statement.subnodes.size(); j++)
				{
					if (   !AllOfQuantType(quant_statement.subnodes[i].GatherContext(), quant_info, node.type)
						|| !AllOfQuantType(quant_statement.subnodes[j].GatherContext(), quant_info, node.type))
					{
						continue;
					}

					for (Object obj : quant_statement.subnodes[j].GatherContext())
					{
						if (IsOppositeOf(
							quant_statement.subnodes[i].GenerateQuantifiedStatement(obj, quanted_obj),
							quant_statement.subnodes[j]
						))
						{

							quant_statement = Proposition(quant_statement.IsOR());
							info.acted = true;
						}
					}
				}
			}
		}
	}
	info.info.push_back(node);

	return info;
}
ReductionInfo QUANT_REDUCTION_Absorption(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::QUANT_ABSORPTION;
	info.info.push_back(node);
	if (node.IsQuantifier())
	{
		Object quanted_obj = node.GetQuantObject();

		QuantifierStatementInfo quant_info = node.GetQuantifierStatementInfo();
		Node& quant_statement = *quant_info.quantified_statement;

		if ((node.IsUniversalQuant() && quant_statement.IsOR()) || (node.IsExistentialQuant() && quant_statement.IsAND()))
		{
			for (int i = 0; i < quant_statement.subnodes.size(); i++)
			{
				for (int j = 0; j < quant_statement.subnodes.size(); j++)
				{
					if (i == j
						|| !AllOfQuantType(quant_statement.subnodes[i].GatherContext(), quant_info, node.type)
						|| !AllOfQuantType(quant_statement.subnodes[j].GatherContext(), quant_info, node.type))
					{
						continue;
					}

					for (Object obj : quant_statement.subnodes[i].GatherContext())
					{
						if (quant_statement.subnodes[j].GenerateQuantifiedStatement(obj, quanted_obj) ==
							quant_statement.subnodes[i])
						{

							quant_statement = quant_statement.subnodes[i];
							info.acted = true;
						}
					}
				}
			}
		}
	}
	info.info.push_back(node);

	return info;
}
ReductionInfo QUANT_REDUCTION_Annulment(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::QUANT_ANNULMENT;
	if (node.IsQuantifier())
	{
		Object quanted_obj = node.GetQuantObject();

		QuantifierStatementInfo quant_info = node.GetQuantifierStatementInfo();
		Node& quant_statement = *quant_info.quantified_statement;

		for (Object obj : node.GetQuantifiedStatement().GatherContext())
		{
			if (node.GetQuantifiedStatement().QuantifiedObjects().contains(obj))
				continue;

			Node reduction = node.GetQuantifiedStatement().GenerateQuantifiedStatement(Object(obj), Object(quanted_obj));
			std::wcout << "Checking Annulment with " << obj.ToString() << " in place of " << quanted_obj.ToString() << '\n';
			std::wcout << "On " << reduction.ToString() << '\n';
			Node reduc_copy = reduction;
			ReductionInfo rred = ReductionInfo{}; reduction.LogReduce();
			if ((NodeIsTrue(reduction) && node.IsExistentialQuant())
				|| (NodeIsFalse(reduction) && node.IsUniversalQuant()))
			{
				info.info.push_back(reduc_copy);
				node.GetQuantifiedStatement() = Proposition(node.IsExistentialQuant());
				info.acted = true;

				for (const ReductionInfo& substep : rred.substeps)
				{
					info.substeps.push_back(substep);
				}
				info.info.push_back(node);
				info.info.push_back(Object(quanted_obj));
				info.info.push_back(Object(obj));
				break;
			}
		}
	}

	return info;
}
ReductionInfo DEF_LogicalImplication(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::DEF_LOGICAL_IMPLICATION;
	info.info.push_back(node);
	if (node.type == NodeType::BooleanImplies)
	{
		node.type = NodeType::BooleanOr;
		node.subnodes[0] = NOT(node.subnodes[0]);
		info.acted = true;
	}
	info.info.push_back(node);
	return info;
}
ReductionInfo DEF_LogicalEquivalence(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::DEF_LOGICAL_EQUIVALENCE;
	info.info.push_back(node.Copy());
	if (node.type == NodeType::BooleanEquivalent)
	{
		node = AND(
			IMPLIES(node.subnodes[0], node.subnodes[1]),
			IMPLIES(node.subnodes[1], node.subnodes[0]));
		info.acted = true;
		info.info.push_back(node.Copy());
	}
	return info;
}

WNSTN_FOUNDATIONAL_END_NAMESPACE

