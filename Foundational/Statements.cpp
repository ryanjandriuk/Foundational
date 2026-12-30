#include "Statements.h"
#include "Reductions.h"
#include <optional>

FOUNDATIONAL_NAMESPACE_BEGIN

namespace
{
	thread_local ReductionOptions current_reduction_options;

	class ReductionTraceScope
	{
	public:
		explicit ReductionTraceScope(ReductionOptions options)
			: previous_(current_reduction_options)
		{
			current_reduction_options = options;
		}

		~ReductionTraceScope()
		{
			current_reduction_options = previous_;
		}

	private:
		ReductionOptions previous_;
	};

	using RootSnapshot = std::optional<Node>;

	ReductionInfo ReduceWithin(Node& target, Node& root, ReductionOptions options, RootSnapshot& snapshot);

	class ReductionRunner
	{
	public:
		ReductionRunner(Node& root, ReductionInfo& result, ReductionOptions options, RootSnapshot& snapshot)
			: root_(root), result_(result), options_(options), snapshot_(snapshot)
		{}

		template<typename Rule>
		bool Apply(Node& target, Rule rule)
		{
			if (Tracing() && !snapshot_)
			{
				snapshot_.emplace(root_);
			}

			ReductionInfo step = rule(target);
			if (!step.acted)
			{
				return false;
			}

			if (Tracing())
			{
				if (!result_.acted) result_.original = *snapshot_;
				step.original = std::move(*snapshot_);
				step.reduced = root_;
				snapshot_.reset();
				result_.RecordSubstep(std::move(step));
			}
			result_.acted = true;
			return true;
		}

		void ReduceChildren(Node& target)
		{
			for (Node& child : target.subnodes)
			{
				ReductionInfo child_reduction = ReduceWithin(child, root_, options_, snapshot_);
				if (!child_reduction.acted)
				{
					continue;
				}

				if (Tracing())
				{
					if (!result_.acted) result_.original = child_reduction.original;
					result_.RecordSubstep(std::move(child_reduction));
				}
				result_.acted = true;
			}
		}

	private:
		bool Tracing() const { return options_.trace == ReductionTraceMode::Full; }

		Node& root_;
		ReductionInfo& result_;
		ReductionOptions options_;
		RootSnapshot& snapshot_;
	};
}

namespace detail
{
	bool ReductionTraceEnabled()
	{
		return current_reduction_options.trace == ReductionTraceMode::Full;
	}

	ReductionOptions CurrentReductionOptions()
	{
		return current_reduction_options;
	}
}

namespace
{
	using BoundObjectPair = std::pair<std::wstring, std::wstring>;
	using BoundObjectPairs = std::vector<BoundObjectPair>;

	std::optional<std::size_t> FindBinding(
		const BoundObjectPairs& bindings,
		const std::wstring& object_name,
		bool use_left_name)
	{
		for (std::size_t i = bindings.size(); i > 0; --i)
		{
			const BoundObjectPair& binding = bindings[i - 1];
			const std::wstring& bound_name = use_left_name ? binding.first : binding.second;
			if (bound_name == object_name)
			{
				return i - 1;
			}
		}
		return std::nullopt;
	}

	bool StructurallyEqual(
		const Node& lhs,
		const Node& rhs,
		BoundObjectPairs& bindings);

	bool OrderedChildrenEqual(
		const Node& lhs,
		const Node& rhs,
		BoundObjectPairs& bindings)
	{
		for (std::size_t i = 0; i < lhs.subnodes.size(); ++i)
		{
			if (!StructurallyEqual(lhs.subnodes[i], rhs.subnodes[i], bindings))
			{
				return false;
			}
		}
		return true;
	}

	bool UnorderedChildrenEqual(
		const Node& lhs,
		const Node& rhs,
		BoundObjectPairs& bindings)
	{
		std::vector<bool> matched(rhs.subnodes.size(), false);
		for (const Node& lhs_child : lhs.subnodes)
		{
			bool found_match = false;
			for (std::size_t i = 0; i < rhs.subnodes.size(); ++i)
			{
				if (!matched[i] && StructurallyEqual(lhs_child, rhs.subnodes[i], bindings))
				{
					matched[i] = true;
					found_match = true;
					break;
				}
			}
			if (!found_match)
			{
				return false;
			}
		}
		return true;
	}

	bool StructurallyEqual(
		const Node& lhs,
		const Node& rhs,
		BoundObjectPairs& bindings)
	{
		if (lhs.type != rhs.type || lhs.subnodes.size() != rhs.subnodes.size())
		{
			return false;
		}

		switch (lhs.type)
		{
			case NodeType::None:
				return true;

			case NodeType::ArbitraryProposition:
				return lhs.data == rhs.data || lhs.PropName() == rhs.PropName();

			case NodeType::Object:
			{
				const std::wstring& lhs_name = lhs.GetObjectName();
				const std::wstring& rhs_name = rhs.GetObjectName();
				const auto lhs_binding = FindBinding(bindings, lhs_name, true);
				const auto rhs_binding = FindBinding(bindings, rhs_name, false);
				if (lhs_binding || rhs_binding)
				{
					return lhs_binding && rhs_binding && lhs_binding == rhs_binding;
				}
				return lhs_name == rhs_name;
			}

			case NodeType::UniversalQuantifier:
			case NodeType::ExistentialQuantifier:
				if (lhs.subnodes.size() != 2
					|| !lhs.GetQuantObject().IsObject()
					|| !rhs.GetQuantObject().IsObject())
				{
					return false;
				}
				bindings.emplace_back(
					lhs.GetQuantObjectName(),
					rhs.GetQuantObjectName());
				{
					const bool equal = StructurallyEqual(
						lhs.GetQuantifiedStatement(),
						rhs.GetQuantifiedStatement(),
						bindings);
					bindings.pop_back();
					return equal;
				}

			case NodeType::ArbitraryPropositionalFunction:
				return lhs.GetPropFuncName() == rhs.GetPropFuncName()
					&& OrderedChildrenEqual(lhs, rhs, bindings);

			case NodeType::BooleanAnd:
			case NodeType::BooleanOr:
			case NodeType::BooleanEquivalent:
				return UnorderedChildrenEqual(lhs, rhs, bindings);

			case NodeType::BooleanNot:
			case NodeType::BooleanImplies:
				return OrderedChildrenEqual(lhs, rhs, bindings);
		}

		return false;
	}
}

namespace
{
	int CompareNodes(const Node& lhs, const Node& rhs)
	{
		if (lhs.type != rhs.type)
		{
			return static_cast<int>(lhs.type) < static_cast<int>(rhs.type) ? -1 : 1;
		}

		const auto compare_string = [](const std::wstring& first, const std::wstring& second)
		{
			if (first == second) return 0;
			return first < second ? -1 : 1;
		};

		int comparison = 0;
		switch (lhs.type)
		{
			case NodeType::ArbitraryProposition:
				comparison = compare_string(lhs.PropName(), rhs.PropName());
				break;
			case NodeType::ArbitraryPropositionalFunction:
				comparison = compare_string(lhs.GetPropFuncName(), rhs.GetPropFuncName());
				break;
			case NodeType::Object:
				comparison = compare_string(lhs.GetObjectName(), rhs.GetObjectName());
				break;
			default:
				break;
		}
		if (comparison != 0)
		{
			return comparison;
		}

		if (lhs.subnodes.size() != rhs.subnodes.size())
		{
			return lhs.subnodes.size() < rhs.subnodes.size() ? -1 : 1;
		}
		for (std::size_t i = 0; i < lhs.subnodes.size(); ++i)
		{
			comparison = CompareNodes(lhs.subnodes[i], rhs.subnodes[i]);
			if (comparison != 0)
			{
				return comparison;
			}
		}
		return 0;
	}
}

namespace
{
	void HashCombine(std::size_t& seed, std::size_t value)
	{
		constexpr std::size_t golden_ratio =
			static_cast<std::size_t>(0x9e3779b97f4a7c15ULL);
		seed ^= value + golden_ratio + (seed << 6) + (seed >> 2);
	}

	std::optional<std::size_t> BoundObjectIndex(
		const std::vector<std::wstring>& bindings,
		const std::wstring& object_name)
	{
		for (std::size_t i = bindings.size(); i > 0; --i)
		{
			if (bindings[i - 1] == object_name)
			{
				return bindings.size() - i;
			}
		}
		return std::nullopt;
	}

	std::size_t StructuralHash(
		const Node& node,
		std::vector<std::wstring>& bindings)
	{
		std::size_t seed = std::hash<int>{}(static_cast<int>(node.type));
		HashCombine(seed, node.subnodes.size());

		switch (node.type)
		{
			case NodeType::None:
				return seed;

			case NodeType::ArbitraryProposition:
				HashCombine(seed, std::hash<std::wstring>{}(node.PropName()));
				return seed;

			case NodeType::Object:
			{
				const auto binding = BoundObjectIndex(
					bindings,
					node.GetObjectName());
				if (binding)
				{
					HashCombine(seed, 0xB01D);
					HashCombine(seed, *binding);
				}
				else
				{
					HashCombine(seed, 0xF4EE);
					HashCombine(
						seed,
						std::hash<std::wstring>{}(node.GetObjectName()));
				}
				return seed;
			}

			case NodeType::UniversalQuantifier:
			case NodeType::ExistentialQuantifier:
				if (node.subnodes.size() == 2
					&& node.subnodes[0].IsObject())
				{
					bindings.push_back(node.subnodes[0].GetObjectName());
					HashCombine(
						seed,
						StructuralHash(node.subnodes[1], bindings));
					bindings.pop_back();
					return seed;
				}
				break;

			case NodeType::ArbitraryPropositionalFunction:
				HashCombine(
					seed,
					std::hash<std::wstring>{}(node.GetPropFuncName()));
				for (const Node& child : node.subnodes)
				{
					HashCombine(seed, StructuralHash(child, bindings));
				}
				return seed;

			case NodeType::BooleanAnd:
			case NodeType::BooleanOr:
			case NodeType::BooleanEquivalent:
			{
				std::vector<std::size_t> child_hashes;
				child_hashes.reserve(node.subnodes.size());
				for (const Node& child : node.subnodes)
				{
					child_hashes.push_back(StructuralHash(child, bindings));
				}
				std::sort(child_hashes.begin(), child_hashes.end());
				for (std::size_t child_hash : child_hashes)
				{
					HashCombine(seed, child_hash);
				}
				return seed;
			}

			case NodeType::BooleanNot:
			case NodeType::BooleanImplies:
				break;
		}

		for (const Node& child : node.subnodes)
		{
			HashCombine(seed, StructuralHash(child, bindings));
		}
		return seed;
	}
}

std::size_t NodeHashFn::operator()(const Node& node) const
{
	std::vector<std::wstring> bindings;
	return StructuralHash(node, bindings);
}
bool operator==(const Node& lhs, const Node& rhs)
{
	BoundObjectPairs bindings;
	return StructurallyEqual(lhs, rhs, bindings);
}

bool operator<(const Node& lhs, const Node& rhs)
{
	return CompareNodes(lhs, rhs) < 0;
}

std::uint64_t Node::unique_int = 0;

namespace
{
	ReductionInfo ReduceWithin(Node& target, Node& root, ReductionOptions options, RootSnapshot& snapshot)
	{
		ReductionInfo info;
		ReductionRunner runner(root, info, options, snapshot);
		runner.ReduceChildren(target);

		bool was_reduced;
		do
		{
			was_reduced = false;
			if (target.IsBooleanOperation())
			{
				was_reduced |= runner.Apply(target, ReduceDoubleNegation);
				was_reduced |= runner.Apply(target, ReduceAssociativity);
				was_reduced |= runner.Apply(target, ReduceIdentity);
				was_reduced |= runner.Apply(target, ReduceAnnulment);
				was_reduced |= runner.Apply(target, ReduceIdempotence);
				was_reduced |= runner.Apply(target, ReduceComplement);

				if (runner.Apply(target, ReduceDeMorgan))
				{
					was_reduced = true;
					runner.ReduceChildren(target);
				}

				was_reduced |= runner.Apply(target, ReduceSingularAbsorption);
				was_reduced |= runner.Apply(target, ReduceGroupAbsorption);
				was_reduced |= runner.Apply(target, ReducePredistributiveAbsorption);
				was_reduced |= runner.Apply(target, ReduceRedundancy);

				if (runner.Apply(target, ReduceQuantifierNegation))
				{
					was_reduced = true;
					runner.ReduceChildren(target);
				}

				if (runner.Apply(target, ReduceCompoundQuantifiers))
				{
					was_reduced = true;
					runner.ReduceChildren(target);
				}
			}

			if (target.IsQuantifier())
			{
				was_reduced |= runner.Apply(target, ReduceQuantifierIndependence);
				was_reduced |= runner.Apply(target, ReduceQuantifiedIdempotence);
				was_reduced |= runner.Apply(target, ReduceQuantifiedAbsorption);
				was_reduced |= runner.Apply(target, ReduceQuantifiedAnnulment);
			}

			if (runner.Apply(target, ExpandImplication))
			{
				was_reduced = true;
				runner.ReduceChildren(target);
			}

			if (runner.Apply(target, ExpandEquivalence))
			{
				was_reduced = true;
				runner.ReduceChildren(target);
			}

			if (target.IsAND() && !was_reduced && runner.Apply(target, DistributeAnds))
			{
				was_reduced = true;
				runner.ReduceChildren(target);
			}
		} while (was_reduced);

		if (info.acted && options.trace == ReductionTraceMode::Full)
		{
			info.reduced = root;
		}
		return info;
	}
}

ReductionInfo Node::Reduce(Node& original, ReductionOptions options)
{
	ReductionTraceScope trace_scope(options);
	RootSnapshot snapshot;
	ReductionInfo info = ReduceWithin(*this, original, options, snapshot);
	if (!info.acted && options.trace == ReductionTraceMode::Full)
	{
		info.original = original;
		info.reduced = original;
	}
	return info;
}

ReductionInfo Node::Reduce(ReductionOptions options)
{
	return Reduce(*this, options);
}

Context Node::GatherContext() const
{
	Context context;
	if (IsQuantifier())
		context.insert(GetQuantObject());

	if (IsPropFunc())
	{
		for (const Node& obj : GetPropFuncParameters())
			context.insert(obj);
	}

	for (const Node& subnode : subnodes)
	{
		context.merge(subnode.GatherContext());
	}

	return context;
}

std::set<Object> Node::QuantifiedObjects() const
{
	std::set<Object> objects;
	if (IsQuantifier())
		objects.insert(GetQuantObject());

	for (const Node& subnode : subnodes)
	{
		objects.merge(subnode.QuantifiedObjects());
	}

	return objects;
}

void Node::SetQuantifiedObject(Node x)
{
	if (!IsQuantifier() || !x.IsObject())
	{
		throw std::invalid_argument("SetQuantifiedObject requires a quantifier and an object.");
	}

	GetQuantifiedStatement().SetQuantifiedObject(x, Object(GetQuantObject()));
	GetQuantObject() = x;
}

void Node::SetQuantifiedObject(Node x, Node obj_to_replace)
{
	if (IsQuantifier() && GetQuantObject() == obj_to_replace)
	{
		return;
	}

	if (IsObject() && (*this == obj_to_replace))
	{
		*this = x;
		return;
	}
	for (Node& subnode : subnodes)
	{
		subnode.SetQuantifiedObject(x, obj_to_replace);
	}
}

QuantifierStatementInfo Node::GetQuantifierStatementInfo()
{
	if (!IsQuantifier())
	{
		throw std::logic_error("Cannot inspect quantifier information on a non-quantifier Node.");
	}

	QuantifierStatementInfo info;

	info.quantified_statement = this;

	while (info.quantified_statement->IsQuantifier())
	{
		info.quant_types.insert_or_assign(info.quantified_statement->GetQuantObject(), info.quantified_statement->type);

		info.quantified_statement = &info.quantified_statement->GetQuantifiedStatement();
	}

	return info;
}

FOUNDATIONAL_NAMESPACE_END
