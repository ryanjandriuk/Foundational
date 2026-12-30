#pragma once
#include "Statements.h"

FOUNDATIONAL_NAMESPACE_BEGIN

	bool NodeIsFalse(const Node&);
	bool NodeIsTrue(const Node&);
	bool IsSameBoolean(const Node&, const Node&);
	bool IsOppositeOf(const Node&, const Node&);
	bool IsSameAs(const Node&, const Node&);
	bool CheckForObj(const Node&, const Object&); // check a node + subnodes for the given quantifiable object and return true if it contains it
	bool AllOfQuantType(const Context&, const QuantifierStatementInfo&, NodeType); // makes sure that all objects in Context are quantified by NodeType via the quaant info

	// checks that a quantifier x and its quantified 
	// statement (which should also be a quantifier) commute
	bool QuantifiersCommute(const Node& x);

	// Sees that a statement of the form ...Qx...(phrase...)
	// can be transformed into ...(Qx(phrase)...)
	bool ExistsPathByPrenex(const Node& x, const Node& phrase, const Node& quantifier); 

	// Evaluates the statement in a few small models and returns true if it comes
	// out as anything but the given value in one of them. In that case the
	// statement cannot reduce to that value. Returning false proves nothing.
	bool HasCounterexample(const Node& statement, bool value);

	Node LiteralNegationOf(const Node& x);

	NodeType OppositeType(NodeType x);

	template<typename T>
	bool VectorContains(const std::vector<T>& vec, const T& o);


FOUNDATIONAL_NAMESPACE_END
