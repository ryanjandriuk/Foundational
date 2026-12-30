#include "StatementUtil.h"

FOUNDATIONAL_NAMESPACE_BEGIN

bool NodeIsFalse(const Node& input)
{
    const Node* node = &input;
	int not_count = 0;
	while (node->type == NodeType::BooleanNot)
	{
		node = &node->subnodes[0];
		not_count++;
	}
	if (node->type == NodeType::ArbitraryProposition)
	{
		if (node->PropName() == TruthName)
		{
			return (not_count % 2) == 1;
		}
		else if (node->PropName() == FalsityName)
		{
			return (not_count % 2) == 0;
		}
	}
	// an empty OR is false, an empty AND is true
	if (node->subnodes.empty() && (node->IsOR() || node->IsAND()))
	{
		return node->IsOR() == ((not_count % 2) == 0);
	}

	return false; // can't be sure
}
bool NodeIsTrue(const Node& input)
{
    const Node* node = &input;
	int not_count = 0;
	while (node->type == NodeType::BooleanNot)
	{
		node = &node->subnodes[0];
		not_count++;
	}
	if (node->type == NodeType::ArbitraryProposition)
	{
		if (node->PropName() == TruthName)
		{
			return (not_count % 2) == 0;
		}
		else if (node->PropName() == FalsityName)
		{
			return (not_count % 2) == 1;
		}
	}
	// an empty OR is false, an empty AND is true
	if (node->subnodes.empty() && (node->IsOR() || node->IsAND()))
	{
		return node->IsAND() == ((not_count % 2) == 0);
	}

	return false; // can't be sure
}
bool IsOppositeOf(const Node& lhs_input, const Node& rhs_input)
{
    const Node* lhs = &lhs_input;
    const Node* rhs = &rhs_input;
	int lhs_nots = 0, rhs_nots = 0;
	
	while (lhs->type == NodeType::BooleanNot)
	{
		lhs = &lhs->subnodes[0];
		lhs_nots++;
	}

	while (rhs->type == NodeType::BooleanNot)
	{
		rhs = &rhs->subnodes[0];
		rhs_nots++;
	}

	return (*lhs == *rhs) && ((lhs_nots % 2) != (rhs_nots % 2));
}
bool IsSameAs(const Node& lhs_input, const Node& rhs_input)
{
    const Node* lhs = &lhs_input;
    const Node* rhs = &rhs_input;
	int lhs_nots = 0, rhs_nots = 0;

	while (lhs->type == NodeType::BooleanNot)
	{
		lhs = &lhs->subnodes[0];
		lhs_nots++;
	}

	while (rhs->type == NodeType::BooleanNot)
	{
		rhs = &rhs->subnodes[0];
		rhs_nots++;
	}

	return (*lhs == *rhs) && ((lhs_nots % 2) == (rhs_nots % 2));
}
bool IsSameBoolean(const Node& lhs, const Node& rhs)
{
	return (NodeIsFalse(lhs) && NodeIsFalse(rhs)) || (NodeIsTrue(lhs) && NodeIsTrue(rhs));
}

bool CheckForObj(const Node& node, const Object& obj)
{
	if (node.IsQuantifier() && node.GetQuantObject() == obj)
	{
		return true;
	}
	if (node.IsPropFunc())
	{
		for (auto p : node.GetPropFuncParameters())
		{
			if (p == obj)
				return true;
		}
	}

	for (const Node& subnode : node.subnodes)
	{
		if (CheckForObj(subnode, obj))
		{
			return true;
		}
	}

	return false;
}

bool AllOfQuantType(const Context& objects, const QuantifierStatementInfo& info, NodeType quant_type)
{
	if ((quant_type != NodeType::ExistentialQuantifier) && (quant_type != NodeType::UniversalQuantifier))
	{
		throw std::invalid_argument("Expected a universal or existential quantifier type.");
	}
	for (const Object& n : objects)
	{
		if (!info.quant_types.contains(n)) continue;
		if (info.quant_types.at(n) != quant_type)
		{
			return false;
		}
	}
	return true;
}

bool ObjectsDirectlyInteract(const Node& o1, const Node& o2, const Node& statement)
{
	if (statement.IsPropFunc())
	{
		auto params = statement.GetPropFuncParameters();
		return VectorContains(params, o1) && VectorContains(params, o2);
	}

	for (const auto& subnode : statement.subnodes)
	{
		if (ObjectsDirectlyInteract(o1, o2, subnode))
		{
			return true;
		}
	}

	return false;
}

// TODO:
bool QuantifiersCommute(const Node& x)
{
	if (!x.IsQuantifier() || !x.GetQuantifiedStatement().IsQuantifier())
	{
		throw std::invalid_argument("Quantifier commutativity requires two nested quantifiers.");
	}

	if (x.type == x.GetQuantifiedStatement().type) return true;


	return false;
}

namespace
{
	// A model whose truth values are derived from names and a seed, so that it
	// covers any statement without having to list its symbols first.
	class SmallModel
	{
	public:
		SmallModel(std::size_t seed, std::size_t domain_size)
			: m_seed(seed), m_domain_size(domain_size)
		{}

		bool Evaluate(const Node& node)
		{
			switch (node.type)
			{
				case NodeType::ArbitraryProposition:
					if (NodeIsTrue(node)) return true;
					if (NodeIsFalse(node)) return false;
					return Mix(HashName(node.GetPropData().name)) & 1;

				case NodeType::ArbitraryPropositionalFunction:
				{
					std::size_t hash = HashName(node.GetPropFuncData().name);
					for (const Node& parameter : node.subnodes)
					{
						hash = Mix(hash) + ValueOf(parameter.GetObjectData().name);
					}
					return Mix(hash) & 1;
				}

				case NodeType::BooleanNot:
					return !Evaluate(node.subnodes[0]);

				case NodeType::BooleanAnd:
				case NodeType::BooleanOr:
					for (const Node& subnode : node.subnodes)
					{
						if (Evaluate(subnode) == node.IsOR()) return node.IsOR();
					}
					return node.IsAND();

				case NodeType::BooleanImplies:
					return !Evaluate(node.subnodes[0]) || Evaluate(node.subnodes[1]);

				case NodeType::BooleanEquivalent:
					return Evaluate(node.subnodes[0]) == Evaluate(node.subnodes[1]);

				case NodeType::UniversalQuantifier:
				case NodeType::ExistentialQuantifier:
				{
					bool result = node.IsUniversalQuant();
					m_bindings.push_back({ &node.GetQuantObject().GetObjectData().name, 0 });
					for (std::size_t element = 0; element < m_domain_size; ++element)
					{
						m_bindings.back().second = element;
						if (Evaluate(node.GetQuantifiedStatement()) != result)
						{
							result = !result;
							break;
						}
					}
					m_bindings.pop_back();
					return result;
				}

				default:
					return false; // not a statement, so any fixed value will do
			}
		}

	private:
		std::size_t HashName(const std::wstring& name) const
		{
			return std::hash<std::wstring>{}(name) ^ m_seed;
		}

		static std::size_t Mix(std::size_t value)
		{
			std::uint64_t bits = value;
			bits = (bits ^ (bits >> 30)) * 0xbf58476d1ce4e5b9ULL;
			bits = (bits ^ (bits >> 27)) * 0x94d049bb133111ebULL;
			return static_cast<std::size_t>(bits ^ (bits >> 31));
		}

		std::size_t ValueOf(const std::wstring& object_name) const
		{
			for (auto binding = m_bindings.rbegin(); binding != m_bindings.rend(); ++binding)
			{
				if (*binding->first == object_name) return binding->second;
			}
			return Mix(HashName(object_name)) % m_domain_size;
		}

		std::size_t m_seed;
		std::size_t m_domain_size;
		std::vector<std::pair<const std::wstring*, std::size_t>> m_bindings;
	};
}

bool HasCounterexample(const Node& statement, bool value)
{
	constexpr std::size_t model_count = 16;
	for (std::size_t i = 0; i < model_count; ++i)
	{
		SmallModel model(0x9e3779b9u * (i + 1), 1 + i % 2);
		if (model.Evaluate(statement) != value) return true;
	}
	return false;
}

Node LiteralNegationOf(const Node& x)
{
	if (x.IsNOT())
	{
		return x.subnodes[0];
	}
	return NOT(x);
}

NodeType OppositeType(NodeType x)
{
	if (x == NodeType::BooleanAnd) return NodeType::BooleanOr;
	if (x == NodeType::BooleanOr) return NodeType::BooleanAnd;
	throw std::invalid_argument("Only BooleanAnd and BooleanOr have opposite types.");
}

template<typename T>
inline bool VectorContains(const std::vector<T>& vec, const T& o)
{
	return std::find(vec.begin(), vec.end(), o) != vec.end();
}


FOUNDATIONAL_NAMESPACE_END
