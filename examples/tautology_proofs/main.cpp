#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#endif
#include <Foundational/Foundational.h>

#include <iostream>
#include <locale>
#include <stdexcept>
#include <vector>

using namespace Foundational;

namespace
{
	constexpr bool ShowReductionInfo = true;

	struct Proof
	{
		const wchar_t* name;
		const wchar_t* interpretation;
		const wchar_t* formula;
		Node implication;
	};

	std::vector<Proof> CommonProofs()
	{
		Proposition p('P');
		Proposition q('Q');
		Proposition r('R');
		Proposition rational_hypothesis('H');
		Proposition lowest_terms('L');
		Proposition numerator_even('M');
		Proposition denominator_even('N');
		Proposition finitely_many_primes('F');
		Proposition divisor_is_listed('J');
		Proposition divides_prime_product('D');
		Proposition divides_product_plus_one('S');

		Object x('x');
		Object a('a');
		Object b('b');
		Object d('d');
		Object c('c');
		Object prime_candidate('q');
		Object product('m');
		Predicate is_a('A');
		Predicate is_b('B');
		Predicate prime(L"Prime");
		Predicate divides(L"|", InlineRelationToString);

		return {
			{
				L"Modus ponens",
				L"If P implies Q and P holds, then Q holds.",
				L"((P -> Q) and P) -> Q",
				IMPLIES(AND(IMPLIES(p, q), p), q)
			},
			{
				L"Implication chaining",
				L"If P implies Q and Q implies R, then P implies R.",
				L"((P -> Q) and (Q -> R)) -> (P -> R)",
				IMPLIES(
					AND(IMPLIES(p, q), IMPLIES(q, r)),
					IMPLIES(p, r))
			},
			{
				L"Contrapositive",
				L"If P implies Q, then not-Q implies not-P.",
				L"(P -> Q) -> (not Q -> not P)",
				IMPLIES(
					IMPLIES(p, q),
					IMPLIES(NOT(q), NOT(p)))
			},
			{
				L"Proof by cases",
				L"If P or Q holds and either case implies R, then R holds.",
				L"((P or Q) and (P -> R) and (Q -> R)) -> R",
				IMPLIES(
					AND(OR(p, q), IMPLIES(p, r), IMPLIES(q, r)),
					r)
			},
			{
				L"Universal specialization",
				L"If every A is a B and a is an A, then a is a B.",
				L"((forall x, A(x) -> B(x)) and A(a)) -> B(a)",
				IMPLIES(
					AND(
						FOR_ALL(x, IMPLIES(is_a(x), is_b(x))),
						is_a(a)),
					is_b(a))
			},
			{
				L"Euclid's lemma application",
				L"A prime dividing ab but not a must divide b.",
				L"((forall d, Prime(d) and d|ab -> d|a or d|b) and Prime(q) and q|ab and not q|a) -> q|b",
				IMPLIES(
					AND(
						FOR_ALL(
							d,
							IMPLIES(
								AND(prime(d), divides(d, product)),
								OR(divides(d, a), divides(d, b)))),
						prime(prime_candidate),
						divides(prime_candidate, product),
						NOT(divides(prime_candidate, a))),
					divides(prime_candidate, b))
			},
			{
				L"Divisibility of a linear combination",
				L"Every common divisor of a and b divides an integer linear combination c.",
				L"((forall d, (d|a and d|b) -> d|c) and q|a and q|b) -> q|c",
				IMPLIES(
					AND(
						FOR_ALL(
							d,
							IMPLIES(
								AND(divides(d, a), divides(d, b)),
								divides(d, c))),
						divides(prime_candidate, a),
						divides(prime_candidate, b)),
					divides(prime_candidate, c))
			},
			{
				L"Outline of the irrationality of sqrt(2)",
				L"The propositional skeleton of the parity argument. Every number theory step is a premise.",
				L"((H -> L) and (H -> M) and (M -> N) and ((M and N) -> not L)) -> not H",
				IMPLIES(
					AND(
						IMPLIES(rational_hypothesis, lowest_terms),
						IMPLIES(rational_hypothesis, numerator_even),
						IMPLIES(numerator_even, denominator_even),
						IMPLIES(
							AND(numerator_even, denominator_even),
							NOT(lowest_terms))),
					NOT(rational_hypothesis))
			},
			{
				L"Outline of Euclid's theorem on primes",
				L"The propositional skeleton of the proof. Every number theory step is a premise.",
				L"((F -> J) and (J -> D) and (F -> S) and ((D and S) -> FALSE)) -> not F",
				IMPLIES(
					AND(
						IMPLIES(finitely_many_primes, divisor_is_listed),
						IMPLIES(divisor_is_listed, divides_prime_product),
						IMPLIES(finitely_many_primes, divides_product_plus_one),
						IMPLIES(
							AND(divides_prime_product, divides_product_plus_one),
							Falsity)),
					NOT(finitely_many_primes))
			}
		};
	}

	bool ShowProof(const Proof& proof)
	{
		Node reduced = proof.implication;
		const ReductionInfo reduction_info = reduced.Reduce({
			ShowReductionInfo
				? ReductionTraceMode::Full
				: ReductionTraceMode::None
		});
		const bool is_tautology = reduced == Truth;

		std::wcout
			<< (is_tautology ? L"[proved] " : L"[failed] ")
			<< proof.name << L'\n'
			<< L"  " << proof.interpretation << L'\n'
			<< L"  implication: " << proof.formula << L'\n'
			<< L"  reduces to:  " << reduced << L"\n\n";

		if constexpr (ShowReductionInfo)
		{
			std::wcout << reduction_info.ToString() << L"\n\n";
		}

		return is_tautology;
	}

	std::locale OutputLocale()
	{
#ifdef _WIN32
		const std::vector<const char*> names = { ".UTF-8" };
#else
		const std::vector<const char*> names = { "", "C.UTF-8", "en_US.UTF-8" };
#endif
		for (const char* name : names)
		{
			try
			{
				return std::locale(name);
			}
			catch (const std::runtime_error&)
			{
			}
		}
		return std::locale::classic();
	}
}

int main()
{
#ifdef _WIN32
	SetConsoleOutputCP(CP_UTF8);
#endif

	const std::locale output_locale = OutputLocale();
	std::locale::global(output_locale);
	std::wcout.imbue(output_locale);

	std::wcout
		<< L"Number-theory lemmas are premises; Foundational verifies the deductions "
		<< L"from those premises.\n\n";

	bool all_proved = true;
	for (const Proof& proof : CommonProofs())
	{
		all_proved &= ShowProof(proof);
	}

	return all_proved ? 0 : 1;
}
