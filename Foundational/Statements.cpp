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

	class ReductionRunner
	{
	public:
		ReductionRunner(Node& root, ReductionInfo& result, ReductionOptions options)
			: root_(root), result_(result), options_(options)
		{}

		template<typename Rule>
		bool Apply(Node& target, Rule rule)
		{
			std::optional<Node> before;
			if (Tracing())
			{
				before.emplace(root_);
			}

			ReductionInfo step = rule(target);
			if (!step.acted)
			{
				return false;
			}

			result_.acted = true;
			if (Tracing())
			{
				step.original = std::move(*before);
				step.reduced = root_;
				result_.RecordSubstep(std::move(step));
			}
			return true;
		}

		void ReduceChildren(Node& target)
		{
			for (Node& child : target.subnodes)
			{
				ReductionInfo child_reduction = child.Reduce(root_, options_);
				if (!child_reduction.acted)
				{
					continue;
				}

				result_.acted = true;
				if (Tracing())
				{
					child_reduction.reduced = root_;
					result_.RecordSubstep(std::move(child_reduction));
				}
			}
		}

	private:
		bool Tracing() const { return options_.trace == ReductionTraceMode::Full; }

		Node& root_;
		ReductionInfo& result_;
		ReductionOptions options_;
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
				return lhs.PropName() == rhs.PropName();

			case NodeType::Object:
			{
				const std::wstring lhs_name = lhs.GetObjectName();
				const std::wstring rhs_name = rhs.GetObjectName();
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

ReductionInfo Node::Reduce(Node& original, ReductionOptions options)
{
	ReductionTraceScope trace_scope(options);
	ReductionInfo info;
	info.type = ReductionType::NONE;
	if (options.trace == ReductionTraceMode::Full)
	{
		info.original = original;
	}

	ReductionRunner runner(original, info, options);
	runner.ReduceChildren(*this);

	bool was_reduced;
	do
	{
		was_reduced = false;
		if (IsBooleanOperation())
		{
			was_reduced |= runner.Apply(*this, BA_REDUCTION_DoubleNegation);
			was_reduced |= runner.Apply(*this, BA_REDUCTION_GatherAssociativity);
			was_reduced |= runner.Apply(*this, BA_REDUCTION_Identity);
			was_reduced |= runner.Apply(*this, BA_REDUCTION_Annulment);
			was_reduced |= runner.Apply(*this, BA_REDUCTION_Idempotent);
			was_reduced |= runner.Apply(*this, BA_REDUCTION_Complement);

			if (runner.Apply(*this, BA_REDUCTION_DeMorgans))
			{
				was_reduced = true;
				runner.ReduceChildren(*this);
			}

			was_reduced |= runner.Apply(*this, BA_REDUCTION_SingularAbsorption);
			was_reduced |= runner.Apply(*this, BA_REDUCTION_GroupAbsorption);
			was_reduced |= runner.Apply(*this, BA_REDUCTION_PredistributiveAbsorption);
			was_reduced |= runner.Apply(*this, BA_REDUCTION_Redundancy);

			if (runner.Apply(*this, BA_REDUCTION_NegationOfQuantifier))
			{
				was_reduced = true;
				runner.ReduceChildren(*this);
			}

			if (runner.Apply(*this, BA_REDUCTION_CompoundQuantifiers))
			{
				was_reduced = true;
				runner.ReduceChildren(*this);
			}
		}

		if (IsQuantifier())
		{
			was_reduced |= runner.Apply(*this, QUANT_REDUCTION_Independence);
			was_reduced |= runner.Apply(*this, QUANT_REDUCTION_Idempotent);
			was_reduced |= runner.Apply(*this, QUANT_REDUCTION_Absorption);
			was_reduced |= runner.Apply(*this, QUANT_REDUCTION_Annulment);
		}

		if (runner.Apply(*this, DEF_LogicalImplication))
		{
			was_reduced = true;
			runner.ReduceChildren(*this);
		}

		if (runner.Apply(*this, DEF_LogicalEquivalence))
		{
			was_reduced = true;
			runner.ReduceChildren(*this);
		}

		if (IsAND() && !was_reduced && runner.Apply(*this, BA_REDUCTION_DistributeAnds))
		{
			was_reduced = true;
			runner.ReduceChildren(*this);
		}
	} while (was_reduced);

	if (options.trace == ReductionTraceMode::Full)
	{
		info.reduced = original;
	}
	return info;
}

ReductionInfo Node::Reduce(ReductionOptions options)
{
	return Reduce(*this, options);
}

void Node::LogReduce(Node& orig)
{
	for (Node& subnode : subnodes)
		subnode.LogReduce(orig);

	bool was_reduced;
	do
	{
		ReductionInfo info;
		was_reduced = false;
		if (IsBooleanOperation())
		{
			if (BA_REDUCTION_DoubleNegation(*this).acted) { was_reduced = true; std::wcout << "Double Negation\t\t" << orig  << '\n'; }

			if (BA_REDUCTION_GatherAssociativity(*this).acted) { was_reduced = true; std::wcout << "Gather Associativity\t" << orig << '\n'; }

			if (BA_REDUCTION_Identity(*this).acted) { was_reduced = true; std::wcout << "Identity\t\t" << orig << '\n'; }

			if (BA_REDUCTION_Annulment(*this).acted) { was_reduced = true; std::wcout << "Annulment\t\t" << orig << '\n'; }

			if (BA_REDUCTION_Idempotent(*this).acted) { was_reduced = true; std::wcout << "Idempotent\t\t" << orig << '\n'; }

			if (BA_REDUCTION_Complement(*this).acted) { was_reduced = true; std::wcout << "Complement\t\t" << orig << '\n'; }

			if (BA_REDUCTION_DeMorgans(*this).acted)
			{
				was_reduced = true; std::wcout << "DeMorgans\t\t" << orig << '\n';

				for (Node& subnode : subnodes)
					subnode.LogReduce(orig);
			}

			if (BA_REDUCTION_SingularAbsorption(*this).acted) { was_reduced = true; std::wcout << "Absorption\t\t" << orig << '\n'; }

			if (BA_REDUCTION_GroupAbsorption(*this).acted) { was_reduced = true; std::wcout << "Absorption\t\t" << orig << '\n'; }
			
			if (BA_REDUCTION_PredistributiveAbsorption(*this).acted) { was_reduced = true; std::wcout << "Absorption\t\t" << orig << '\n'; }

			if (BA_REDUCTION_Redundancy(*this).acted) { was_reduced = true; std::wcout << "Redundancy\t\t" << orig << '\n'; }

			if (BA_REDUCTION_Cleanup(*this)) { was_reduced = true; std::wcout << "Cleanup\t\t" << orig << '\n'; }

			if (BA_REDUCTION_NegationOfQuantifier(*this).acted)
			{
				was_reduced = true; std::wcout << "Negate Quantifier\t" << orig << '\n';

				for (Node& subnode : subnodes)
					subnode.LogReduce(orig);
			}

			if (BA_REDUCTION_CompoundQuantifiers(*this).acted)
			{
				was_reduced = true; std::wcout << "Compound Quantifiers\t" << orig << '\n';

				for (Node& subnode : subnodes)
					subnode.LogReduce(orig);
			}

		}
		if (IsQuantifier())
		{
			if (QUANT_REDUCTION_Independence(*this).acted) { was_reduced = true; std::wcout << "Independence\t\t" << orig << '\n'; }
			if (QUANT_REDUCTION_Idempotent(*this).acted) { was_reduced = true; std::wcout << "Idempotent\t\t" << orig << '\n'; }
			if (QUANT_REDUCTION_Absorption(*this).acted) { was_reduced = true; std::wcout << "Absorption\t\t" << orig << '\n'; }
			if (QUANT_REDUCTION_Annulment(*this).acted) { was_reduced = true; std::wcout << "Annulment\t\t" << orig << '\n'; }
			//if (QUANT_REDUCTION_Complement(*this).acted) { was_reduced = true; std::wcout << "Complement\t\t" << orig << '\n'; }

		}


		if (DEF_LogicalImplication(*this).acted)
		{
			was_reduced = true;  std::wcout << "Logical Implication\t" << orig << '\n';

			for (Node& subnode : subnodes)
				subnode.LogReduce(orig);
		}

		if (DEF_LogicalEquivalence(*this).acted)
		{
			was_reduced = true;  std::wcout << "Logical Equivalence\t" << orig << '\n';

			for (Node& subnode : subnodes)
				subnode.LogReduce(orig);
		}



		// ONLY DO THIS IF WE HAVE NO MORE UNDISTRIBUTED STEPS TO MAKE //
		if (IsAND() && !was_reduced)
		{
			if (BA_REDUCTION_DistributeAnds(*this).acted)
			{

				was_reduced = true; std::wcout << "Distribute\t\t" << orig << '\n';

				for (Node& subnode : subnodes)
					subnode.LogReduce(orig);
			}
		}

	} while (was_reduced);
}

Context Node::GatherContext() const
{
	Context context;
	if (IsQuantifier())
		context.insert(GetQuantObject());

	if (IsPropFunc())
	{
		auto params = GetPropFuncParameters();
		for (auto& obj : params)
			context.insert(obj);
	}

	for (const Node& subnode : subnodes)
	{
		Context subnode_context = subnode.GatherContext();
		for (auto obj : subnode_context)
		{
			context.insert(obj);
		}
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
		for (auto obj : subnode.QuantifiedObjects())
		{
			objects.insert(obj);
		}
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
	// A nested quantifier that binds the same object shadows the object we
	// are replacing. Its body belongs to that inner binding, so traversing
	// into it would turn an alpha-renaming of an outer quantifier into a
	// semantic change.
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

void Node::GenerativeStep(Node& orig)
{
	Context cxt = orig.GatherContext();

	for (Node& subnode : subnodes)
		subnode.GenerativeStep(orig, cxt);

	if (IsQuantifier())
	{
		//if (QUANT_GenerativeStep(*this, cxt)) { std::wcout << "Generative Step:\t" << orig << '\n'; }
	}
}

void Node::GenerativeStep(Node& orig, const Context& cxt)
{
	for (Node& subnode : subnodes)
		subnode.GenerativeStep(orig, cxt);

	if (IsQuantifier())
	{
		//if (QUANT_GenerativeStep(*this, cxt)) { std::wcout << "Generative Step:\t" << orig << '\n'; }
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
		info.num_existentials += info.quantified_statement->IsExistentialQuant();
		info.num_universals += info.quantified_statement->IsUniversalQuant();
		// the innermost binding of an object is the one that applies to the statement
		info.quant_types.insert_or_assign(info.quantified_statement->GetQuantObject(), info.quantified_statement->type);

		info.quantified_statement = &info.quantified_statement->GetQuantifiedStatement();
	}

	return info;
}

FOUNDATIONAL_NAMESPACE_END
