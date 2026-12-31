#include "Foundational/Foundational.h"
#include <iostream>
#include <set>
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
	Object x('x'), y('y'), b_object('b');
	PropositionalFunction p('P');

	CHECK(IFF(a, b) != IFF(c, d));
	CHECK(IFF(a, b) == IFF(b, a));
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

	{
		PropositionalFunction r('R');
		const std::vector<std::vector<Node>> equal_groups = {
			{ a },
			{ b },
			{ AND(a, b), AND(b, a) },
			{ AND(a, a, b), AND(b, a, a) },
			{ AND(a, b, b) },
			{ OR(AND(a, b), AND(c, d)), OR(AND(d, c), AND(b, a)) },
			{ IFF(a, b), IFF(b, a) },
			{ IMPLIES(a, b) },
			{ IMPLIES(b, a) },
			{ p(x) },
			{ p(y) },
			{ FOR_ALL(x, p(x)), FOR_ALL(y, p(y)) },
			{ FOR_ALL(x, p(y)) },
			{ FOR_ALL(y, p(x)) },
			{ FOR_ALL(x, FOR_ALL(y, r(x, y))), FOR_ALL(y, FOR_ALL(x, r(y, x))) },
			{ FOR_ALL(x, FOR_ALL(y, r(y, x))) },
			{
				AND(FOR_ALL(x, r(x, y)), FOR_ALL(y, r(y, y)), FOR_ALL(x, r(y, x))),
				AND(FOR_ALL(x, r(y, x)), FOR_ALL(x, r(x, x)), FOR_ALL(b_object, r(b_object, y))),
			},
			{ FOR_ALL(x, OR(p(x), p(y))), FOR_ALL(b_object, OR(p(y), p(b_object))) },
		};

		std::set<Node> ordered;
		std::vector<Node> all;
		std::vector<std::size_t> group_of;
		for (std::size_t i = 0; i < equal_groups.size(); ++i)
		{
			for (const Node& node : equal_groups[i])
			{
				ordered.insert(node);
				all.push_back(node);
				group_of.push_back(i);
			}
		}
		CHECK(ordered.size() == equal_groups.size());

		for (std::size_t i = 0; i < all.size(); ++i)
		{
			for (std::size_t j = 0; j < all.size(); ++j)
			{
				const bool equal = group_of[i] == group_of[j];
				CHECK((all[i] == all[j]) == equal);
				CHECK((!(all[i] < all[j]) && !(all[j] < all[i])) == equal);
				for (std::size_t k = 0; k < all.size(); ++k)
				{
					CHECK(!(all[i] < all[j] && all[j] < all[k]) || all[i] < all[k]);
				}
			}
		}
	}

	Node shadowed = FOR_ALL(x, FOR_SOME(x, p(x)));
	shadowed.SetQuantifiedObject(y);
	CHECK(shadowed == FOR_ALL(y, FOR_SOME(x, p(x))));

	Node lifted = OR(FOR_ALL(x, p(x)), p(x));
	const ReductionInfo lift_reduction = ReduceCompoundQuantifiers(lifted);
	CHECK(lift_reduction.acted);
	CHECK(lifted.IsQuantifier());
	if (lifted.IsQuantifier())
	{
		Object fresh_object(lifted.GetQuantObject());
		CHECK(fresh_object != x);
		CHECK(lifted.GetQuantifiedStatement() == OR(p(fresh_object), p(x)));
	}

	CHECK(Truth == Proposition(true));
	CHECK(Falsity == Proposition(false));
	static_assert(!std::is_constructible_v<Proposition, const char*>);
	CHECK_THROWS(std::invalid_argument, Proposition(TruthName));
	CHECK_THROWS(std::invalid_argument, Proposition(FalsityName));
	CHECK(AND(a, b).ToString() != OR(Proposition(L"ab")).ToString());
	CHECK(AND(a, b, c).ToString() == L"(a \xb7 b \xb7 c)");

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
		copy.subnodes[0] = d;
		CHECK(copy == AND(d, OR(b, c)));
		CHECK(assigned == AND(a, OR(b, c)));

		assigned = assigned.subnodes[1];
		CHECK(assigned == OR(b, c));
		assigned = std::move(assigned.subnodes[0]);
		CHECK(assigned == b);
	}

	static_assert(std::is_same_v<
		decltype(std::declval<Node&>().GetPropData()),
		const ArbitraryPropositionData&>);
	static_assert(std::is_same_v<
		decltype(std::declval<Node&>().GetPropFuncData()),
		const ArbitraryPropositionalFunctionData&>);
	static_assert(std::is_same_v<
		decltype(std::declval<Node&>().GetObjectData()),
		const ObjectData&>);

	CHECK_THROWS(std::logic_error, a.GetObjectName());
	CHECK_THROWS(std::logic_error, a.GetQuantObject());
	CHECK_THROWS(std::invalid_argument, a.SetQuantifiedObject(x));
	CHECK_THROWS(
		std::logic_error,
		Node(NodeType::UniversalQuantifier, {x}).GetQuantifiedStatement());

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
