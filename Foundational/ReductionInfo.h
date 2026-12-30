#pragma once
#include "Statements.h"

FOUNDATIONAL_NAMESPACE_BEGIN

enum class ReductionType
{
	NONE,
	DOUBLE_NEGATION,
	GATHER_ASSOCIATIVITY,
	IDENTITY,
	ANNULMENT,
	CLEANUP,
	IDEMPOTENT,
	COMPLEMENT,
	DEMORGANS,
	SINGULAR_ABSORPTION,
	GROUP_ABSORPTION,
	PREDISTRIBUTIVE_ABSORPTION,
	DISTRIBUTE_ANDS,
	REDUNDANCY,
	QUANTIFIER_INDEPENDENCE,
	NEGATION_OF_QUANTIFIER,
	COMPOUND_QUANTIFIERS,
	QUANT_IDEMPOTENT,
	QUANT_COMPLEMENT,
	QUANT_ABSORPTION,
	QUANT_ANNULMENT,


	DEF_LOGICAL_IMPLICATION,
	DEF_LOGICAL_EQUIVALENCE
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
		, type(ReductionType::NONE)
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
			case ReductionType::NONE:
			{
				if (substeps.size() == 0)
				{
					str = L"";
					return str;
				}

				for (int i = 0; i < substeps.size() - 1; i++)
				{
					std::wstring substeps_string = substeps[i].ToString();

					if (substeps[i].type != ReductionType::NONE)
					{
						substeps_string = L"\t" + util::ReplaceAll(substeps_string, L"\n", L"\n\t") + L"\n\n";
					}

					str += substeps_string;
				}

				std::wstring substeps_string = substeps[substeps.size() - 1].ToString();

				if (substeps[substeps.size() - 1].type != ReductionType::NONE)
				{
					substeps_string = L"\t" + util::ReplaceAll(substeps_string, L"\n", L"\n\t") + L"\n\n";
				}

				str += substeps_string;
			}
			break;

			case ReductionType::DOUBLE_NEGATION:
				str += L"Double Negation\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::GATHER_ASSOCIATIVITY:
				str += L"Gather Associativity\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::IDENTITY:
				str += L"Identity\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::ANNULMENT:
				str += L"Annulment\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::IDEMPOTENT:
				str += L"Idempotent\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::COMPLEMENT:
				str += L"Complement\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::DEMORGANS:
				str += L"DeMorgan's\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::SINGULAR_ABSORPTION:
				str += L"Singluar Absorption\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::GROUP_ABSORPTION:
				str += L"Group Absorption\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::PREDISTRIBUTIVE_ABSORPTION:
				str += L"Predistributive Absorption\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::DISTRIBUTE_ANDS:
				str += L"Distribute over and's\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::REDUNDANCY:
				str += L"Redundancy\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::QUANTIFIER_INDEPENDENCE:
				str += L"Independence:\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::NEGATION_OF_QUANTIFIER:
				str += L"Negation of Quantifier:\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::COMPOUND_QUANTIFIERS:
				str += L"Compound Quantifiers:\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::QUANT_IDEMPOTENT:
				str += L"Idempotent:\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::QUANT_COMPLEMENT:
				str += L"Complement:\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::QUANT_ABSORPTION:
				str += L"Absorption:\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::QUANT_ANNULMENT:
				str += L"Annulment with " + info[3].ToString() + L" in place of " + info[2].ToString() + L":\n";
				str += L"::\t" + info[0].ToString() + L"\n";
				{
					if (substeps.size() == 0)
					{
						str = L"";
						return str;
					}

					for (int i = 0; i < substeps.size() - 1; i++)
					{
						std::wstring substeps_string = substeps[i].ToString();

						if (substeps[i].type != ReductionType::NONE)
						{
							substeps_string = L"\t" + util::ReplaceAll(substeps_string, L"\n", L"\n\t") + L"\n\n";
						}

						str += substeps_string;
					}

					std::wstring substeps_string = substeps[substeps.size() - 1].ToString();

					if (substeps[substeps.size() - 1].type != ReductionType::NONE)
					{
						substeps_string = L"\t" + util::ReplaceAll(substeps_string, L"\n", L"\n\t") + L"\n\n";
					}

					str += substeps_string;
				}
				str += L"->\t" + info[1].ToString();
				break;

			case ReductionType::DEF_LOGICAL_IMPLICATION:
				str += L"Definition of Logical Implication:\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;

			case ReductionType::DEF_LOGICAL_EQUIVALENCE:
				str += L"Definition of Logical Equivalence:\n" + info[0].ToString() + L" -> " + info[1].ToString();
				break;
		}

		if (type != ReductionType::NONE)
		{
			str += L"\nOriginal:\t" + original.ToString() + L"\nReduced:\t" + reduced.ToString();
		}
		return str;
	}
};


FOUNDATIONAL_NAMESPACE_END
