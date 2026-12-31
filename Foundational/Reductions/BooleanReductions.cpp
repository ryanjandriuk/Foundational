#include "BooleanReductions.h"
#include <cstdint>
#include <iterator>
#include <unordered_map>
#include <unordered_set>

FOUNDATIONAL_NAMESPACE_BEGIN

namespace
{
	// A signature is a Bloom filter of a group's terms. Keys and signatures can
	// rule a match out, but never confirm one.
	struct TermKey
	{
		std::size_t hash;
		bool negated;

		bool MayOppose(const TermKey& other) const
		{
			return hash == other.hash && negated != other.negated;
		}
		std::uint64_t Bit() const
		{
			return std::uint64_t{1} << ((hash * 0x9e3779b97f4a7c15ULL) >> 58);
		}
	};

	struct GroupSignature
	{
		std::uint64_t positive = 0;
		std::uint64_t negative = 0;

		bool operator==(const GroupSignature&) const = default;
		bool MayMention(const TermKey& key) const
		{
			return ((positive | negative) & key.Bit()) != 0;
		}
		bool MayContain(const GroupSignature& other) const
		{
			return (other.positive & ~positive) == 0 && (other.negative & ~negative) == 0;
		}
		bool MayOppose(const GroupSignature& other) const
		{
			return (positive & other.negative) != 0 || (negative & other.positive) != 0;
		}
	};

	TermKey KeyOf(const Node& term)
	{
		const Node* base = &term;
		bool negated = false;
		while (base->IsNOT())
		{
			base = &base->subnodes[0];
			negated = !negated;
		}
		return { NodeHashFn{}(*base), negated };
	}

	std::vector<TermKey> KeysOf(const std::vector<Node>& terms)
	{
		std::vector<TermKey> keys;
		keys.reserve(terms.size());
		for (const Node& term : terms)
		{
			keys.push_back(KeyOf(term));
		}
		return keys;
	}

	GroupSignature SignatureOf(const std::vector<Node>& terms)
	{
		GroupSignature signature;
		for (const Node& term : terms)
		{
			const TermKey key = KeyOf(term);
			(key.negated ? signature.negative : signature.positive) |= key.Bit();
		}
		return signature;
	}

	std::vector<GroupSignature> SignaturesOf(const std::vector<Node>& terms, NodeType group_type)
	{
		std::vector<GroupSignature> signatures;
		signatures.reserve(terms.size());
		for (const Node& term : terms)
		{
			signatures.push_back(term.type == group_type ? SignatureOf(term.subnodes) : GroupSignature{});
		}
		return signatures;
	}

	template<typename T>
	void EraseAt(std::vector<T>& values, std::size_t ix)
	{
		values.erase(values.begin() + ix);
	}
}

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
		std::size_t i = 0;
		while (i < node.subnodes.size())
		{
			if (node.subnodes[i].type != node.type)
			{
				i++;
				continue;
			}

			std::vector<Node> terms = std::move(node.subnodes[i].subnodes);
			node.subnodes.erase(node.subnodes.begin() + i);
			node.subnodes.insert(
				node.subnodes.begin() + i,
				std::make_move_iterator(terms.begin()),
				std::make_move_iterator(terms.end()));
			info.acted = true;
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
		info.acted = std::erase_if(node.subnodes, is_identity) > 0;
		if (node.subnodes.empty())
		{
			node = Proposition(node.IsAND());
		}
		else if (info.acted)
		{
			CollapseSingleTerm(node);
		}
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
		std::vector<std::size_t> hashes;
		hashes.reserve(node.subnodes.size());
		for (const Node& term : node.subnodes)
		{
			hashes.push_back(NodeHashFn{}(term));
		}
		std::sort(hashes.begin(), hashes.end());

		if (std::adjacent_find(hashes.begin(), hashes.end()) != hashes.end())
		{
			std::unordered_set<Node, NodeHashFn> seen;
			const auto is_repeated = [&](const Node& term) { return !seen.insert(term).second; };
			info.acted = std::erase_if(node.subnodes, is_repeated) > 0;
			if (info.acted) CollapseSingleTerm(node);
		}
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
		const std::vector<TermKey> keys = KeysOf(node.subnodes);
		for (std::size_t i = 0; i < node.subnodes.size(); i++)
		{
			for (std::size_t j = i + 1; j < node.subnodes.size(); j++)
			{
				if (keys[i].MayOppose(keys[j]) && IsOppositeOf(node.subnodes[i], node.subnodes[j]))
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
		std::vector<TermKey> keys = KeysOf(node.subnodes);
		std::vector<GroupSignature> signatures = SignaturesOf(node.subnodes, group_type);
		for (std::size_t i = 0; i < node.subnodes.size(); i++)
		{
			for (std::size_t j = 0; j < node.subnodes.size(); j++)
			{
				if (i == j || !signatures[j].MayMention(keys[i])) continue;

				bool absorbed = false;
				bool shortened = false;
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
					EraseAt(node.subnodes, j);
					EraseAt(keys, j);
					EraseAt(signatures, j);
					if (i > j) i--;
					j--;
				}
				else if (shortened)
				{
					Node& group = node.subnodes[j];
					CollapseSingleTerm(group);
					keys[j] = KeyOf(group);
					signatures[j] = group.type == group_type ? SignatureOf(group.subnodes) : GroupSignature{};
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
		std::vector<GroupSignature> signatures = SignaturesOf(node.subnodes, group_type);
		for (std::size_t i = 0; i < node.subnodes.size(); i++)
		{
			if (node.subnodes[i].type != group_type) continue;

			for (std::size_t j = 0; j < node.subnodes.size(); j++)
			{
				if (i == j
					|| node.subnodes[j].type != group_type
					|| !signatures[j].MayContain(signatures[i]))
				{
					continue;
				}

				if (util::IsSubsetOf(node.subnodes[i].subnodes, node.subnodes[j].subnodes))
				{
					EraseAt(node.subnodes, j);
					EraseAt(signatures, j);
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

		const std::vector<GroupSignature> signatures = SignaturesOf(node.subnodes, group_type);
		GroupSignature all_groups;
		for (const GroupSignature& signature : signatures)
		{
			all_groups.positive |= signature.positive;
			all_groups.negative |= signature.negative;
		}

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

			const GroupSignature& absorber = signatures[absorber_ix];
			const GroupSignature residuals{ absorber.negative, absorber.positive };
			if (!all_groups.MayContain(residuals)) continue;

			std::unordered_set<Node, NodeHashFn> target_residuals;
			for (const Node& absorber_term : node.subnodes[absorber_ix].subnodes)
			{
				target_residuals.insert(LiteralNegationOf(absorber_term));
			}
			if (target_residuals.size() < 2) continue;

			std::vector<CandidateGroup> groups;
			std::unordered_map<Node, std::size_t, NodeHashFn> group_by_common_term;

			for (std::size_t term_ix = 0; term_ix < node.subnodes.size(); ++term_ix)
			{
				if (term_ix == absorber_ix || !signatures[term_ix].MayOppose(absorber)) continue;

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
		EraseAt(nodes, ix);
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
	bool ReduceRedundantPair(
		Node& node,
		std::vector<GroupSignature>& signatures,
		std::size_t& p1,
		std::size_t& p2,
		bool& acted)
	{
		const NodeType group_type = OppositeType(node.type);
		for (std::size_t c1 = 0; c1 < node.subnodes[p1].subnodes.size(); c1++)
		{
			for (std::size_t c2 = 0; c2 < node.subnodes[p2].subnodes.size(); c2++)
			{
				if (!IsOppositeOf(node.subnodes[p1].subnodes[c1], node.subnodes[p2].subnodes[c2])) continue;

				const std::vector<Node> rest1 = WithoutIndex(node.subnodes[p1].subnodes, c1);
				const std::vector<Node> rest2 = WithoutIndex(node.subnodes[p2].subnodes, c2);

				if (util::SetEquals(rest1, rest2))
				{
					node.subnodes[p1] = BooleanOperation(group_type, rest1);
					node.subnodes.erase(node.subnodes.begin() + p2);
					CollapseSingleTerm(node.subnodes[p1]);
					CollapseSingleTerm(node);
					acted = true;
					return true;
				}

				const std::vector<Node> redundant_terms = UnionOf(rest1, rest2);
				const GroupSignature redundant_signature = SignatureOf(redundant_terms);
				for (std::size_t i = 0; i < node.subnodes.size(); i++)
				{
					if (i != p1 && i != p2
						&& node.subnodes[i].type == group_type
						&& signatures[i] == redundant_signature
						&& util::SetEquals(node.subnodes[i].subnodes, redundant_terms))
					{
						EraseAt(node.subnodes, i);
						EraseAt(signatures, i);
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
		std::vector<GroupSignature> signatures = SignaturesOf(node.subnodes, group_type);
		bool merged = false;
		for (std::size_t p1 = 0; !merged && p1 < node.subnodes.size(); p1++)
		{
			for (std::size_t p2 = p1 + 1; !merged && p2 < node.subnodes.size(); p2++)
			{
				if (signatures[p1].MayOppose(signatures[p2]))
				{
					merged = ReduceRedundantPair(node, signatures, p1, p2, info.acted);
				}
			}
		}
	}

	info.RecordInfo(node);
	return info;
}

FOUNDATIONAL_NAMESPACE_END
