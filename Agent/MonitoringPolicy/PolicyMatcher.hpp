/**
 * @file PolicyMatcher.hpp
 * @brief Сопоставление пути процесса со списком целевых имён файлов из политики.
 * @project MonitoringPolicy
 */

#pragma once

#include "MonitoringPolicySnapshot.hpp"

namespace agent::policy {

/**
 * @brief Сравнивает имя файла из полного пути с каждым элементом политики (регистронезависимо).
 */
inline bool MatchesProcess(std::wstring_view processPath, const MonitoringPolicySnapshot& policy)
{
	if (policy.targetProcessNames.empty())
	{
		return false;
	}

	std::wstring fileName = std::filesystem::path(processPath).filename().wstring();
	std::transform(fileName.begin(), fileName.end(), fileName.begin(), ::towlower);

	for (const auto& target : policy.targetProcessNames)
	{
		if (fileName == target)
		{
			return true;
		}
	}

	return false;
}

} // namespace agent::policy
