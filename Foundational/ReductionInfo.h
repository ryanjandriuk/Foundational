#pragma once
#include "Statements.h"

FOUNDATIONAL_NAMESPACE_BEGIN

enum class ReductionType
{
	None,
	DoubleNegation,
	Associativity,
	Identity,
	Annulment,
	Idempotence,
	Complement,
	DeMorgan,
	SingularAbsorption,
	GroupAbsorption,
	PredistributiveAbsorption,
	Distribution,
	Redundancy,
	QuantifierIndependence,
	QuantifierNegation,
	CompoundQuantifiers,
	QuantifiedIdempotence,
	QuantifiedAbsorption,
	QuantifiedAnnulment,
	ProofByContradiction,
	ImplicationDefinition,
	EquivalenceDefinition
};

struct ReductionInfo
{
	bool acted;
	Node original;
	Node reduced;
	ReductionType type;
	std::vector<Node> info;
	std::vector<ReductionInfo> substeps;

	ReductionInfo()
		: acted(false)
		, original(Node())
		, type(ReductionType::None)
		, info(std::vector<Node>())
		, substeps(std::vector<ReductionInfo>())
	{}

	void RecordInfo(const Node& node)
	{
		if (detail::ReductionTraceEnabled())
		{
			info.push_back(node);
		}
	}

	void RecordInfo(Node&& node)
	{
		if (detail::ReductionTraceEnabled())
		{
			info.push_back(std::move(node));
		}
	}

	void RecordSubstep(const ReductionInfo& substep)
	{
		if (detail::ReductionTraceEnabled())
		{
			substeps.push_back(substep);
		}
	}

	void RecordSubstep(ReductionInfo&& substep)
	{
		if (detail::ReductionTraceEnabled())
		{
			substeps.push_back(std::move(substep));
		}
	}

	std::wstring ToString() const
	{
		std::wstring str;
		switch (type)
		{
			case ReductionType::None:
			{
				if (substeps.size() == 0)
				{
					str = L"";
					return str;
				}

				for (std::size_t i = 0; i < substeps.size() - 1; i++)
				{
					std::wstring substeps_string = substeps[i].ToString();

					if (substeps[i].type != ReductionType::None)
					{
						substeps_string = L"\t" + util::ReplaceAll(substeps_string, L"\n", L"\n\t") + L"\n\n";
					}

					str += substeps_string;
				}

				std::wstring substeps_string = substeps[substeps.size() - 1].ToString();

				if (substeps[substeps.size() - 1].type != ReductionType::None)
				{
					substeps_string = L"\t" + util::ReplaceAll(substeps_string, L"\n", L"\n\t") + L"\n\n";
				}

				str += substeps_string;
			}
			break;

			case ReductionType::DoubleNegation:
				str += L"Double Negation\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::Associativity:
				str += L"Gather Associativity\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::Identity:
				str += L"Identity\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::Annulment:
				str += L"Annulment\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::Idempotence:
				str += L"Idempotent\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::Complement:
				str += L"Complement\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::DeMorgan:
				str += L"DeMorgan's\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::SingularAbsorption:
				str += L"Singular Absorption\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::GroupAbsorption:
				str += L"Group Absorption\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::PredistributiveAbsorption:
				str += L"Predistributive Absorption\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::Distribution:
				str += L"Distribute over and's\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::Redundancy:
				str += L"Redundancy\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::QuantifierIndependence:
				str += L"Independence:\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::QuantifierNegation:
				str += L"Negation of Quantifier:\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::CompoundQuantifiers:
				str += L"Compound Quantifiers:\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::QuantifiedIdempotence:
				str += L"Idempotent:\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::QuantifiedAbsorption:
				str += L"Absorption:\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::QuantifiedAnnulment:
				str += L"Annulment with " + info[3].ToString() + L" in place of " + info[2].ToString() + L":\n";
				str += L"::\t" + info[0].ToString() + L"\n";
				{
					if (substeps.size() == 0)
					{
						str = L"";
						return str;
					}

					for (std::size_t i = 0; i < substeps.size() - 1; i++)
					{
						std::wstring substeps_string = substeps[i].ToString();

						if (substeps[i].type != ReductionType::None)
						{
							substeps_string = L"\t" + util::ReplaceAll(substeps_string, L"\n", L"\n\t") + L"\n\n";
						}

						str += substeps_string;
					}

					std::wstring substeps_string = substeps[substeps.size() - 1].ToString();

					if (substeps[substeps.size() - 1].type != ReductionType::None)
					{
						substeps_string = L"\t" + util::ReplaceAll(substeps_string, L"\n", L"\n\t") + L"\n\n";
					}

					str += substeps_string;
				}
				str += L"->\t" + info[1].ToString();
				break;

			case ReductionType::ProofByContradiction:
				str += L"Proof by Contradiction:\n" + info[0].ToString() + L" -> " + info[1].ToString();
				str += L"\nEvery case of the opposite contradicts itself:";
				for (std::size_t i = 2; i + 1 < info.size(); i += 2)
				{
					str += L"\n\t" + info[i].ToString() + L" and " + info[i + 1].ToString();
				}
				break;

			case ReductionType::ImplicationDefinition:
				str += L"Definition of Logical Implication:\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::EquivalenceDefinition:
				str += L"Definition of Logical Equivalence:\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;
		}

		if (type != ReductionType::None)
		{
			str += L"\nOriginal:\t" + original.ToString() + L"\nReduced:\t" + reduced.ToString();
		}
		return str;
	}
};


FOUNDATIONAL_NAMESPACE_END
