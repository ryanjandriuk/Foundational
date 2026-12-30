#include "Foundational/SetTheory.h"
#include <iostream>

using namespace Foundational;

namespace
{
	int failures = 0;

	void Check(bool condition, const char* expression, int line)
	{
		if (!condition)
		{
			std::cerr << "Line " << line << ": " << expression << '\n';
			++failures;
		}
	}
}

#define CHECK(expression) Check((expression), #expression, __LINE__)

int main()
{
	CHECK(In(x, y).IsPropFunc());
	CHECK(Subset(x, y).IsPropFunc());
	CHECK(AxiomOfUnion.IsUniversalQuant());
	CHECK(AxiomOfPowerset.IsUniversalQuant());
	CHECK(DefinitionOfSubset.type == NodeType::BooleanEquivalent);
	CHECK(WffN(AxiomOfUnion) > 0);
	CHECK(WffN(AxiomOfPowerset) > 0);
	CHECK(AxiomOfPowerset == FOR_ALL(z, FOR_SOME(y, FOR_ALL(x,
		DOUBLE_IMPLIES(In(x, y), Subset(x, z))))));

	return failures == 0 ? 0 : 1;
}