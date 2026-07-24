#pragma once
#include <memory>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <string>
#include <iostream>
#include <vector>
#include <clocale>
#include <locale>
#include <set>
#include <functional>
#include <algorithm>
#include <stdexcept>

template <typename T>
using Ref = std::shared_ptr<T>;

template <typename T, typename... Args>
Ref<T> CreateRef(Args&&... args)
{
	return std::make_shared<T>(std::forward<Args>(args)...);
}

#define RY_CORE_ERROR(...) ((void)0)

using Size = std::size_t;

#ifdef _MSC_VER
#define RY_DEBUGBREAK() __debugbreak()
#else
#define RY_DEBUGBREAK() ((void)0)
#endif

#define WNSTN_FOUNDATIONAL_BEGIN_NAMESPACE namespace Winston { namespace Math { namespace Foundational {
#define WNSTN_FOUNDATIONAL_END_NAMESPACE }}}

WNSTN_FOUNDATIONAL_BEGIN_NAMESPACE

inline constexpr wchar_t TruthName[] = L"TRUE";
inline constexpr wchar_t FalsityName[] = L"FALSE";

namespace util {

	template <typename T>
	inline bool IsSubsetOf(std::vector<T> set1, std::vector<T> set2)
	{
		for (int s1_ix = 0; s1_ix < set1.size(); s1_ix++)
		{
			bool is_in = false;
			for (int s2_ix = 0; s2_ix < set2.size(); s2_ix++)
			{
				if (set1[s1_ix] == set2[s2_ix])
				{
					is_in = true;
					break;
				}
			}

			if (!is_in) return false;
		}
		return true;
	}

	template <typename T>
	inline bool SetEquals(std::vector<T> set1, std::vector<T> set2)
	{
		return IsSubsetOf(set1, set2) && IsSubsetOf(set2, set1);
	}



	inline std::wstring ReplaceAll(std::wstring str, const std::wstring& from, const std::wstring& to) {
		std::size_t start_pos = 0;
		while ((start_pos = str.find(from, start_pos)) != std::wstring::npos) {
			str.replace(start_pos, from.length(), to);
			start_pos += to.length(); // Handles case where 'to' is a substring of 'from'
		}
		return str;
	}

	template<typename T>
	inline std::vector<T> Without(std::vector<T> A, const T& x)
	{
		std::vector<T> r;
		for (T t : A)
		{
			if (t != x)
			{
				r.push_back(t);
			}
		}
		return r;
	}
}

struct QuantifierStatementInfo;
struct ReductionInfo;

class Node;
class Object;

class NodeHashFn;

typedef std::function<std::wstring(std::wstring, const std::vector<Node>&)> APFDToStringFn;

WNSTN_FOUNDATIONAL_END_NAMESPACE