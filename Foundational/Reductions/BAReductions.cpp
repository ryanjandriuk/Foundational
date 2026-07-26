#include "BAReductions.h"
#include <unordered_map>
#include <unordered_set>

FOUNDATIONAL_NAMESPACE_BEGIN


ReductionInfo BA_REDUCTION_DoubleNegation(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::DOUBLE_NEGATION;
	info.info.push_back(node);

	if (node.type == NodeType::BooleanNot && node.subnodes[0].type == NodeType::BooleanNot)
	{
		node = node.subnodes[0].subnodes[0];
		info.acted = true;
	}

	info.info.push_back(node);
	return info;
}
ReductionInfo BA_REDUCTION_GatherAssociativity(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::GATHER_ASSOCIATIVITY;
	info.info.push_back(node);

	if (node.IsAND() || node.IsOR())
	{
		for (int i = 0; i < node.subnodes.size(); i++)
		{
			if (node.subnodes[i].type == node.type)
			{
				for (int j = (int)node.subnodes[i].subnodes.size() - 1; j >= 0; j--)
				{
					node.subnodes.insert(node.subnodes.begin() + i + 1, node.subnodes[i].subnodes[j]);

				}
				node.subnodes.erase(node.subnodes.begin() + i);

				info.acted = true;
			}
		}
	}

	info.info.push_back(node);
	return info;
}
ReductionInfo BA_REDUCTION_Identity(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::IDENTITY;

	if (NodeIsFalse(node))
	{
		info.info.push_back(node);
		node = Proposition(false);
		info.acted = true;
		info.info.push_back(node);
	}
	else if (NodeIsTrue(node))
	{
		info.info.push_back(node);
		node = Proposition(true);
		info.acted = true;
		info.info.push_back(node);
	}
	else if (node.IsOR())
	{
		info.info.push_back(node);
		for (int i = 0; i < node.subnodes.size(); i++)
		{
			if (NodeIsFalse(node.subnodes[i]))
			{
				node.subnodes.erase(node.subnodes.begin() + i);
				BA_REDUCTION_Cleanup(node);
				info.acted = true;
			}
		}
		info.info.push_back(node);
	}
	else if (node.IsAND())
	{
		info.info.push_back(node);
		for (int i = 0; i < node.subnodes.size(); i++)
		{
			if (NodeIsTrue(node.subnodes[i]))
			{
				node.subnodes.erase(node.subnodes.begin() + i);
				BA_REDUCTION_Cleanup(node);
				info.acted = true;
			}
		}
		info.info.push_back(node);
	}

	return info;
}
ReductionInfo BA_REDUCTION_Annulment(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::ANNULMENT;

	if (node.IsOR())
	{
		for (int i = 0; i < node.subnodes.size(); i++)
		{
			if (NodeIsTrue(node.subnodes[i]))
			{
				info.info.push_back(node);
				node = Proposition(true);
				info.info.push_back(node);
				info.acted = true;
			}
		}
	}

	if (node.IsAND())
	{
		for (int i = 0; i < node.subnodes.size(); i++)
		{
			if (NodeIsFalse(node.subnodes[i]))
			{
				info.info.push_back(node);
				node = Proposition(false);
				info.info.push_back(node);
				info.acted = true;
			}
		}
	}
	return info;
}
bool BA_REDUCTION_Cleanup(Node& node)
{
	if ((node.IsOR() || node.IsAND()) && node.subnodes.size() == 1)
	{
		node = node.subnodes[0];
		return true;
	}
	return false;
}
ReductionInfo BA_REDUCTION_Idempotent(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::IDEMPOTENT;

	if (node.IsAND() || node.IsOR())
	{
		info.info.push_back(node);
		for (int i = 0; i < node.subnodes.size(); i++)
		{
			for (int j = i + 1; j < node.subnodes.size(); j++)
			{
				if (node.subnodes[i] == node.subnodes[j])
				{
					node.subnodes.erase(std::remove(node.subnodes.begin() + i + 1, node.subnodes.end(), node.subnodes[j]), node.subnodes.end());
					BA_REDUCTION_Cleanup(node);
					info.info.push_back(node);
					info.acted = true;
				}
			}
		}
	}
	return info;
}
ReductionInfo BA_REDUCTION_Complement(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::COMPLEMENT;
	if (node.IsAND() || node.IsOR())
	{
		info.info.push_back(node);
		for (int i = 0; i < node.subnodes.size(); i++)
		{
			for (int j = i + 1; j < node.subnodes.size(); j++)
			{
				if (IsOppositeOf(node.subnodes[i], node.subnodes[j]))
				{
					node = Proposition(node.IsOR());
					info.info.push_back(node);
					info.acted = true;
				}
			}
		}
	}

	return info;
}
ReductionInfo BA_REDUCTION_DeMorgans(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::DEMORGANS;
	info.info.push_back(node);

	if (node.IsNOT())
	{
		if (node.subnodes[0].IsOR())
		{
			std::vector<Node> old_nodes = node.subnodes[0].subnodes;

			node.type = NodeType::BooleanAnd;
			node.subnodes.clear();
			for (int i = 0; i < old_nodes.size(); i++)
			{
				node.subnodes.push_back(NOT(old_nodes[i]));
			}

			info.acted = true;
		}

		if (node.subnodes[0].IsAND())
		{
			std::vector<Node> old_nodes = node.subnodes[0].subnodes;

			node.type = NodeType::BooleanOr;
			node.subnodes.clear();
			for (int i = 0; i < old_nodes.size(); i++)
			{
				node.subnodes.push_back(NOT(old_nodes[i]));
			}

			info.acted = true;
		}
	}

	info.info.push_back(node);
	return info;
}
ReductionInfo BA_REDUCTION_SingularAbsorption(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::SINGULAR_ABSORPTION;

	info.info.push_back(node);
	if (node.IsOR())
	{
		for (int i = 0; i < node.subnodes.size(); i++)
		{
			for (int j = 0; j < node.subnodes.size(); j++)
			{
				if (i != j && node.subnodes[j].IsAND())
				{
					for (int j_sub_ix = 0; j_sub_ix < node.subnodes[j].subnodes.size(); j_sub_ix++)
					{
						if (node.subnodes[i] == node.subnodes[j].subnodes[j_sub_ix])
						{
							node.subnodes.erase(std::remove(node.subnodes.begin(), node.subnodes.end(), node.subnodes[j]), node.subnodes.end());
							if (i > j)
							{
								i--;
							}
							info.acted = true;
							BA_REDUCTION_Cleanup(node);
							// The erased child invalidates node.subnodes[j]; re-evaluate this index.
							j--;
							break;
						}
						else if (IsOppositeOf(node.subnodes[i], node.subnodes[j].subnodes[j_sub_ix]))
						{
							node.subnodes[j].subnodes.erase(
								std::remove(node.subnodes[j].subnodes.begin(), node.subnodes[j].subnodes.end(), node.subnodes[j].subnodes[j_sub_ix]),
								node.subnodes[j].subnodes.end());
							info.acted = true;
							BA_REDUCTION_Cleanup(node.subnodes[j]);
						}
					}
				}
			}
		}
	}

	if (node.IsAND())
	{
		for (int i = 0; i < node.subnodes.size(); i++)
		{
			for (int j = 0; j < node.subnodes.size(); j++)
			{
				if (i != j && node.subnodes[j].IsOR())
				{
					for (int j_sub_ix = 0; j_sub_ix < node.subnodes[j].subnodes.size(); j_sub_ix++)
					{
						if (node.subnodes[i] == node.subnodes[j].subnodes[j_sub_ix])
						{
							node.subnodes.erase(std::remove(node.subnodes.begin(), node.subnodes.end(), node.subnodes[j]), node.subnodes.end());
							if (i > j)
							{
								i--;
							}
							info.acted = true;
							BA_REDUCTION_Cleanup(node);
							// The erased child invalidates node.subnodes[j]; re-evaluate this index.
							j--;
							break;
						}
						else if (IsOppositeOf(node.subnodes[i], node.subnodes[j].subnodes[j_sub_ix]))
						{
							node.subnodes[j].subnodes.erase(
								std::remove(node.subnodes[j].subnodes.begin(), node.subnodes[j].subnodes.end(), node.subnodes[j].subnodes[j_sub_ix]),
								node.subnodes[j].subnodes.end());

							info.acted = true;
							BA_REDUCTION_Cleanup(node.subnodes[j]);
						}
					}
				}
			}
		}
	}
	info.info.push_back(node);

	return info;
}
ReductionInfo BA_REDUCTION_GroupAbsorption(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::GROUP_ABSORPTION;

	info.info.push_back(node);
	if (node.IsOR())
	{
		for (int i = 0; i < node.subnodes.size(); i++)
		{
			for (int j = 0; j < node.subnodes.size(); j++)
			{
				if (i == j ||
					!node.subnodes[i].IsAND() ||
					!node.subnodes[j].IsAND()) continue;

				// from here on, i !=j, i is AND, j is AND
				if (util::IsSubsetOf(node.subnodes[i].subnodes, node.subnodes[j].subnodes))
				{
					node.subnodes.erase(std::remove(node.subnodes.begin(), node.subnodes.end(), node.subnodes[j]), node.subnodes.end());
					BA_REDUCTION_Cleanup(node);

					j--;
					if (i > j)
						i--;

					info.acted = true;
				}

			}
		}
	}

	if (node.IsAND())
	{
		for (int i = 0; i < node.subnodes.size(); i++)
		{
			for (int j = 0; j < node.subnodes.size(); j++)
			{
				if (i == j ||
					!node.subnodes[i].IsOR() ||
					!node.subnodes[j].IsOR()) continue;

				// from here on, i !=j, i is AND, j is AND
				if (util::IsSubsetOf(node.subnodes[i].subnodes, node.subnodes[j].subnodes))
				{
					node.subnodes.erase(std::remove(node.subnodes.begin(), node.subnodes.end(), node.subnodes[j]), node.subnodes.end());
					BA_REDUCTION_Cleanup(node);

					j--;
					if (i > j)
						i--;

					info.acted = true;
				}

			}
		}
	}
	info.info.push_back(node);

	return info;
}
ReductionInfo BA_REDUCTION_PredistributiveAbsorption(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::PREDISTRIBUTIVE_ABSORPTION;

	info.info.push_back(node);
	if (node.IsOR() || node.IsAND())
	{
		const NodeType oppositeType = OppositeType(node.type);

		struct CandidateGroup
		{
			Node commonTerm;
			std::vector<std::size_t> termIndices;
			std::unordered_set<Node, NodeHashFn> coveredResiduals;
			std::unordered_map<Node, std::size_t, NodeHashFn> residualOccurrences;
		};

		// Drive the search from an absorber already present in the expression.
		// For an absorber AB... and reduced terms ~AC, ~BC, ..., negating
		// the absorber's children gives the complete set of residuals that the
		// reduced terms must cover. Terms with the same non-residual children
		// share the common factor C and can be grouped without enumerating 2^n
		// subsets.
		for (std::size_t absorberIndex = 0; absorberIndex < node.subnodes.size(); ++absorberIndex)
		{
			const Node& absorber = node.subnodes[absorberIndex];
			if (absorber.type != oppositeType || absorber.subnodes.empty())
			{
				continue;
			}

			std::unordered_set<Node, NodeHashFn> targetResiduals;
			for (const Node& absorberSubnode : absorber.subnodes)
			{
				targetResiduals.insert(LiteralNegationOf(absorberSubnode));
			}

			std::vector<CandidateGroup> groups;
			std::unordered_map<Node, std::size_t, NodeHashFn> groupByCommonTerm;

			for (std::size_t termIndex = 0; termIndex < node.subnodes.size(); ++termIndex)
			{
				if (termIndex == absorberIndex || node.subnodes[termIndex].type != oppositeType)
				{
					continue;
				}

				const Node& term = node.subnodes[termIndex];
				std::vector<Node> commonTerms;
				std::unordered_set<Node, NodeHashFn> commonTermsSeen;
				std::unordered_set<Node, NodeHashFn> termResiduals;

				for (const Node& termSubnode : term.subnodes)
				{
					if (targetResiduals.contains(termSubnode))
					{
						termResiduals.insert(termSubnode);
					}
					else if (commonTermsSeen.insert(termSubnode).second)
					{
						commonTerms.push_back(termSubnode);
					}
				}

				// An empty common part is handled by the ordinary absorption
				// rules and cannot produce the replacement term required here.
				if (commonTerms.empty())
				{
					continue;
				}

				Node commonTerm(oppositeType, commonTerms);
				auto [groupIt, inserted] = groupByCommonTerm.emplace(commonTerm, groups.size());
				if (inserted)
				{
					groups.push_back(CandidateGroup{ commonTerm, {}, {}, {} });
				}

				CandidateGroup& group = groups[groupIt->second];
				group.termIndices.push_back(termIndex);
				group.coveredResiduals.insert(termResiduals.begin(), termResiduals.end());
				for (const Node& residual : termResiduals)
				{
					++group.residualOccurrences[residual];
				}
			}

			for (CandidateGroup& group : groups)
			{
				bool residualIsCommon = false;
				for (const auto& [residual, occurrences] : group.residualOccurrences)
				{
					if (occurrences == group.termIndices.size())
					{
						residualIsCommon = true;
						break;
					}
				}

				if (group.termIndices.size() < 2
					|| group.coveredResiduals.size() != targetResiduals.size()
					|| residualIsCommon)
				{
					continue;
				}

				// Erasing in descending index order preserves all remaining
				// indices, including the absorber itself.
				std::sort(group.termIndices.rbegin(), group.termIndices.rend());
				for (std::size_t termIndex : group.termIndices)
				{
					node.subnodes.erase(node.subnodes.begin() + termIndex);
				}

				BA_REDUCTION_Cleanup(group.commonTerm);
				node.subnodes.push_back(group.commonTerm);
				info.acted = true;
				break;
			}

			// Preserve the rule's one-reduction-per-invocation behavior.
			if (info.acted)
			{
				break;
			}
		}
	}

	info.info.push_back(node);

	return info;
}
ReductionInfo BA_REDUCTION_DistributeAnds(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::DISTRIBUTE_ANDS;
	info.info.push_back(node);
	if (node.IsAND())
	{
		for (int i = 0; i < node.subnodes.size(); i++)
		{
			if (node.subnodes[i].IsOR())
			{
				std::vector<Node> other_terms = node.subnodes;
				other_terms.erase(other_terms.begin() + i);		// the terms excluding the one to be distributed over

				Node node_to_be_distributed_over = node.subnodes[i];

				node.type = NodeType::BooleanOr;
				node.subnodes.clear();

				for (int term = 0; term < node_to_be_distributed_over.subnodes.size(); term++)
				{
					node.subnodes.push_back(AND(node_to_be_distributed_over.subnodes[term], other_terms));
				}

				BA_REDUCTION_Cleanup(node);
				info.acted = true;
			}
		}
	}

	info.info.push_back(node);

	return info;
}
ReductionInfo BA_REDUCTION_Redundancy(Node& node)
{
	ReductionInfo info;
	info.type = ReductionType::REDUNDANCY;
	info.info.push_back(node);
	if (node.IsOR())
	{
		for (int p1 = 0; p1 < node.subnodes.size() - 1; p1++)
		{
			if (!node.subnodes[p1].IsAND()) continue;

			for (int p2 = p1 + 1; p2 < node.subnodes.size(); p2++)
			{
				if (!node.subnodes[p2].IsAND()) continue;

				// if p1 contains a node C complement of one in p2, then a redundancy can occur
				for (int p1_subix = 0; p1_subix < node.subnodes[p1].subnodes.size(); p1_subix++)
				{
					for (int p2_subix = 0; p2_subix < node.subnodes[p2].subnodes.size(); p2_subix++)
					{
						if (IsOppositeOf(node.subnodes[p1].subnodes[p1_subix], node.subnodes[p2].subnodes[p2_subix]))
						{
							// p1 contains a node C at p1_subix that is 
							// the complement of ~C at p2_subix in p2

							std::vector<Node> p1_subs_minusC = node.subnodes[p1].subnodes;
							p1_subs_minusC.erase(p1_subs_minusC.begin() + p1_subix);

							std::vector<Node> p2_subs_minusC = node.subnodes[p2].subnodes;
							p2_subs_minusC.erase(p2_subs_minusC.begin() + p2_subix);

							// normal 2 term redundancy A~B + AB = A
							if (util::SetEquals(p1_subs_minusC, p2_subs_minusC))
							{
								node.subnodes[p1] = AND(p1_subs_minusC);
								node.subnodes.erase(node.subnodes.begin() + p2);

								BA_REDUCTION_Cleanup(node.subnodes[p1]);	// in case p1_subs_minusC is singular
								BA_REDUCTION_Cleanup(node);
								info.acted = true;
								info.info.push_back(node);
								return info;
							}

							std::vector<Node> p1p2_union;
							for (int __i = 0; __i < p1_subs_minusC.size(); __i++)
							{
								if (!p1_subs_minusC[__i].ExistsWithin(p1p2_union))
								{
									p1p2_union.push_back(p1_subs_minusC[__i]);
								}
							}
							for (int __i = 0; __i < p2_subs_minusC.size(); __i++)
							{
								if (!p2_subs_minusC[__i].ExistsWithin(p1p2_union))
								{
									p1p2_union.push_back(p2_subs_minusC[__i]);
								}
							}

							// outside redundancy (((AB))) + B~C + AC = B~C + AC
							// since a redundancy can occur, check all other terms for it
							for (int red_term = 0; red_term < node.subnodes.size(); red_term++)
							{
								if (node.subnodes[red_term].IsAND() && red_term != p1 && red_term != p2)
								{
									// the redundancy is equal to the union of all
									// the terms besides the C, ~C terms in p1 and p2
									if (util::SetEquals(node.subnodes[red_term].subnodes, p1p2_union))
									{
										node.subnodes.erase(node.subnodes.begin() + red_term);
										info.acted = true;

										// watch out.
										// really just make sure we don't
										// have to do all that looping again
										if (red_term < p1)
											p1--;
										if (red_term < p2)
											p2--;
									}
								}
							}
						}
					}
				}
			}
		}
	}
	else if (node.IsAND())
	{
		for (int p1 = 0; p1 < node.subnodes.size() - 1; p1++)
		{
			if (!node.subnodes[p1].IsOR()) continue;

			for (int p2 = p1 + 1; p2 < node.subnodes.size(); p2++)
			{
				if (!node.subnodes[p2].IsOR()) continue;

				// if p1 contains a node C complement of one in p2, then a redundancy can occur
				for (int p1_subix = 0; p1_subix < node.subnodes[p1].subnodes.size(); p1_subix++)
				{
					for (int p2_subix = 0; p2_subix < node.subnodes[p2].subnodes.size(); p2_subix++)
					{
						if (IsOppositeOf(node.subnodes[p1].subnodes[p1_subix], node.subnodes[p2].subnodes[p2_subix]))
						{
							// p1 contains a node C at p1_subix that is 
							// the complement of ~C at p2_subix in p2

							std::vector<Node> p1_subs_minusC = node.subnodes[p1].subnodes;
							p1_subs_minusC.erase(p1_subs_minusC.begin() + p1_subix);

							std::vector<Node> p2_subs_minusC = node.subnodes[p2].subnodes;
							p2_subs_minusC.erase(p2_subs_minusC.begin() + p2_subix);

							// normal 2 term redundancy (A+~B)(A+B) = A
							if (util::SetEquals(p1_subs_minusC, p2_subs_minusC))
							{
								node.subnodes[p1] = OR(p1_subs_minusC);
								node.subnodes.erase(node.subnodes.begin() + p2);

								BA_REDUCTION_Cleanup(node.subnodes[p1]);	// in case p1_subs_minusC is singular
								BA_REDUCTION_Cleanup(node);
								info.acted = true;
								info.info.push_back(node);
								return info;
							}

							std::vector<Node> p1p2_union;
							for (int __i = 0; __i < p1_subs_minusC.size(); __i++)
							{
								if (!p1_subs_minusC[__i].ExistsWithin(p1p2_union))
								{
									p1p2_union.push_back(p1_subs_minusC[__i]);
								}
							}
							for (int __i = 0; __i < p2_subs_minusC.size(); __i++)
							{
								if (!p2_subs_minusC[__i].ExistsWithin(p1p2_union))
								{
									p1p2_union.push_back(p2_subs_minusC[__i]);
								}
							}

							// outside redundancy (((AB))) + B~C + AC = B~C + AC
							// since a redundancy can occur, check all other terms for it
							for (int red_term = 0; red_term < node.subnodes.size(); red_term++)
							{
								if (node.subnodes[red_term].IsOR() && red_term != p1 && red_term != p2)
								{
									// the redundancy is equal to the union of all
									// the terms besides the C, ~C terms in p1 and p2
									if (util::SetEquals(node.subnodes[red_term].subnodes, p1p2_union))
									{
										node.subnodes.erase(node.subnodes.begin() + red_term);
										info.acted = true;

										// watch out.
										// really just make sure we don't
										// have to do all that looping again
										if (red_term < p1)
											p1--;
										if (red_term < p2)
											p2--;
									}
								}
							}
						}
					}
				}
			}
		}
	}
	info.info.push_back(node);

	return info;
}

bool BA_REDUCTION_AttemptNegation(Node& node)
{
	Node neg = !node;
	neg.Reduce();
	neg = !neg;
	neg.Reduce();
	if (node.GetSize() > neg.GetSize())
	{
		node = neg;
		return true;
	}
	return false;
}

FOUNDATIONAL_NAMESPACE_END
