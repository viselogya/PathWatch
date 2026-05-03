/**
 * @file ProcessInjectionCoordinator.h
 * @brief Связка монитора процессов и инжектора: решение «кого колоть» по политике.
 * @project ProcessInjectionCoordinator
 */

#pragma once

namespace agent::policy
{
	struct MonitoringPolicySnapshot;
}

class ProcessMonitor;

struct ProcessInfo;

class Injector;

/**
 * @brief По снимку политики решает инъекцию DLL; избегает повторной инъекции в тот же PID.
 */
class ProcessInjectionCoordinator
{
public:

	explicit ProcessInjectionCoordinator(
		ProcessMonitor& processMonitor,
		Injector& injector,
		std::wstring hookDllPath);

	~ProcessInjectionCoordinator();

	void Start();

	void Stop() noexcept;

	void OnPolicyChanged(std::shared_ptr<const agent::policy::MonitoringPolicySnapshot> policy);

private:

	void AnalyzeInjectionRequirements(const ProcessInfo& processInfo);

	void ReevaluateRunningProcesses();

private:

	ProcessMonitor& m_processMonitor;
	Injector& m_injector;

	/** Полный путь к DLL для LoadLibraryW в целевом процессе (из конфигурации агента). */
	std::wstring m_hookDllPath;

	std::shared_ptr<const agent::policy::MonitoringPolicySnapshot> m_policy;
	std::mutex m_policyMutex;

	std::set<uint32_t> m_injectedPids;
	std::mutex m_injectedMutex;
};
