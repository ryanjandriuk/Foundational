#include "Tableau.h"
#include <map>
#include <tuple>

FOUNDATIONAL_NAMESPACE_BEGIN

namespace
{
	constexpr int None = -1;
	constexpr int MaxVariablesPerBranch = 12;
	constexpr int MaxSteps = 20000;

	enum class TermKind
	{
		Parameter,	// a universally quantified object, before it is instantiated
		Variable,	// stands for an object that the search has yet to choose
		Function	// a free object, or one whose existence is assumed (Skolem)
	};

	struct Term
	{
		TermKind kind;
		int id;
		std::vector<int> arguments;
	};

	enum class FormulaKind
	{
		Literal,
		All,
		Any,
		ForAll
	};

	struct Formula
	{
		FormulaKind kind;
		std::vector<int> children;
		int parameter = None;

		int symbol = None;
		bool positive = true;
		std::vector<int> arguments = {};
		const Node* source = nullptr;
	};

	// The statement with negations moved onto the literals and existential
	// quantifiers replaced by Skolem functions.
	class Problem
	{
	public:
		explicit Problem(const Node& statement)
		{
			root = Compile(statement, true);
		}

		int root;
		std::vector<Formula> formulas;
		std::vector<Term> terms;
		std::vector<std::wstring> function_names;

	private:
		struct Binding
		{
			std::wstring name;
			int term;
		};

		int Add(Formula formula)
		{
			formulas.push_back(std::move(formula));
			return static_cast<int>(formulas.size()) - 1;
		}

		int Add(Term term)
		{
			terms.push_back(std::move(term));
			return static_cast<int>(terms.size()) - 1;
		}

		int AddFunction(std::wstring name, std::vector<int> arguments)
		{
			function_names.push_back(std::move(name));
			return Add(Term{ TermKind::Function, static_cast<int>(function_names.size()) - 1, std::move(arguments) });
		}

		int Compile(const Node& node, bool positive)
		{
			switch (node.type)
			{
				case NodeType::BooleanNot:
					return Compile(node.subnodes[0], !positive);

				case NodeType::BooleanAnd:
				case NodeType::BooleanOr:
				{
					std::vector<int> children;
					for (const Node& subnode : node.subnodes)
					{
						children.push_back(Compile(subnode, positive));
					}
					return Combine(node.IsAND() == positive, std::move(children));
				}

				case NodeType::BooleanImplies:
				{
					const int premise = Compile(node.subnodes[0], !positive);
					const int conclusion = Compile(node.subnodes[1], positive);
					return Combine(!positive, { premise, conclusion });
				}

				case NodeType::BooleanEquivalent:
				{
					const int forward = Combine(false, {
						Compile(node.subnodes[0], false),
						Compile(node.subnodes[1], positive) });
					const int backward = Combine(false, {
						Compile(node.subnodes[0], true),
						Compile(node.subnodes[1], !positive) });
					return Combine(true, { forward, backward });
				}

				case NodeType::UniversalQuantifier:
				case NodeType::ExistentialQuantifier:
					return CompileQuantifier(node, positive);

				default:
					return CompileLiteral(node, positive);
			}
		}

		// Children that split the search into cases go last.
		int Combine(bool all, std::vector<int> children)
		{
			std::stable_partition(children.begin(), children.end(),
				[&](int child) { return formulas[child].kind != FormulaKind::Any; });
			return Add(Formula{ all ? FormulaKind::All : FormulaKind::Any, std::move(children) });
		}

		int CompileQuantifier(const Node& node, bool positive)
		{
			const std::wstring& name = node.GetQuantObjectName();
			const Node& statement = node.GetQuantifiedStatement();

			if (node.IsUniversalQuant() == positive)
			{
				const int parameter = Add(Term{ TermKind::Parameter, parameter_count_++, {} });
				bindings_.push_back({ name, parameter });
				const int child = Compile(statement, positive);
				bindings_.pop_back();
				return Add(Formula{ FormulaKind::ForAll, { child }, terms[parameter].id });
			}

			std::vector<int> parameters;
			for (const Object& object : statement.GatherContext())
			{
				if (object.GetObjectName() != name) AddParametersOf(Lookup(object.GetObjectName()), parameters);
			}
			const std::wstring skolem_name = name + L'_' + std::to_wstring(++skolem_count_);
			bindings_.push_back({ name, AddFunction(skolem_name, std::move(parameters)) });
			const int child = Compile(statement, positive);
			bindings_.pop_back();
			return child;
		}

		int CompileLiteral(const Node& node, bool positive)
		{
			if (node.IsAtomicProp() && (node == Truth || node == Falsity))
			{
				return Combine((node == Truth) == positive, {});
			}

			Formula literal{ FormulaKind::Literal, {} };
			literal.positive = positive;
			literal.source = &node;
			for (const Node& parameter : node.subnodes)
			{
				literal.arguments.push_back(Lookup(parameter.GetObjectName()));
			}
			std::wstring name;
			if (node.IsPropFunc()) name = node.GetPropFuncName();
			if (node.IsAtomicProp()) name = node.PropName();
			const auto key = std::make_tuple(node.type, name, node.subnodes.size());
			literal.symbol = symbols_.emplace(key, static_cast<int>(symbols_.size())).first->second;
			return Add(std::move(literal));
		}

		int Lookup(const std::wstring& name)
		{
			for (auto binding = bindings_.rbegin(); binding != bindings_.rend(); ++binding)
			{
				if (binding->name == name) return binding->term;
			}
			const auto [it, inserted] = free_objects_.emplace(name, None);
			if (inserted) it->second = AddFunction(name, {});
			return it->second;
		}

		void AddParametersOf(int term, std::vector<int>& parameters) const
		{
			if (terms[term].kind == TermKind::Parameter)
			{
				if (std::find(parameters.begin(), parameters.end(), term) == parameters.end())
				{
					parameters.push_back(term);
				}
			}
			for (const int argument : terms[term].arguments)
			{
				AddParametersOf(argument, parameters);
			}
		}

		std::vector<Binding> bindings_;
		std::map<std::wstring, int> free_objects_;
		std::map<std::tuple<NodeType, std::wstring, std::size_t>, int> symbols_;
		int parameter_count_ = 0;
		int skolem_count_ = 0;
	};

	// An append-only store of linked lists. Lists can share their tails, so saving
	// and restoring a search state only copies the index of its first item.
	template<typename T>
	class ListStore
	{
	public:
		struct Item
		{
			T value;
			int next;
		};

		int Push(T value, int next)
		{
			items_.push_back({ std::move(value), next });
			return static_cast<int>(items_.size()) - 1;
		}
		const Item& operator[](int ix) const { return items_[ix]; }

	private:
		std::vector<Item> items_;
	};

	// A free-variable tableau. Each branch is a case whose goals are all assumed to
	// hold, and it closes when two of its literals contradict each other. The
	// statement is refuted once every branch is closed by one choice of variables.
	class Tableau
	{
	public:
		Tableau(const Problem& problem, int variable_limit, int& steps)
			: problem_(problem), terms_(problem.terms), variable_limit_(variable_limit), steps_(steps)
		{}

		bool Close()
		{
			state_.branch.goals = goals_.Push({ problem_.root, None }, None);
			while (++steps_ <= MaxSteps)
			{
				Outcome outcome = Expand();
				if (outcome == Outcome::Stuck) outcome = Backtrack();
				if (outcome != Outcome::Continue) return outcome == Outcome::Refuted;
			}
			return false;
		}

		bool HitVariableLimit() const { return hit_variable_limit_; }

		std::vector<Contradiction> Contradictions() const
		{
			std::vector<Contradiction> result;
			for (int ix = state_.closures; ix != None; ix = closures_[ix].next)
			{
				const Closure& closure = closures_[ix].value;
				Node statement = ToNode(closure.literal);
				Node opposite = ToNode(closure.opposite);
				const auto is_same = [&](const Contradiction& other)
				{
					return (other.statement == statement && other.opposite == opposite)
						|| (other.statement == opposite && other.opposite == statement);
				};
				if (std::none_of(result.begin(), result.end(), is_same))
				{
					result.push_back({ std::move(statement), std::move(opposite) });
				}
			}
			std::reverse(result.begin(), result.end());
			return result;
		}

	private:
		enum class Outcome
		{
			Continue,
			Stuck,
			Refuted
		};

		struct Goal
		{
			int formula;
			int instances;
		};

		struct Instance
		{
			int parameter;
			int variable;
		};

		struct Literal
		{
			int formula;
			std::vector<int> arguments;
		};

		struct Closure
		{
			int literal;
			int opposite;
		};

		struct Branch
		{
			int goals = None;
			int used_universals = None;
			int literals = None;
			int variable_count = 0;
		};

		struct State
		{
			Branch branch;
			int open_branches = None;
			int closures = None;
		};

		struct Choice
		{
			State state;
			int literal;
			int next_candidate;
			std::size_t trail_size;
		};

		Outcome Expand()
		{
			Branch& branch = state_.branch;
			if (branch.goals == None)
			{
				if (branch.used_universals == None) return Outcome::Stuck;
				for (int ix = branch.used_universals; ix != None; ix = goals_[ix].next)
				{
					branch.goals = goals_.Push(goals_[ix].value, branch.goals);
				}
				branch.used_universals = None;
			}

			const Goal goal = goals_[branch.goals].value;
			branch.goals = goals_[branch.goals].next;
			const Formula& formula = problem_.formulas[goal.formula];
			switch (formula.kind)
			{
				case FormulaKind::All:
					for (auto child = formula.children.rbegin(); child != formula.children.rend(); ++child)
					{
						branch.goals = goals_.Push({ *child, goal.instances }, branch.goals);
					}
					return Outcome::Continue;

				case FormulaKind::Any:
					for (auto child = formula.children.rbegin(); child != formula.children.rend(); ++child)
					{
						Branch new_branch = branch;
						new_branch.goals = goals_.Push({ *child, goal.instances }, branch.goals);
						state_.open_branches = branches_.Push(new_branch, state_.open_branches);
					}
					return NextBranch();

				case FormulaKind::ForAll:
				{
					if (branch.variable_count == variable_limit_)
					{
						hit_variable_limit_ = true;
						return Outcome::Continue;
					}
					branch.variable_count++;
					branch.used_universals = goals_.Push(goal, branch.used_universals);
					const int variable = NewVariable();
					const int instances = instances_.Push({ formula.parameter, variable }, goal.instances);
					branch.goals = goals_.Push({ formula.children[0], instances }, branch.goals);
					return Outcome::Continue;
				}

				case FormulaKind::Literal:
				{
					Literal literal{ goal.formula, {} };
					for (const int argument : formula.arguments)
					{
						literal.arguments.push_back(Instantiate(argument, goal.instances));
					}
					const int literal_ix = literals_.Push(std::move(literal), branch.literals);
					return CloseBranch(literal_ix, branch.literals);
				}
			}
			return Outcome::Stuck;
		}

		// Closes the branch with the first candidate that contradicts the literal.
		// Closing it without choosing any variables leaves nothing to reconsider.
		Outcome CloseBranch(int literal_ix, int candidate)
		{
			const Literal& literal = literals_[literal_ix].value;
			const Formula& formula = problem_.formulas[literal.formula];
			for (; candidate != None; candidate = literals_[candidate].next)
			{
				const Literal& other = literals_[candidate].value;
				const Formula& other_formula = problem_.formulas[other.formula];
				if (other_formula.symbol != formula.symbol || other_formula.positive == formula.positive) continue;

				const std::size_t trail_size = trail_.size();
				if (!UnifyAll(literal.arguments, other.arguments))
				{
					Undo(trail_size);
					continue;
				}
				if (trail_.size() > trail_size)
				{
					choices_.push_back({ state_, literal_ix, literals_[candidate].next, trail_size });
				}
				state_.closures = closures_.Push({ candidate, literal_ix }, state_.closures);
				return NextBranch();
			}

			state_.branch.literals = literal_ix;
			return Outcome::Continue;
		}

		Outcome NextBranch()
		{
			if (state_.open_branches == None) return Outcome::Refuted;
			state_.branch = branches_[state_.open_branches].value;
			state_.open_branches = branches_[state_.open_branches].next;
			return Outcome::Continue;
		}

		Outcome Backtrack()
		{
			if (choices_.empty()) return Outcome::Stuck;
			const Choice choice = choices_.back();
			choices_.pop_back();
			Undo(choice.trail_size);
			state_ = choice.state;
			return CloseBranch(choice.literal, choice.next_candidate);
		}

		int NewVariable()
		{
			values_.push_back(None);
			terms_.push_back({ TermKind::Variable, static_cast<int>(values_.size()) - 1, {} });
			return static_cast<int>(terms_.size()) - 1;
		}

		int Instantiate(int term_ix, int instances)
		{
			if (terms_[term_ix].kind == TermKind::Parameter)
			{
				while (instances_[instances].value.parameter != terms_[term_ix].id)
				{
					instances = instances_[instances].next;
				}
				return instances_[instances].value.variable;
			}
			if (terms_[term_ix].arguments.empty()) return term_ix;

			Term term = terms_[term_ix];
			for (int& argument : term.arguments)
			{
				argument = Instantiate(argument, instances);
			}
			terms_.push_back(std::move(term));
			return static_cast<int>(terms_.size()) - 1;
		}

		int Resolve(int term) const
		{
			while (terms_[term].kind == TermKind::Variable && values_[terms_[term].id] != None)
			{
				term = values_[terms_[term].id];
			}
			return term;
		}

		bool Occurs(int variable, int term) const
		{
			term = Resolve(term);
			if (term == variable) return true;
			const std::vector<int>& arguments = terms_[term].arguments;
			return std::any_of(arguments.begin(), arguments.end(),
				[&](int argument) { return Occurs(variable, argument); });
		}

		bool Unify(int lhs, int rhs)
		{
			lhs = Resolve(lhs);
			rhs = Resolve(rhs);
			if (lhs == rhs) return true;
			if (terms_[lhs].kind != TermKind::Variable) std::swap(lhs, rhs);
			if (terms_[lhs].kind == TermKind::Variable)
			{
				if (Occurs(lhs, rhs)) return false;
				values_[terms_[lhs].id] = rhs;
				trail_.push_back(terms_[lhs].id);
				return true;
			}
			return terms_[lhs].id == terms_[rhs].id && UnifyAll(terms_[lhs].arguments, terms_[rhs].arguments);
		}

		bool UnifyAll(const std::vector<int>& lhs, const std::vector<int>& rhs)
		{
			for (std::size_t i = 0; i < lhs.size(); ++i)
			{
				if (!Unify(lhs[i], rhs[i])) return false;
			}
			return true;
		}

		void Undo(std::size_t trail_size)
		{
			while (trail_.size() > trail_size)
			{
				values_[trail_.back()] = None;
				trail_.pop_back();
			}
		}

		std::wstring NameOf(int term_ix) const
		{
			term_ix = Resolve(term_ix);
			const Term& term = terms_[term_ix];
			if (term.kind == TermKind::Variable) return L"any_" + std::to_wstring(term.id + 1);

			std::wstring name = problem_.function_names[term.id];
			for (std::size_t i = 0; i < term.arguments.size(); ++i)
			{
				name += (i == 0 ? L"(" : L", ") + NameOf(term.arguments[i]);
			}
			return term.arguments.empty() ? name : name + L')';
		}

		Node ToNode(int literal_ix) const
		{
			const Literal& literal = literals_[literal_ix].value;
			const Formula& formula = problem_.formulas[literal.formula];
			Node node = *formula.source;
			for (std::size_t i = 0; i < literal.arguments.size(); ++i)
			{
				node.subnodes[i] = Object(ObjectData(NameOf(literal.arguments[i])));
			}
			return formula.positive ? node : NOT(node);
		}

		const Problem& problem_;
		std::vector<Term> terms_;
		std::vector<int> values_;
		std::vector<int> trail_;
		int variable_limit_;
		int& steps_;
		bool hit_variable_limit_ = false;

		ListStore<Goal> goals_;
		ListStore<Instance> instances_;
		ListStore<Literal> literals_;
		ListStore<Closure> closures_;
		ListStore<Branch> branches_;
		State state_;
		std::vector<Choice> choices_;
	};
}

std::optional<std::vector<Contradiction>> Refute(const Node& statement)
{
	const Problem problem(statement);
	int steps = 0;
	for (int variable_limit = 1; variable_limit <= MaxVariablesPerBranch; ++variable_limit)
	{
		Tableau tableau(problem, variable_limit, steps);
		if (tableau.Close()) return tableau.Contradictions();
		if (!tableau.HitVariableLimit() || steps > MaxSteps) break;
	}
	return std::nullopt;
}

FOUNDATIONAL_NAMESPACE_END
