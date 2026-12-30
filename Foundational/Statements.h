#pragma once
#include "FoundationalBase.h"
#include "NodeData.h"
#include <unordered_map>


FOUNDATIONAL_NAMESPACE_BEGIN

enum class NodeType
{
	None,								// an empty or moved-from node
	ArbitraryProposition,				// has no subnodes
	BooleanAnd,							// has any number of subnodes in any arrangement
	BooleanOr,							// has any number of subnodes in any arrangement
	BooleanNot,							// has one subnode
	BooleanImplies,						// has two subnodes, [0] => [1]
	BooleanEquivalent,					// has two subnodes, [0] == [1]
	UniversalQuantifier,				// has two subnodes, the quantified obj and the quantified prop. func. of the given object
	ExistentialQuantifier,				// has two subnodes, the quantified obj and the quantified prop. func. of the given object
	ArbitraryPropositionalFunction,		// has any number of subnodes in a specific arrangement
	Object								// has no subnodes
};

enum class ReductionTraceMode
{
	None,
	Full
};

struct ReductionOptions
{
	ReductionTraceMode trace = ReductionTraceMode::Full;
};

namespace detail
{
	bool ReductionTraceEnabled();
	ReductionOptions CurrentReductionOptions();

	// Braced lists can only copy their elements; this moves them.
	template<typename... Ts>
	std::vector<Node> MakeNodes(Ts&&... nodes);
}

typedef std::set<Object> Context;

struct ExpressionSize
{
	friend bool operator>(const ExpressionSize& a, const ExpressionSize& b)
	{
		if (a.Depth() > b.Depth())
		{
			return true;
		}
		else if (a.Depth() == b.Depth())
		{
			return a.Width() > b.Width();
		}
		return false;
	}

	std::size_t Depth() const { return m_size.size(); }
	std::size_t Width() const
	{ 
		std::size_t width = 0;
		for (std::uint32_t i : m_size)
		{
			width += i;
		}
		return width;
	}

	std::wstring ToString() const
	{
		std::wstring str = L"(";
		for (std::size_t i = 0; i < m_size.size(); ++i)
		{
			if (i != 0)
			{
				str += L", ";
			}
			str += std::to_wstring(m_size[i]);
		}
		str += L')';
		return str;
	}
	std::uint32_t& operator[](std::size_t ix)
	{
		while (ix >= m_size.size())
		{
			m_size.push_back(0);
		}

		return m_size.at(ix);
	}

	std::vector<std::uint32_t> m_size;
};


class Node
{
public:
	NodeType type;
	Ref<NodeData> data;
	std::vector<Node> subnodes;

	Node()
		: type(NodeType::None)
		, data(CreateRef<NodeData>())
	{}

	// Copies are deep: every node owns its own data.
	Node(const Node& other)
		: type(other.type)
		, data(other.CopyData())
		, subnodes(other.subnodes)
	{}

	// A moved-from node is of type None and has no subnodes.
	Node(Node&& other) noexcept
		: type(std::exchange(other.type, NodeType::None))
		, data(std::move(other.data))
		, subnodes(std::move(other.subnodes))
	{}

	Node(NodeType _type, std::vector<Node> _subnodes, Ref<NodeData> _data)
		: type(_type)
		, data(std::move(_data))
		, subnodes(std::move(_subnodes))
	{}

	Node(NodeType _type, std::vector<Node> _subnodes)
		: Node(_type, std::move(_subnodes), CreateRef<NodeData>())
	{}

	ReductionInfo Reduce(Node& original, ReductionOptions options = {});
	ReductionInfo Reduce(ReductionOptions options = {});

	bool ExistsWithin(const std::vector<Node>& nodes) const
	{
		for (int i = 0; i < nodes.size(); i++)
		{
			if (nodes[i] == *this)
			{
				return true;
			}
		}
		return false;
	}
	std::wstring PropName() const
	{
		return GetPropData().name;
	}
	ArbitraryPropositionData& GetPropData()
	{
		if (!IsAtomicProp())
		{
			throw std::logic_error("Node is not an arbitrary proposition.");
		}
		return *static_cast<ArbitraryPropositionData*>(data.get());
	}
	const ArbitraryPropositionData& GetPropData() const
	{
		if (!IsAtomicProp())
		{
			throw std::logic_error("Node is not an arbitrary proposition.");
		}
		return *static_cast<const ArbitraryPropositionData*>(data.get());
	}

	std::wstring GetPropFuncName() const
	{
		return GetPropFuncData().name;
	}
	const std::vector<Node>& GetPropFuncParameters() const
	{
		GetPropFuncData();
		return subnodes;
	}
	ArbitraryPropositionalFunctionData& GetPropFuncData()
	{
		if (!IsPropFunc())
		{
			throw std::logic_error("Node is not a propositional function.");
		}
		return *static_cast<ArbitraryPropositionalFunctionData*>(data.get());
	}
	const ArbitraryPropositionalFunctionData& GetPropFuncData() const
	{
		if (!IsPropFunc())
		{
			throw std::logic_error("Node is not a propositional function.");
		}
		return *static_cast<const ArbitraryPropositionalFunctionData*>(data.get());
	}

	std::wstring GetObjectName() const
	{
		return GetObjectData().name;
	}
	ObjectData& GetObjectData()
	{
		if (!IsObject())
		{
			throw std::logic_error("Node is not an object.");
		}
		return *static_cast<ObjectData*>(data.get());
	}
	const ObjectData& GetObjectData() const
	{
		if (!IsObject())
		{
			throw std::logic_error("Node is not an object.");
		}
		return *static_cast<const ObjectData*>(data.get());
	}

	std::wstring GetQuantObjectName() const
	{
		return GetQuantObject().GetObjectName();
	}
	Node& GetQuantObject()
	{
		ValidateQuantifier();
		return subnodes[0];
	}
	const Node& GetQuantObject() const
	{
		ValidateQuantifier();
		return subnodes[0];
	}
	const Node& GetQuantifiedStatement() const
	{
		ValidateQuantifier();
		return subnodes[1];
	}
	Node& GetQuantifiedStatement()
	{
		ValidateQuantifier();
		return subnodes[1];
	}

	void ValidateQuantifier() const
	{
		if (!IsQuantifier() || subnodes.size() != 2 || !subnodes[0].IsObject())
		{
			throw std::logic_error("Node is not a well-formed quantifier.");
		}
	}
	Context GatherContext() const;
	std::set<Object> QuantifiedObjects() const;

	// changes all instances of the quantified object to be of x
	// should be called on a quantifier
	void SetQuantifiedObject(Node x);
	void SetQuantifiedObject(Node x, Node obj_to_replace);

	Node GenerateQuantifiedStatement(Node x, Node obj_to_replace)
	{
		Node cpy = Copy();
		cpy.SetQuantifiedObject(x, obj_to_replace);

		return cpy;
	}

	QuantifierStatementInfo GetQuantifierStatementInfo();

	friend bool operator==(const Node& lhs, const Node& rhs);
	friend bool operator<(const Node& lhs, const Node& rhs);
	// TODO: Make these op objects so that associative gathering takes place on expression creation
	friend Node operator+(Node lhs, Node rhs)
	{
		return Node(NodeType::BooleanOr, detail::MakeNodes(std::move(lhs), std::move(rhs)));
	}
	friend Node operator*(Node lhs, Node rhs)
	{
		return Node(NodeType::BooleanAnd, detail::MakeNodes(std::move(lhs), std::move(rhs)));
	}
	friend Node operator!(Node n)
	{
		return Node(NodeType::BooleanNot, detail::MakeNodes(std::move(n)));
	}

	// Taking the argument by value covers copying and moving, and makes it safe
	// to assign a node from one of its own subnodes.
	Node& operator=(Node other) noexcept
	{
		std::swap(type, other.type);
		data.swap(other.data);
		subnodes.swap(other.subnodes);
		return *this;
	}

	Ref<NodeData> CopyData() const
	{
		switch (type)
		{
			case NodeType::ArbitraryProposition:
				return CreateRef<ArbitraryPropositionData>(GetPropData());
			case NodeType::ArbitraryPropositionalFunction:
				return CreateRef<ArbitraryPropositionalFunctionData>(GetPropFuncData());
			case NodeType::Object:
				return CreateRef<ObjectData>(GetObjectData());
		}

		return CreateRef<NodeData>();
	}
	Node Copy() const 
	{
		return *this;
	}

	friend std::wostream& operator<<(std::wostream& os, const Node& node)
	{
		os << node.ToString();
		return os;
	}

	std::wstring ToString() const
	{
		std::wstring str;
		switch (type)
		{
			case NodeType::BooleanAnd:
				if (subnodes.empty()) return TruthName;
				str += L'(' + subnodes[0].ToString();
				for (int i = 1; i < subnodes.size(); i++)
				{
					str += subnodes[i].ToString();
				}
				str += L')';
				break;

			case NodeType::BooleanOr:
				if (subnodes.empty()) return FalsityName;
				str += L'(' + subnodes[0].ToString();
				for (int i = 1; i < subnodes.size(); i++)
				{
					str += L" + " + subnodes[i].ToString();
				}
				str += L')';

				break;

			case NodeType::BooleanNot:
				if (subnodes.size() != 1) throw std::logic_error("BooleanNot requires exactly one operand.");
				str += L'\xac' + subnodes[0].ToString();
				break;

			case NodeType::BooleanImplies:
				if (subnodes.size() != 2) throw std::logic_error("BooleanImplies requires exactly two operands.");
				str += L'(' + subnodes[0].ToString() + L" \x21d2 " + subnodes[1].ToString() + L')';
				break;

			case NodeType::BooleanEquivalent:
				if (subnodes.size() != 2) throw std::logic_error("BooleanEquivalent requires exactly two operands.");
				str += L'(' + subnodes[0].ToString() + L" \x21d4 " + subnodes[1].ToString() + L')';
				break;

			case NodeType::ArbitraryProposition:
				str += PropName();
				break;

			case NodeType::UniversalQuantifier:
				str += L'\x2200' + GetQuantObjectName() + GetQuantifiedStatement().ToString();
				break;

			case NodeType::ExistentialQuantifier:
				str += L'\x2203' + GetQuantObjectName() + GetQuantifiedStatement().ToString();
				break;

			case NodeType::Object:
				str += GetObjectName();
				break;

			case NodeType::ArbitraryPropositionalFunction:
				str += GetPropFuncData().ToString(GetPropFuncName(), subnodes);
				break;


		}

		return str;
	}

	ExpressionSize GetSize() const
	{
		ExpressionSize size;
		size[0] = 1;

		for (const Node& subnode : subnodes)
		{
			ExpressionSize subnode_size = subnode.GetSize();
			for (int i = 0; i < subnode_size.Depth(); i++)
			{
				size[i + 1] += subnode_size[i];
			}
		}

		return size;
	}

	void RemoveSubnode(std::size_t ix)
	{
		subnodes.erase(subnodes.begin() + ix);
	}

	static std::uint64_t unique_int;
	static Node GetUniqueObject()
	{
		Node::unique_int++;
		return Node(NodeType::Object, {}, CreateRef<ObjectData>(std::wstring(L"Obj") + std::to_wstring(Node::unique_int)));
	}

	inline bool IsBooleanOperation() const
	{
		return type == NodeType::BooleanAnd 
			|| type == NodeType::BooleanOr 
			|| type == NodeType::BooleanNot ;
	}
	inline NodeType QuantifierOperation() const 
	{
		if (type == NodeType::ExistentialQuantifier)
		{
			return NodeType::BooleanOr;
		}
		else if(type == NodeType::UniversalQuantifier)
		{
			return NodeType::BooleanAnd;
		}
		return NodeType::None;
	}
	inline bool IsQuantifier() const
	{
		return type == NodeType::ExistentialQuantifier || type == NodeType::UniversalQuantifier;
	}
	inline bool IsPropFunc() const { return type == NodeType::ArbitraryPropositionalFunction; }
	inline bool IsAtomicProp() const { return type == NodeType::ArbitraryProposition; }
	inline bool IsOR() const { return type == NodeType::BooleanOr; }
	inline bool IsAND()	const { return type == NodeType::BooleanAnd; }
	inline bool IsNOT()	const { return type == NodeType::BooleanNot; }
	inline bool IsUniversalQuant() const { return type == NodeType::UniversalQuantifier; }
	inline bool IsExistentialQuant() const { return type == NodeType::ExistentialQuantifier; }
	inline bool IsObject() const { return type == NodeType::Object; }
};

template<typename... Ts>
std::vector<Node> detail::MakeNodes(Ts&&... nodes)
{
	std::vector<Node> result;
	result.reserve(sizeof...(nodes));
	(result.push_back(std::forward<Ts>(nodes)), ...);
	return result;
}

class NodeHashFn
{
public:
	std::size_t operator()(const Node& node) const;
};
typedef Node Expression;
class Proposition : public Node
{
public:
	Proposition(char repr)
	{
		type = NodeType::ArbitraryProposition;
		data = CreateRef<ArbitraryPropositionData>(repr);
	}

	Proposition(const wchar_t* repr)
	{
		type = NodeType::ArbitraryProposition;
		data = CreateRef<ArbitraryPropositionData>(repr);
	}

	// Narrow strings would otherwise convert to bool and become Truth.
	Proposition(const char*) = delete;

	Proposition(bool truth_value)
	{
		type = NodeType::ArbitraryProposition;
		data = CreateRef<ArbitraryPropositionData>(truth_value);
	}
};
inline const Proposition Truth(true);
inline const Proposition Falsity(false);

class Object : public Node
{
public:
	Object(char repr)
	{
		type = NodeType::Object;
		data = CreateRef<ObjectData>(repr);
	}

	Object(const wchar_t* repr)
	{
		type = NodeType::Object;
		data = CreateRef<ObjectData>(repr);
	}

	Object(ObjectData _data)
	{
		type = NodeType::Object;
		data = CreateRef<ObjectData>(_data);
	}

	Object(Node n)
	{
		if (n.type != NodeType::Object)
		{
			throw std::invalid_argument("Cannot construct an Object from a non-object Node.");
		}
		Node::operator=(std::move(n));
	}

	friend bool operator<(const Object& lhs, const Object& rhs)
	{
		return lhs.GetObjectName() < rhs.GetObjectName();
	}
};

class PropositionalFunction : public Node
{
public:

	PropositionalFunction(char repr)
	{
		type = NodeType::ArbitraryPropositionalFunction;
		data = CreateRef<ArbitraryPropositionalFunctionData>(repr);
	}

	PropositionalFunction(const wchar_t* repr)
	{
		type = NodeType::ArbitraryPropositionalFunction;
		data = CreateRef<ArbitraryPropositionalFunctionData>(repr);
	}

	PropositionalFunction(char repr, APFDToStringFn to_str_fn)
	{
		type = NodeType::ArbitraryPropositionalFunction;
		data = CreateRef<ArbitraryPropositionalFunctionData>(repr, to_str_fn);
	}

	PropositionalFunction(const wchar_t* repr, APFDToStringFn to_str_fn)
	{
		type = NodeType::ArbitraryPropositionalFunction;
		data = CreateRef<ArbitraryPropositionalFunctionData>(repr, to_str_fn);
	}

	Node operator()(std::vector<Object> objects) const
	{
		if (type != NodeType::ArbitraryPropositionalFunction)
		{
			throw std::logic_error("Node is not a propositional function.");
		}

		Node cpy = Copy();
		for (Object obj : objects)
		{
			cpy.subnodes.push_back(obj);
		}

		return cpy;
	}

	template<typename... T>
	Node operator()(std::vector<Object> objs, Object o, T... ts) const
	{
		objs.push_back(o);
		return operator()(objs, ts...);
	}

	template<typename... T>
	Node operator()(Object o, T... ts) const
	{
		std::vector<Object> objs;
		objs.push_back(o);
		return operator()(objs, ts...);
	}

};
typedef PropositionalFunction Predicate;


// gives info about a quantified statement
// for a node that reads QxQyQz...Pxy
struct QuantifierStatementInfo
{
	QuantifierStatementInfo()
		: quantified_statement(nullptr)
	{}

	Node* quantified_statement; // Pxy
	std::unordered_map<Object, NodeType, NodeHashFn> quant_types;
};

inline std::uint64_t WffN(const Expression& node)
{
	if (node.IsPropFunc() || node.IsAtomicProp() || node.IsObject())
	{
		return 1;
	}

	if (node.subnodes.size() != 0)
	{
		std::uint64_t max = 0;
		for (const Node& subnode : node.subnodes)
		{
			std::uint64_t n_s = WffN(subnode);
			if (n_s > max)
				max = n_s;
		}
		return max + 1;
	}
	return 0;
}


inline Node NOT(Node a)
{
	return Node(NodeType::BooleanNot, detail::MakeNodes(std::move(a)));
}

// AND and OR operations accept both nodes and
// vectors of nodes to create the operational
// node:

// base case
inline Node AND(std::vector<Node> children)
{
	if (children.empty()) return Truth;
	return Node(NodeType::BooleanAnd, std::move(children));
}

// 1: insert node into vector and continue
template<typename... Ts>
Node AND(std::vector<Node> children, Node a, Ts... moreNodes)
{
	children.push_back(std::move(a));
	return AND(std::move(children), std::move(moreNodes)...);
}

// 2: combine vector into vector and continue
template<typename... Ts>
Node AND(std::vector<Node> node_set_1, std::vector<Node> node_set_2, Ts... moreNodes)
{
	for (Size i = 0; i < node_set_2.size(); i++)
	{
		node_set_1.push_back(std::move(node_set_2[i]));
	}
	return AND(std::move(node_set_1), std::move(moreNodes)...);
}

// 3: insert node into vector and continue
template<typename... Ts>
Node AND(Node a, std::vector<Node> otherNodes, Ts... moreNodes)
{
	otherNodes.insert(otherNodes.begin(), std::move(a));
	return AND(std::move(otherNodes), std::move(moreNodes)...);
}

// turns into 1 if moreNodes starts with a Node
// turns into 2 if moreNodes starts with a vector<Node>
template<typename... Ts>
Node AND(Node a, Ts... moreNodes)
{
	std::vector<Node> children(1);
	children[0] = std::move(a);
	return AND(std::move(children), std::move(moreNodes)...);
}

inline Node OR(std::vector<Node> children)
{
	if (children.empty()) return Falsity;
	return Node(NodeType::BooleanOr, std::move(children));
}

template<typename... Ts>
Node OR(std::vector<Node> children, Node a, Ts... moreNodes)
{
	children.push_back(std::move(a));
	return OR(std::move(children), std::move(moreNodes)...);
}

template<typename... Ts>
Node OR(Node a, std::vector<Node> otherNodes, Ts... moreNodes)
{
	std::vector<Node> children(1 + otherNodes.size());
	children[0] = std::move(a);
	for (Size i = 0; i < otherNodes.size(); i++)
	{
		children[i + 1] = std::move(otherNodes[i]);
	}
	return OR(std::move(children), std::move(moreNodes)...);
}

template<typename... Ts>
Node OR(std::vector<Node> node_set_1, std::vector<Node> node_set_2, Ts... moreNodes)
{
	for (Size i = 0; i < node_set_2.size(); i++)
	{
		node_set_1.push_back(std::move(node_set_2[i]));
	}
	return OR(std::move(node_set_1), std::move(moreNodes)...);
}

template<typename... Ts>
Node OR(Node a, Ts... moreNodes)
{
	std::vector<Node> children(1);
	children[0] = std::move(a);
	return OR(std::move(children), std::move(moreNodes)...);
}


inline Node IMPLIES(Node a, Node b)
{
	return Node(NodeType::BooleanImplies, detail::MakeNodes(std::move(a), std::move(b)));
}
inline Node DOUBLE_IMPLIES(Node a, Node b)
{
	return Node(NodeType::BooleanEquivalent, detail::MakeNodes(std::move(a), std::move(b)));
}
inline Node LOGICALLY_EQUIVALENT(Node a, Node b)
{
	return Node(NodeType::BooleanEquivalent, detail::MakeNodes(std::move(a), std::move(b)));
}
inline Node IFF(Node a, Node b)
{
	return Node(NodeType::BooleanEquivalent, detail::MakeNodes(std::move(a), std::move(b)));
}

inline Node FOR_ALL(Object o, Node f)
{
	return Node(NodeType::UniversalQuantifier, detail::MakeNodes(std::move(o), std::move(f)));
}

inline Node FOR_SOME(Object o, Node f)
{
	return Node(NodeType::ExistentialQuantifier, detail::MakeNodes(std::move(o), std::move(f)));
}

inline Node IS_REFLEXIVE(PropositionalFunction R)
{
	Object x = Object::GetUniqueObject();
	return FOR_ALL(x, R(x, x));
}

inline Node IS_SYMMETRIC(PropositionalFunction R)
{
	Object x = Object::GetUniqueObject();
	Object y = Object::GetUniqueObject();
	return FOR_ALL(x, FOR_ALL(y, DOUBLE_IMPLIES(R(x, y), R(y, x))));
}

inline Node IS_TRANSITIVE(PropositionalFunction R)
{
	Object x = Object::GetUniqueObject();
	Object y = Object::GetUniqueObject();
	Object z = Object::GetUniqueObject();
	return	FOR_ALL(x, 
			FOR_ALL(y, 
			FOR_ALL(z, IMPLIES(R(x, y) * R(y, z), R(x, z)))));
}

inline Node IS_EQUIVALENCE_RELATION(PropositionalFunction R)
{
	return AND(IS_REFLEXIVE(R), IS_SYMMETRIC(R), IS_TRANSITIVE(R));
}




FOUNDATIONAL_NAMESPACE_END
