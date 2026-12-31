// Checks that Reduce() preserves meaning: random formulas are reduced, then the
// original and the result are evaluated in random finite models and must agree.
//
// The formulas are the same on every run and platform. To search further, pass
// a first seed and a number of formulas per class:
//
//	FoundationalSoundnessFuzzTests 100000 50000
#include "Foundational/Foundational.h"
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <map>
#include <optional>
#include <random>
#include <string>
#include <vector>

using namespace Foundational;

namespace
{
	constexpr int MaxReportedFailures = 10;
	constexpr int MaxDomainSize = 3;

	const std::vector<std::wstring> PropositionNames = { L"a", L"b", L"c", L"d", L"e" };
	const std::vector<std::wstring> UnaryNames = { L"P", L"Q" };
	const std::vector<std::wstring> BinaryNames = { L"R", L"S" };
	const std::vector<std::wstring> TernaryNames = { L"T" };
	const std::vector<std::wstring> ObjectNames = { L"x", L"y", L"z" };
	const std::vector<std::wstring> MatrixObjectNames = { L"x", L"y", L"z", L"w" };

	class Random
	{
	public:
		explicit Random(std::uint32_t seed) : m_engine(seed) {}
		int Below(int limit) { return static_cast<int>(m_engine() % static_cast<std::uint32_t>(limit)); }
		std::uint32_t Bits() { return static_cast<std::uint32_t>(m_engine()); }
		const std::wstring& Pick(const std::vector<std::wstring>& names)
		{
			return names[Below(static_cast<int>(names.size()))];
		}

	private:
		std::mt19937 m_engine;
	};

	struct Model
	{
		int domain_size;
		std::map<std::wstring, std::uint32_t> truth_tables;
	};

	using Assignment = std::map<std::wstring, int>;

	bool Evaluate(const Node& node, const Model& model, Assignment& objects)
	{
		switch (node.type)
		{
			case NodeType::ArbitraryProposition:
				if (node.PropName() == TruthName) return true;
				if (node.PropName() == FalsityName) return false;
				return model.truth_tables.at(node.PropName()) & 1u;

			case NodeType::ArbitraryPropositionalFunction:
			{
				int index = 0;
				for (const Node& parameter : node.GetPropFuncParameters())
				{
					index = index * model.domain_size + objects.at(parameter.GetObjectName());
				}
				return (model.truth_tables.at(node.GetPropFuncName()) >> index) & 1u;
			}

			case NodeType::BooleanNot:
				return !Evaluate(node.subnodes.at(0), model, objects);

			case NodeType::BooleanAnd:
				for (const Node& subnode : node.subnodes)
				{
					if (!Evaluate(subnode, model, objects)) return false;
				}
				return true;

			case NodeType::BooleanOr:
				for (const Node& subnode : node.subnodes)
				{
					if (Evaluate(subnode, model, objects)) return true;
				}
				return false;

			case NodeType::BooleanImplies:
				return !Evaluate(node.subnodes.at(0), model, objects)
					|| Evaluate(node.subnodes.at(1), model, objects);

			case NodeType::BooleanEquivalent:
				return Evaluate(node.subnodes.at(0), model, objects)
					== Evaluate(node.subnodes.at(1), model, objects);

			case NodeType::UniversalQuantifier:
			case NodeType::ExistentialQuantifier:
			{
				const bool deciding_value = node.IsExistentialQuant();
				const std::wstring name = node.GetQuantObjectName();

				std::optional<int> shadowed;
				if (const auto it = objects.find(name); it != objects.end())
				{
					shadowed = it->second;
				}

				bool result = !deciding_value;
				for (int element = 0; element < model.domain_size && result != deciding_value; ++element)
				{
					objects[name] = element;
					result = Evaluate(node.GetQuantifiedStatement(), model, objects);
				}

				if (shadowed) objects[name] = *shadowed;
				else objects.erase(name);
				return result;
			}

			default:
				throw std::logic_error("Cannot evaluate this type of Node.");
		}
	}

	Object RandomObject(Random& random)
	{
		return Object(random.Pick(ObjectNames).c_str());
	}

	Node RandomPredicate(Random& random)
	{
		if (random.Below(2) == 0)
		{
			const Predicate predicate(random.Pick(UnaryNames).c_str());
			return predicate(RandomObject(random));
		}
		const Predicate predicate(random.Pick(BinaryNames).c_str());
		const Object first = RandomObject(random);
		const Object second = RandomObject(random);
		return predicate(first, second);
	}

	Node RandomQuantifier(Random& random, const Node& statement)
	{
		const Object object = RandomObject(random);
		return random.Below(2) == 0 ? FOR_ALL(object, statement) : FOR_SOME(object, statement);
	}

	Node RandomFormula(Random& random, int depth, bool first_order)
	{
		if (depth == 0 || random.Below(5) == 0)
		{
			if (first_order && random.Below(5) != 0) return RandomPredicate(random);
			return Proposition(random.Pick(PropositionNames).c_str());
		}

		const int kind = random.Below(first_order ? 9 : 6);
		if (kind < 4)
		{
			std::vector<Node> terms;
			const int count = 2 + random.Below(2);
			for (int i = 0; i < count; ++i)
			{
				terms.push_back(RandomFormula(random, depth - 1, first_order));
			}
			return kind < 2 ? AND(terms) : OR(terms);
		}

		const Node first = RandomFormula(random, depth - 1, first_order);
		if (kind == 4) return NOT(first);
		if (kind > 5) return RandomQuantifier(random, first);

		const Node second = RandomFormula(random, depth - 1, first_order);
		return random.Below(3) == 0 ? IFF(first, second) : IMPLIES(first, second);
	}

	Node RandomTerm(Random& random, int depth)
	{
		if (depth == 0 || random.Below(2) == 0)
		{
			const Predicate predicate(random.Below(4) == 0 ? L"S" : L"R");
			const Object first = RandomObject(random);
			const Object second = RandomObject(random);
			return predicate(first, second);
		}
		const Node first = RandomTerm(random, depth - 1);
		const Node second = RandomTerm(random, depth - 1);
		return random.Below(2) == 0 ? AND(first, second) : OR(first, second);
	}

	Node PropositionalFormula(Random& random) { return RandomFormula(random, 3, false); }
	Node FirstOrderFormula(Random& random) { return RandomFormula(random, 2, true); }
	Node DeepFirstOrderFormula(Random& random) { return RandomFormula(random, 3, true); }

	Node PrenexFormula(Random& random)
	{
		Node formula = RandomTerm(random, 2);
		for (int i = 0; i < 3; ++i)
		{
			formula = RandomQuantifier(random, formula);
		}
		return formula;
	}

	// Three quantifiers over a normal form that leaves w free.
	Node PrefixedMatrix(Random& random)
	{
		const bool sum_of_products = random.Below(2) == 0;
		const Predicate predicate(L"R");
		std::vector<Node> terms;
		const int term_count = 2 + random.Below(2);
		for (int i = 0; i < term_count; ++i)
		{
			std::vector<Node> literals;
			const int literal_count = 1 + random.Below(2);
			for (int j = 0; j < literal_count; ++j)
			{
				const Object first(random.Pick(MatrixObjectNames).c_str());
				const Object second(random.Pick(MatrixObjectNames).c_str());
				const Node literal = predicate(first, second);
				literals.push_back(random.Below(2) == 0 ? literal : NOT(literal));
			}
			terms.push_back(sum_of_products ? AND(literals) : OR(literals));
		}

		Node formula = sum_of_products ? OR(terms) : AND(terms);
		for (const std::wstring& name : ObjectNames)
		{
			const Object object(name.c_str());
			formula = random.Below(2) == 0 ? FOR_ALL(object, formula) : FOR_SOME(object, formula);
		}
		return formula;
	}

	Node NormalForm(Random& random)
	{
		const bool sum_of_products = random.Below(2) == 0;
		std::vector<Node> terms;
		const int term_count = 3 + random.Below(3);
		for (int i = 0; i < term_count; ++i)
		{
			std::vector<Node> literals;
			const int literal_count = 2 + random.Below(2);
			for (int j = 0; j < literal_count; ++j)
			{
				const Proposition proposition(random.Pick(PropositionNames).c_str());
				literals.push_back(random.Below(2) == 0 ? Node(proposition) : NOT(proposition));
			}
			terms.push_back(sum_of_products ? AND(literals) : OR(literals));
		}
		return sum_of_products ? OR(terms) : AND(terms);
	}

	Node TernaryFormula(Random& random)
	{
		const Predicate predicate(random.Pick(TernaryNames).c_str());
		const bool disjunction = random.Below(2) == 0;
		std::vector<Node> terms;
		const int term_count = 2 + random.Below(3);
		for (int i = 0; i < term_count; ++i)
		{
			const Object first = RandomObject(random);
			const Object second = RandomObject(random);
			const Object third = random.Below(2) == 0 ? first : second;
			const Node term = predicate(first, second, third);
			terms.push_back(random.Below(4) == 0 ? NOT(term) : term);
		}
		const Node formula = disjunction ? OR(terms) : AND(terms);
		return random.Below(2) == 0 ? formula : RandomQuantifier(random, formula);
	}

	std::string ToAscii(const Node& node)
	{
		std::string str;
		for (const wchar_t symbol : node.ToString())
		{
			switch (symbol)
			{
				case L'\xac': str += '~'; break;
				case L'\xb7': str += '&'; break;
				case L'\x2200': str += " forall "; break;
				case L'\x2203': str += " exists "; break;
				case L'\x21d2': str += "=>"; break;
				case L'\x21d4': str += "<=>"; break;
				default: str += static_cast<char>(symbol);
			}
		}
		return str;
	}

	bool PreservesMeaning(const Node& original, const Node& reduced, int model_count, Random& random)
	{
		for (int i = 0; i < model_count; ++i)
		{
			Model model;
			model.domain_size = 1 + random.Below(MaxDomainSize);
			for (const auto* names : { &PropositionNames, &UnaryNames, &BinaryNames, &TernaryNames })
			{
				for (const std::wstring& name : *names)
				{
					model.truth_tables[name] = random.Bits();
				}
			}

			Assignment objects;
			for (const std::wstring& name : MatrixObjectNames)
			{
				objects[name] = random.Below(model.domain_size);
			}

			if (Evaluate(original, model, objects) != Evaluate(reduced, model, objects))
			{
				return false;
			}
		}
		return true;
	}

	struct FormulaClass
	{
		const char* name;
		Node (*generate)(Random&);
		std::uint32_t count;
		int models_per_formula;
	};

	int CheckClass(const FormulaClass& formulas, std::uint32_t first_seed, std::uint32_t count, bool verbose)
	{
		int failures = 0;
		for (std::uint32_t i = 0; i < count; ++i)
		{
			const std::uint32_t seed = first_seed + i;
			Random random(seed);
			const Node original = formulas.generate(random);
			if (verbose)
			{
				std::cout << formulas.name << ' ' << seed << ": " << ToAscii(original) << std::endl;
			}

			std::string problem;
			try
			{
				Node reduced = original;
				reduced.Reduce({ seed % 2 == 0 ? ReductionTraceMode::None : ReductionTraceMode::Full });
				if (!PreservesMeaning(original, reduced, formulas.models_per_formula, random))
				{
					problem = "is not equivalent to " + ToAscii(reduced);
				}
			}
			catch (const std::exception& error)
			{
				problem = std::string("threw ") + error.what();
			}

			if (!problem.empty() && ++failures <= MaxReportedFailures)
			{
				std::cerr << formulas.name << ' ' << seed << ": " << ToAscii(original)
					<< "\n\t" << problem << '\n';
			}
		}

		std::cout << formulas.name << ": " << count << " formulas, " << failures << " failures" << std::endl;
		return failures;
	}
}

int main(int argc, char** argv)
{
	const FormulaClass classes[] = {
		{ "propositional", PropositionalFormula, 1000, 200 },
		{ "normal form", NormalForm, 1000, 200 },
		{ "first order", FirstOrderFormula, 1000, 200 },
		{ "deep first order", DeepFirstOrderFormula, 1000, 200 },
		{ "prenex", PrenexFormula, 1000, 200 },
		{ "prefixed matrix", PrefixedMatrix, 5000, 40 },
		{ "ternary", TernaryFormula, 1000, 200 },
	};

	const bool custom_run = argc == 3;
	const std::uint32_t first_seed = custom_run ? static_cast<std::uint32_t>(std::strtoul(argv[1], nullptr, 10)) : 0;

	int failures = 0;
	for (const FormulaClass& formulas : classes)
	{
		const std::uint32_t count = custom_run
			? static_cast<std::uint32_t>(std::strtoul(argv[2], nullptr, 10))
			: formulas.count;
		failures += CheckClass(formulas, first_seed, count, custom_run);
	}
	return failures == 0 ? 0 : 1;
}
