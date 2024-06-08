#include "NodeData.h"
#include "Statements.h"

WNSTN_FOUNDATIONAL_BEGIN_NAMESPACE

std::wstring 
ArbitraryPropositionalFunctionData::DefaultToString(std::wstring _name, const std::vector<Node>& subnodes)
{
	std::wstring str;
	str += _name;
	if (subnodes.size() > 0)
	{
		str += L'(' + subnodes[0].GetObjectName();
		for (int i = 1; i < subnodes.size(); i++)
		{
			str += L", " + subnodes[i].GetObjectName();
		}
		str += L')';
	}
	return str;
}


std::wstring 
InlineRelationToString(std::wstring name, const std::vector<Node>& subnodes)
{
	if (subnodes.size() != 2)
	{
		throw "Inline relation only works for 2 subnodes";
	}
	std::wstring str;
	str += L"(";
	str += subnodes[0].ToString();
	str += name;
	str += subnodes[1].ToString();
	str += L")";
	return str;
}

WNSTN_FOUNDATIONAL_END_NAMESPACE

