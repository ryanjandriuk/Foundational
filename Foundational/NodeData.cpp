#include "NodeData.h"
#include "Statements.h"

FOUNDATIONAL_NAMESPACE_BEGIN

std::wstring 
ArbitraryPropositionalFunctionData::DefaultToString(std::wstring _name, const std::vector<Node>& subnodes)
{
	std::wstring str;
	str += _name;
	if (subnodes.size() > 0)
	{
		str += L'(' + subnodes[0].GetObjectName();
		for (std::size_t i = 1; i < subnodes.size(); i++)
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
		throw std::invalid_argument("Inline relations require exactly two operands.");
	}
	std::wstring str;
	str += L"(";
	str += subnodes[0].ToString();
	str += name;
	str += subnodes[1].ToString();
	str += L")";
	return str;
}

FOUNDATIONAL_NAMESPACE_END
