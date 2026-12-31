#pragma once
#include "Statements.h"
#include <optional>

FOUNDATIONAL_NAMESPACE_BEGIN

	struct Contradiction
	{
		Node statement;
		Node opposite;
	};

	// Searches for a proof that the statement is false in every model. Returns the
	// contradiction found in each case, or nothing if the search gave up, which
	// does not mean that the statement can be true.
	std::optional<std::vector<Contradiction>> Refute(const Node& statement);

FOUNDATIONAL_NAMESPACE_END
