#pragma once
#include "Statements.h"

FOUNDATIONAL_NAMESPACE_BEGIN

	bool NodeIsFalse(const Node&);
	bool NodeIsTrue(const Node&);
	bool IsOppositeOf(const Node&, const Node&);
	bool CheckForObj(const Node&, const Object&);
	bool AllOfQuantType(const Context&, const QuantifierStatementInfo&, NodeType);

	// Evaluates the statement in a few small models and returns true if it comes
	// out as anything but the given value in one of them. In that case the
	// statement cannot reduce to that value. Returning false proves nothing.
	bool HasCounterexample(const Node& statement, bool value);

	Node LiteralNegationOf(const Node& x);

	NodeType OppositeType(NodeType x);

	Node BooleanOperation(NodeType type, std::vector<Node> terms);

FOUNDATIONAL_NAMESPACE_END
