/**
 * @file ProcessInjectionCoordinator.cpp
 * @brief Реализация отбора процессов по политике и постановка в очередь инжектора.
 * @project ProcessInjectionCoordinator
 */

#include "pch.h"
#include "ProcessInjectionCoordinator.h"

#include "../ProcessMonitor/ProcessMonitor.h"
#include "../Injector/Injector.h"
#include "../MonitoringPolicy/MonitoringPolicySnapshot.hpp"
#include "../MonitoringPolicy/PolicyMatcher.hpp"

ProcessInjectionCoordinator::ProcessInjectionCoordinator(
	ProcessMonitor& processMonitor,
	Injector& injector,
	std::wstring hookDllPath)
	:
	m_processMonitor(processMonitor),
	m_injector(injector),
	m_hookDllPath(std::move(hookDllPath))
{
}

ProcessInjectionCoordinator::~ProcessInjectionCoordinator()
{
	Stop();
}

void ProcessInjectionCoordinator::Start()
{
	m_processMonitor.StartMonitoring(std::bind_front(&ProcessInjectionCoordinator::AnalyzeInjectionRequirements, this));
	m_injector.Start();

	ReevaluateRunningProcesses();
}

void ProcessInjectionCoordinator::Stop() noexcept
{
	m_processMonitor.StopMonitoring();
	m_injector.Stop();
}

void ProcessInjectionCoordinator::OnPolicyChanged(std::shared_ptr<const agent::policy::MonitoringPolicySnapshot> policy)
{
	{
		std::scoped_lock lock(m_policyMutex);
		m_policy = std::move(policy);
	}

	ReevaluateRunningProcesses();
}

void ProcessInjectionCoordinator::AnalyzeInjectionRequirements(const ProcessInfo& processInfo)
{
	std::shared_ptr<const agent::policy::MonitoringPolicySnapshot> snap;

	{
		std::scoped_lock lock(m_policyMutex);
		snap = m_policy;
	}

	if (snap == nullptr || agent::policy::MatchesProcess(processInfo.path, *snap) == false)
	{
		return;
	}

	if (m_hookDllPath.empty())
	{
		return;
	}

	{
		std::scoped_lock lock(m_injectedMutex);

		if (m_injectedPids.insert(processInfo.pid).second == false)
		{
			return;
		}
	}

	InjectionInfo injectionInfo;
	injectionInfo.dllPath = m_hookDllPath;
	injectionInfo.targetProcessInfo = processInfo;
	m_injector.AddProcessToInject(injectionInfo);
}

void ProcessInjectionCoordinator::ReevaluateRunningProcesses()
{
	try
	{
		auto processes = m_processMonitor.GetProcessesSnapshot();

		for (auto& proc : processes)
		{
			AnalyzeInjectionRequirements(proc);
		}
	}
	catch (const std::exception& ex)
	{
		spdlog::warn("ProcessInjectionCoordinator::ReevaluateRunningProcesses: {}", ex.what());
	}
}
