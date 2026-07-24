#pragma once
#include "FoundationalBase.h"

WNSTN_FOUNDATIONAL_BEGIN_NAMESPACE

struct NodeData {};
struct ArbitraryPropositionData : public NodeData
{
	ArbitraryPropositionData(const wchar_t* _name) : name(_name) {}
	ArbitraryPropositionData(bool truth_val)
	{
		if (truth_val)
		{
			name = TruthName;
		}
		else
		{
			name = FalsityName;
		}
	}
	ArbitraryPropositionData(char _name) : name(std::wstring(1, _name)) {}
	ArbitraryPropositionData(const ArbitraryPropositionData& apd) : name(apd.name) {}

	std::wstring name;
};
struct ArbitraryPropositionalFunctionData : public NodeData
{
	ArbitraryPropositionalFunctionData(const wchar_t* _name)
		: name(_name)
		, ToString(DefaultToString) {}

	ArbitraryPropositionalFunctionData(char _name)
		: name(std::wstring(1, _name))
		, ToString(DefaultToString) {}

	ArbitraryPropositionalFunctionData(const wchar_t* _name, APFDToStringFn _ToString)
		: name(_name)
		, ToString(_ToString) {}

	ArbitraryPropositionalFunctionData(char _name, APFDToStringFn _ToString)
		: name(std::wstring(1, _name))
		, ToString(_ToString) {}

	ArbitraryPropositionalFunctionData(const ArbitraryPropositionalFunctionData& apfd)
		: name(apfd.name)
		, ToString(apfd.ToString) {}

	std::wstring name;
	APFDToStringFn ToString;

private:
	static std::wstring DefaultToString(std::wstring _name, const std::vector<Node>& subnodes);
};
std::wstring InlineRelationToString(std::wstring _name, const std::vector<Node>& subnodes);

struct ObjectData : public NodeData
{
	ObjectData(std::wstring _name)
		: name(_name) {}
	ObjectData(char _name)
		: name(std::wstring(1, _name)) {}
	ObjectData(const wchar_t* _name)
		: name(_name) {}

	std::wstring name;

	bool operator==(const ObjectData& other) const
	{
		return name == other.name;
	}

	bool operator<(ObjectData other) const
	{
		return name < other.name;
	}
};

WNSTN_FOUNDATIONAL_END_NAMESPACE