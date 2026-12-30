#include "BooleanReductions.h"
#include <iterator>
#include <unordered_map>
#include <unordered_set>

FOUNDATIONAL_NAMESPACE_BEGIN

// Most rules come in two forms, one for AND and one for OR, that differ only in
// swapping AND with OR and TRUE with FALSE. They are written once, in terms of
// node.type. The comments show the form for OR.

ReductionInfo ReduceDoubleNegation(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::DoubleNegation;
	info.RecordInfo(node);

	if (node.IsNOT() && node.subnodes[0].IsNOT())
	{
		node = std::move(node.subnodes[0].subnodes[0]);
		info.acted = true;
	}

	info.RecordInfo(node);
	return info;
}

ReductionInfo ReduceAssociativity(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::Associativity;
	info.RecordInfo(node);

	if (node.IsAND() || node.IsOR())
	{
		for (std::size_t i = 0; i < node.subnodes.size(); i++)
		{
			if (node.subnodes[i].type == node.type)
			{
				std::vector<Node> terms = std::move(node.subnodes[i].subnodes);
				node.subnodes.erase(node.subnodes.begin() + i);
				node.subnodes.insert(
					node.subnodes.begin() + i,
					std::make_move_iterator(terms.begin()),
					std::make_move_iterator(terms.end()));
				info.acted = true;
			}
		}
	}

	info.RecordInfo(node);
	return info;
}

ReductionInfo ReduceIdentity(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::Identity;
	info.RecordInfo(node);

	if (NodeIsTrue(node) || NodeIsFalse(node))
	{
		node = Proposition(NodeIsTrue(node));
		info.acted = true;
	}
	else if (node.IsAND() || node.IsOR())
	{
		const auto is_identity = node.IsOR() ? NodeIsFalse : NodeIsTrue;
		for (std::size_t i = 0; i < node.subnodes.size(); i++)
		{
			if (is_identity(node.subnodes[i]))
			{
				node.subnodes.erase(node.subnodes.begin() + i);
				info.acted = true;
			}
		}
		if (info.acted) CollapseSingleTerm(node);
	}

	info.RecordInfo(node);
	return info;
}

ReductionInfo ReduceAnnulment(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::Annulment;
	info.RecordInfo(node);

	if (node.IsAND() || node.IsOR())
	{
		const auto annuls = node.IsOR() ? NodeIsTrue : NodeIsFalse;
		if (std::any_of(node.subnodes.begin(), node.subnodes.end(), annuls))
		{
			node = Proposition(node.IsOR());
			info.acted = true;
		}
	}

	info.RecordInfo(node);
	return info;
}

// Replaces node with its only child, which can be of any type. A rule that is
// looping over node.subnodes has to finish the loop before calling this.
bool CollapseSingleTerm(Node& node)
{
	if ((node.IsOR() || node.IsAND()) && node.subnodes.size() == 1)
	{
		node = std::move(node.subnodes[0]);
		return true;
	}
	return false;
}

ReductionInfo ReduceIdempotence(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::Idempotence;
	info.RecordInfo(node);

	if (node.IsAND() || node.IsOR())
	{
		for (std::size_t i = 0; i < node.subnodes.size(); i++)
		{
			for (std::size_t j = i + 1; j < node.subnodes.size(); j++)
			{
				if (node.subnodes[i] == node.subnodes[j])
				{
					node.subnodes.erase(node.subnodes.begin() + j);
					j--;
					info.acted = true;
				}
			}
		}
		if (info.acted) CollapseSingleTerm(node);
	}

	info.RecordInfo(node);
	return info;
}

ReductionInfo ReduceComplement(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::Complement;
	info.RecordInfo(node);

	if (node.IsAND() || node.IsOR())
	{
		for (std::size_t i = 0; i < node.subnodes.size(); i++)
		{
			for (std::size_t j = i + 1; j < node.subnodes.size(); j++)
			{
				if (IsOppositeOf(node.subnodes[i], node.subnodes[j]))
				{
					node = Proposition(node.IsOR());
					info.acted = true;
					info.RecordInfo(node);
					return info;
				}
			}
		}
	}

	info.RecordInfo(node);
	return info;
}

ReductionInfo ReduceDeMorgan(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::DeMorgan;
	info.RecordInfo(node);

	if (node.IsNOT() && (node.subnodes[0].IsAND() || node.subnodes[0].IsOR()))
	{
		node = std::move(node.subnodes[0]);
		node.type = OppositeType(node.type);
		for (Node& term : node.subnodes)
		{
			term = NOT(std::move(term));
		}
		info.acted = true;
	}

	info.RecordInfo(node);
	return info;
}

ReductionInfo ReduceSingularAbsorption(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::SingularAbsorption;
	info.RecordInfo(node);

	if (node.IsAND() || node.IsOR())
	{
		const NodeType group_type = OppositeType(node.type);
		for (std::size_t i = 0; i < node.subnodes.size(); i++)
		{
			for (std::size_t j = 0; j < node.subnodes.size(); j++)
			{
				if (i == j || node.subnodes[j].type != group_type) continue;

				bool absorbed = false;		// A + AB = A
				bool shortened = false;		// A + ~AB = A + B
				std::vector<Node>& terms = node.subnodes[j].subnodes;
				for (std::size_t term_ix = 0; term_ix < terms.size(); term_ix++)
				{
					if (node.subnodes[i] == terms[term_ix])
					{
						absorbed = true;
						break;
					}
					if (IsOppositeOf(node.subnodes[i], terms[term_ix]))
					{
						terms.erase(terms.begin() + term_ix);
						term_ix--;
						shortened = true;
					}
				}

				if (absorbed)
				{
					node.subnodes.erase(node.subnodes.begin() + j);
					if (i > j) i--;
					j--;
				}
				else if (shortened)
				{
					CollapseSingleTerm(node.subnodes[j]);
				}
				info.acted |= absorbed || shortened;
			}
		}
		if (info.acted) CollapseSingleTerm(node);
	}

	info.RecordInfo(node);
	return info;
}

ReductionInfo ReduceGroupAbsorption(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::GroupAbsorption;
	info.RecordInfo(node);

	if (node.IsAND() || node.IsOR())
	{
		const NodeType group_type = OppositeType(node.type);
		for (std::size_t i = 0; i < node.subnodes.size(); i++)
		{
			for (std::size_t j = 0; j < node.subnodes.size(); j++)
			{
				if (i == j
					|| node.subnodes[i].type != group_type
					|| node.subnodes[j].type != group_type)
				{
					continue;
				}

				if (util::IsSubsetOf(node.subnodes[i].subnodes, node.subnodes[j].subnodes))
				{
					node.subnodes.erase(node.subnodes.begin() + j);
					if (i > j) i--;
					j--;
					info.acted = true;
				}
			}
		}
		if (info.acted) CollapseSingleTerm(node);
	}

	info.RecordInfo(node);
	return info;
}

ReductionInfo ReducePredistributiveAbsorption(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::PredistributiveAbsorption;
	info.RecordInfo(node);

	if (node.IsAND() || node.IsOR())
	{
		const NodeType group_type = OppositeType(node.type);

		// Terms that would become common_term if their residuals were removed.
		struct CandidateGroup
		{
			Node common_term;
			std::vector<std::size_t> term_indices;
			std::unordered_set<Node, NodeHashFn> covered_residuals;
		};

		// Drive the search from an absorber already present in the expression.
		// For an absorber AB... and reduced terms ~AC, ~BC, ..., negating
		// the absorber's children gives the complete set of residuals that the
		// reduced terms must cover. Terms with the same non-residual children
		// share the common factor C and can be grouped without enumerating 2^n
		// subsets.
		for (std::size_t absorber_ix = 0; absorber_ix < node.subnodes.size() && !info.acted; ++absorber_ix)
		{
			if (node.subnodes[absorber_ix].type != group_type) continue;

			std::unordered_set<Node, NodeHashFn> target_residuals;
			for (const Node& absorber_term : node.subnodes[absorber_ix].subnodes)
			{
				target_residuals.insert(LiteralNegationOf(absorber_term));
			}
			// A single residual is handled by the ordinary absorption rules.
			if (target_residuals.size() < 2) continue;

			std::vector<CandidateGroup> groups;
			std::unordered_map<Node, std::size_t, NodeHashFn> group_by_common_term;

			for (std::size_t term_ix = 0; term_ix < node.subnodes.size(); ++term_ix)
			{
				if (term_ix == absorber_ix || node.subnodes[term_ix].type != group_type) continue;

				std::vector<Node> common_terms;
				std::unordered_set<Node, NodeHashFn> common_terms_seen;
				std::unordered_set<Node, NodeHashFn> term_residuals;
				for (const Node& subnode : node.subnodes[term_ix].subnodes)
				{
					if (target_residuals.contains(subnode))
					{
						term_residuals.insert(subnode);
					}
					else if (common_terms_seen.insert(subnode).second)
					{
						common_terms.push_back(subnode);
					}
				}

				// An empty common part is handled by the ordinary absorption
				// rules and cannot produce the replacement term required here.
				// A term with several residuals (~A~BC) only covers the case
				// where all of them hold, so it does not cover each one alone.
				if (common_terms.empty() || term_residuals.size() != 1) continue;

				const Node common_term(group_type, std::move(common_terms));
				const auto [group_it, inserted] = group_by_common_term.emplace(common_term, groups.size());
				if (inserted)
				{
					groups.push_back(CandidateGroup{ common_term, {}, {} });
				}

				CandidateGroup& group = groups[group_it->second];
				group.term_indices.push_back(term_ix);
				group.covered_residuals.insert(*term_residuals.begin());
			}

			for (CandidateGroup& group : groups)
			{
				if (group.covered_residuals.size() != target_residuals.size()) continue;

				// The indices are in ascending order. Erasing from the last one
				// keeps the remaining ones valid.
				for (auto term_ix = group.term_indices.rbegin(); term_ix != group.term_indices.rend(); ++term_ix)
				{
					node.subnodes.erase(node.subnodes.begin() + *term_ix);
				}

				CollapseSingleTerm(group.common_term);
				node.subnodes.push_back(std::move(group.common_term));
				info.acted = true;
				break;
			}
		}
	}

	info.RecordInfo(node);
	return info;
}

ReductionInfo DistributeAnds(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::Distribution;
	info.RecordInfo(node);

	if (node.IsAND())
	{
		for (std::size_t i = 0; i < node.subnodes.size(); i++)
		{
			if (node.subnodes[i].IsOR())
			{
				std::vector<Node> other_terms = std::move(node.subnodes);
				const Node distributed_over = std::move(other_terms[i]);
				other_terms.erase(other_terms.begin() + i);

				node.type = NodeType::BooleanOr;
				node.subnodes.clear();
				for (const Node& term : distributed_over.subnodes)
				{
					node.subnodes.push_back(AND(term, other_terms));
				}

				CollapseSingleTerm(node);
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
	std::vector<Node> WithoutIndex(std::vector<Node> nodes, std::size_t ix)
	{
		nodes.erase(nodes.begin() + ix);
		return nodes;
	}

	std::vector<Node> UnionOf(const std::vector<Node>& set1, const std::vector<Node>& set2)
	{
		std::vector<Node> result;
		for (const std::vector<Node>* set : { &set1, &set2 })
		{
			for (const Node& node : *set)
			{
				if (!node.ExistsWithin(result)) result.push_back(node);
			}
		}
		return result;
	}

	// Handles the groups at p1 and p2 for every C in the first that has a ~C in
	// the second. Keeps p1 and p2 up to date when it erases other groups.
	// Returns true if it merged the two groups, which ends the search.
	bool ReduceRedundantPair(Node& node, std::size_t& p1, std::size_t& p2, bool& acted)
	{
		const NodeType group_type = OppositeType(node.type);
		for (std::size_t c1 = 0; c1 < node.subnodes[p1].subnodes.size(); c1++)
		{
			for (std::size_t c2 = 0; c2 < node.subnodes[p2].subnodes.size(); c2++)
			{
				if (!IsOppositeOf(node.subnodes[p1].subnodes[c1], node.subnodes[p2].subnodes[c2])) continue;

				const std::vector<Node> rest1 = WithoutIndex(node.subnodes[p1].subnodes, c1);
				const std::vector<Node> rest2 = WithoutIndex(node.subnodes[p2].subnodes, c2);

				// AC + A~C = A
				if (util::SetEquals(rest1, rest2))
				{
					node.subnodes[p1] = BooleanOperation(group_type, rest1);
					node.subnodes.erase(node.subnodes.begin() + p2);
					CollapseSingleTerm(node.subnodes[p1]);
					CollapseSingleTerm(node);
					acted = true;
					return true;
				}

				// AB + AC + B~C = AC + B~C
				const std::vector<Node> redundant_terms = UnionOf(rest1, rest2);
				for (std::size_t i = 0; i < node.subnodes.size(); i++)
				{
					if (i != p1 && i != p2
						&& node.subnodes[i].type == group_type
						&& util::SetEquals(node.subnodes[i].subnodes, redundant_terms))
					{
						node.subnodes.erase(node.subnodes.begin() + i);
						if (i < p1) p1--;
						if (i < p2) p2--;
						acted = true;
					}
				}
			}
		}
		return false;
	}
}

ReductionInfo ReduceRedundancy(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::Redundancy;
	info.RecordInfo(node);

	if (node.IsAND() || node.IsOR())
	{
		const NodeType group_type = OppositeType(node.type);
		bool merged = false;
		for (std::size_t p1 = 0; !merged && p1 < node.subnodes.size(); p1++)
		{
			for (std::size_t p2 = p1 + 1; !merged && p2 < node.subnodes.size(); p2++)
			{
				if (node.subnodes[p1].type == group_type && node.subnodes[p2].type == group_type)
				{
					merged = ReduceRedundantPair(node, p1, p2, info.acted);
				}
			}
		}
	}

	info.RecordInfo(node);
	return info;
}

FOUNDATIONAL_NAMESPACE_END
