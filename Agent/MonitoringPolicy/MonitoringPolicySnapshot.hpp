/**
 * @file MonitoringPolicySnapshot.hpp
 * @brief Неизменяемый по смыслу снимок политики: ревизия и список имён процессов (нижний регистр).
 * @project MonitoringPolicy
 */

#pragma once

namespace agent::policy {

/**
 * @brief Снимок политики мониторинга, полученный с сервера или применённый по умолчанию.
 */
struct MonitoringPolicySnapshot
{
	uint64_t revision = 0;
	std::vector<std::wstring> targetProcessNames;
};

} // namespace agent::policy
