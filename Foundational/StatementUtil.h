#pragma once
#include "Statements.h"

WNSTN_FOUNDATIONAL_BEGIN_NAMESPACE

	bool NodeIsFalse(Node);
	bool NodeIsTrue(Node);
	bool IsSameBoolean(Node, Node);
	bool IsOppositeOf(Node, Node);
	bool IsSameAs(Node, Node);
	bool CheckForObj(Node&, Object); // check a node + subnodes for the given quantifiable object and return true if it contains it
	bool AllOfQuantType(Context, QuantifierStatementInfo, NodeType); // makes sure that all objects in Context are quantified by NodeType via the quaant info

	// checks that a quantifier x and its quantified 
	// statement (which should also be a quantifier) commute
	bool QuantifiersCommute(const Node& x);

	// Sees that a statement of the form ...Qx...(phrase...)
	// can be transformed into ...(Qx(phrase)...)
	bool ExistsPathByPrenex(const Node& x, const Node& phrase, const Node& quantifier); 

	Node LiteralNegationOf(const Node& x);

	NodeType OppositeType(NodeType x);

	template<typename T>
	bool VectorContains(const std::vector<T>& vec, const T& o);


WNSTN_FOUNDATIONAL_END_NAMESPACE

