/**
 * @file ProcessMonitor.h
 * @brief Подписка на ETW-события создания процессов и снимок списка процессов.
 * @project ProcessMonitor
 *
 * @note Типы ProcessInfo подключаются через pch.h проекта (без #include в этом файле).
 */

#pragma once

using ProcessEventCallback = std::function<void(ProcessInfo& processInfo)>;

/**
 * @brief Трассировка krabs и фоновый поток; уведомляет о новых процессах по callback.
 */
class ProcessMonitor
{
public:

	~ProcessMonitor();

	void StartMonitoring(ProcessEventCallback&& callback);

	void StopMonitoring() noexcept;

	std::vector<ProcessInfo> GetProcessesSnapshot();

private:

	ProcessArchitecture GetProcessArchitecture(DWORD pid);

	void Monitoring(ProcessEventCallback&& callback);

private:

	krabs::user_trace m_trace{ L"MySystemTrace" };
	std::jthread m_workerThread;
	bool m_isRunning = false;
};
