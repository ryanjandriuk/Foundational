#include "BAReductions.h"

WNSTN_FOUNDATIONAL_BEGIN_NAMESPACE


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
		NodeType nodeType = node.type;
		NodeType oppositeType = OppositeType(nodeType);

		// iterate over all subsets using a bitmask
		int totalSubsets = 1 << node.subnodes.size();
		for (int mask = 1; mask < totalSubsets - 1; ++mask) 
		{
			// check which bits are set in the mask
			// and add those nodes to reducedTerms
			std::vector<Node> reducedTerms;
			for (int i = 0; i < node.subnodes.size(); ++i) 
			{
				if (mask & (1 << i)) 
				{
					reducedTerms.push_back(node.subnodes[i]);
				}
			}

			// all subsets with more than 1 element
			if (reducedTerms.size() < 2) continue;

			// all terms should be ANDS, otherwise continue
			bool allAnds = true;
			for (const Node& reducedTerm : reducedTerms)
			{
				allAnds = allAnds && (reducedTerm.type == oppositeType);
			}
			if (!allAnds) continue;

			// common terms
			std::set<Node> commonTerms(reducedTerms[0].subnodes.begin(), reducedTerms[0].subnodes.end());
			for (const Node& reducedTerm : reducedTerms)
			{
				std::set<Node> ctcpy = commonTerms;
				for (const Node& cterm : ctcpy)
				{
					if (std::find(reducedTerm.subnodes.begin(), reducedTerm.subnodes.end(), cterm) == reducedTerm.subnodes.end())
					{
						for (auto itct = commonTerms.begin(); itct != commonTerms.end(); ++itct)
						{
							if (*itct == cterm)
							{
								commonTerms.erase(itct);
							}
						}
					}
				}

				
				if (commonTerms.size() == 0) break;
			}

			// now that we know all the common terms,
			// go through each reduced term to create 
			// the expected absorbing term.
			// If there are no common terms, 
			// normal absorption will take care of this case
			if (commonTerms.size() == 0) continue;
			std::set<Node> absorberSubnodes; // use a set here to ensure uniqueness
			for (const Node& reducedTerm : reducedTerms)
			{
				for (const Node& reducedTermSn : reducedTerm.subnodes)
				{
					if (!commonTerms.contains(reducedTermSn))
					{
						absorberSubnodes.insert(LiteralNegationOf(reducedTermSn));
					}
				}
			}
			Node expectedAbsorber(
				oppositeType,
				std::vector<Node>(absorberSubnodes.begin(), absorberSubnodes.end())
			);

			// Now look through the nodes not in reducedTerms
			// and check for the expected absorber
			for (const Node& expectedCandidate : node.subnodes)
			{
				if (!(std::find(reducedTerms.begin(), reducedTerms.end(), expectedCandidate) != reducedTerms.end()))
				{
					// if we find the expected absorber, 
					if (expectedCandidate == expectedAbsorber)
					{
						// remove all the reducedTerms and replace them
						for (int i = 0; i < node.subnodes.size(); i++)
						{
							if (std::find(reducedTerms.begin(), reducedTerms.end(), node.subnodes[i]) != reducedTerms.end())
							{
								node.RemoveSubnode(i);
								i--;
							}
						}

						// with a Node(oppositeType, commonTerms)
						Node toAdd = Node(oppositeType, std::vector<Node>(commonTerms.begin(), commonTerms.end()));
						BA_REDUCTION_Cleanup(toAdd); // in case common terms is a singleton
						node.subnodes.push_back(toAdd);
						info.acted = true; // we have done the reduction
					}
				}
			}

			// one at a time!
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

								// redo with reduced node
								p1 = 0;
								p2 = 1;
								p1_subix = 0;
								p2_subix = 0;

								BA_REDUCTION_Cleanup(node.subnodes[p1]);	// in case p1_subs_minusC is singular
								if (BA_REDUCTION_Cleanup(node))
								{
									info.acted = true;
									info.info.push_back(node);
									return info; // in case that was the only stuff in node
								}

								info.acted = true;
								continue; // any terms that equal p1_subs_minusC will be reduced in absorption: A + A~B + AB = A (absorption 2x)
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

								// redo with reduced node
								p1 = 0;
								p2 = 1;
								p1_subix = 0;
								p2_subix = 0;

								BA_REDUCTION_Cleanup(node.subnodes[p1]);	// in case p1_subs_minusC is singular
								if (BA_REDUCTION_Cleanup(node))
								{
									info.acted = true;
									info.info.push_back(node);
									return info; // in case that was the only stuff in node
								}

								info.acted = true;
								continue; // any terms that equal p1_subs_minusC will be reduced in absorption: A + A~B + AB = A (absorption 2x)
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

WNSTN_FOUNDATIONAL_END_NAMESPACE