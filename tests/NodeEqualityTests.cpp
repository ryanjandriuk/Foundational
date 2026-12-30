#include "Foundational/Foundational.h"
#include <iostream>
#include <stdexcept>
#include <type_traits>
#include <unordered_set>
#include <utility>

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
	template<typename Exception, typename Function>
	void CheckThrows(Function&& function, const char* expression, int line)
	{
		try
		{
			function();
			Check(false, expression, line);
		}
		catch (const Exception&)
		{
		}
		catch (...)
		{
			Check(false, expression, line);
		}
	}
}

#define CHECK(expression) Check((expression), #expression, __LINE__)
#define CHECK_THROWS(exception, expression) CheckThrows<exception>([&]() { (void)(expression); }, #expression, __LINE__)

int main()
{
	Proposition a('a'), b('b'), c('c'), d('d');
	Object x('x'), y('y');
	PropositionalFunction p('P');

	CHECK(DOUBLE_IMPLIES(a, b) != DOUBLE_IMPLIES(c, d));
	CHECK(DOUBLE_IMPLIES(a, b) == DOUBLE_IMPLIES(b, a));
	CHECK(IMPLIES(a, b) != IMPLIES(b, a));
	CHECK(AND(a, b) == AND(b, a));
	CHECK(AND(a, a, b) != AND(a, b, b));

	CHECK(FOR_ALL(x, p(x)) == FOR_ALL(y, p(y)));
	CHECK(FOR_ALL(x, FOR_SOME(x, p(x))) == FOR_ALL(y, FOR_SOME(x, p(x))));
	CHECK(FOR_ALL(x, p(y)) != FOR_ALL(y, p(y)));

	const NodeHashFn hash;
	CHECK(hash(a) != hash(b));
	CHECK(hash(Object('x')) != hash(Object('y')));
	CHECK(hash(AND(a, b)) == hash(AND(b, a)));
	CHECK(hash(FOR_ALL(x, p(x))) == hash(FOR_ALL(y, p(y))));
	CHECK(
		hash(FOR_ALL(x, FOR_SOME(x, p(x))))
		== hash(FOR_ALL(y, FOR_SOME(x, p(x)))));

	std::unordered_set<Node, NodeHashFn> unique_nodes;
	unique_nodes.insert(a);
	unique_nodes.insert(b);
	unique_nodes.insert(AND(a, b));
	unique_nodes.insert(AND(b, a));
	unique_nodes.insert(FOR_ALL(x, p(x)));
	unique_nodes.insert(FOR_ALL(y, p(y)));
	CHECK(unique_nodes.size() == 4);

	Node shadowed = FOR_ALL(x, FOR_SOME(x, p(x)));
	shadowed.SetQuantifiedObject(y);
	CHECK(shadowed == FOR_ALL(y, FOR_SOME(x, p(x))));

	Node lifted = OR(FOR_ALL(x, p(x)), p(x));
	const ReductionInfo lift_reduction = BA_REDUCTION_CompoundQuantifiers(lifted);
	CHECK(lift_reduction.acted);
	CHECK(lifted.IsQuantifier());
	if (lifted.IsQuantifier())
	{
		Object fresh_object(lifted.GetQuantObject());
		CHECK(fresh_object != x);
		CHECK(lifted.GetQuantifiedStatement() == OR(p(fresh_object), p(x)));
	}

	CHECK(WffN(a) == 1);
	CHECK(WffN(AND(a, b)) == 2);
	CHECK(WffN(Node()) == 0);
	CHECK(Truth == Proposition(true));
	CHECK(Falsity == Proposition(false));
	static_assert(!std::is_constructible_v<Proposition, const char*>);

	static_assert(std::is_nothrow_move_constructible_v<Node>);
	static_assert(std::is_nothrow_move_assignable_v<Node>);
	{
		Node source = AND(a, OR(b, c));
		const Node* const first_subnode = source.subnodes.data();
		Node moved = std::move(source);
		CHECK(moved == AND(a, OR(b, c)));
		CHECK(moved.subnodes.data() == first_subnode);
		CHECK(source == Node());

		Node assigned = d;
		assigned = std::move(moved);
		CHECK(assigned.subnodes.data() == first_subnode);

		Node copy = assigned;
		copy.subnodes[0].GetPropData().name = L"d";
		CHECK(copy == AND(d, OR(b, c)));
		CHECK(assigned == AND(a, OR(b, c)));

		assigned = assigned.subnodes[1];
		CHECK(assigned == OR(b, c));
		assigned = std::move(assigned.subnodes[0]);
		CHECK(assigned == b);
	}

	const Node const_proposition = a;
	static_assert(std::is_same_v<
		decltype(const_proposition.GetPropData()),
		const ArbitraryPropositionData&>);

	CHECK_THROWS(std::logic_error, a.GetObjectName());
	CHECK_THROWS(std::logic_error, a.GetQuantObject());
	CHECK_THROWS(std::invalid_argument, a.SetQuantifiedObject(x));
	CHECK_THROWS(
		std::logic_error,
		Node(NodeType::UniversalQuantifier, {x}).GetQuantifiedStatement());

	ExpressionSize empty_size;
	CHECK(empty_size.ToString() == L"()");
	CHECK(AND(std::vector<Node>{}) == Truth);
	CHECK(OR(std::vector<Node>{}) == Falsity);
	CHECK(Node(NodeType::BooleanAnd, {}).ToString() == TruthName);
	CHECK(Node(NodeType::BooleanOr, {}).ToString() == FalsityName);
	CHECK_THROWS(
		std::logic_error,
		Node(NodeType::BooleanNot, {}).ToString());
	CHECK_THROWS(
		std::logic_error,
		Node(NodeType::BooleanImplies, {a}).ToString());

	return failures == 0 ? 0 : 1;
}
