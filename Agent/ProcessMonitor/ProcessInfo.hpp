/**
 * @file ProcessInfo.hpp
 * @brief Минимальное описание процесса для инъекции и телеметрии.
 * @project ProcessMonitor
 */

#pragma once

enum class ProcessArchitecture
{
	x64,
	x86,
	unknown
};

/**
 * @brief PID, полный путь к образу и разрядность на момент наблюдения.
 */
struct ProcessInfo
{
	uint32_t pid;
	std::wstring path;
	ProcessArchitecture processArchitecture;
};
