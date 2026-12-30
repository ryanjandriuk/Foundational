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
