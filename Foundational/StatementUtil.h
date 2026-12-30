#pragma once
#include "Statements.h"

FOUNDATIONAL_NAMESPACE_BEGIN

	bool NodeIsFalse(const Node&);
	bool NodeIsTrue(const Node&);
	bool IsOppositeOf(const Node&, const Node&);
	bool CheckForObj(const Node&, const Object&); // check a node + subnodes for the given quantifiable object and return true if it contains it
	bool AllOfQuantType(const Context&, const QuantifierStatementInfo&, NodeType); // makes sure that all objects in Context are quantified by NodeType via the quantifier info

	// Evaluates the statement in a few small models and returns true if it comes
	// out as anything but the given value in one of them. In that case the
	// statement cannot reduce to that value. Returning false proves nothing.
	bool HasCounterexample(const Node& statement, bool value);

	Node LiteralNegationOf(const Node& x);

	NodeType OppositeType(NodeType x); // swaps BooleanAnd and BooleanOr

	Node BooleanOperation(NodeType type, std::vector<Node> terms); // AND(terms) or OR(terms)

FOUNDATIONAL_NAMESPACE_END
