/**
 * @file AgentPolicyOrchestrator.cpp
 * @brief Реализация цикла опроса и применения ревизий политики.
 * @project Agent
 */

#include "pch.h"
#include "AgentPolicyOrchestrator.hpp"

#include "../AgentRemoteTransport/PolicyConfig.hpp"
#include "../AgentRemoteTransport/RemotePolicyClient.hpp"
#include "../MonitoringPolicy/MonitoringPolicySnapshot.hpp"
#include "../ProcessInjectionCoordinator/ProcessInjectionCoordinator.h"
#include "HookPolicyBroadcaster.hpp"

AgentPolicyOrchestrator::AgentPolicyOrchestrator(
	agent::remote::RemotePolicyClient& policyClient,
	ProcessInjectionCoordinator& coordinator,
	HookPolicyBroadcaster& broadcaster,
	const agent::remote::PolicyConfig& config)
	:
	m_policyClient(policyClient),
	m_coordinator(coordinator),
	m_broadcaster(broadcaster),
	m_config(config)
{
}

AgentPolicyOrchestrator::~AgentPolicyOrchestrator()
{
	Stop();
}

void AgentPolicyOrchestrator::Start()
{
	if (m_config.enabled == false)
	{
		spdlog::info("AgentPolicyOrchestrator: policy polling disabled");

		return;
	}

	m_pollThread = std::jthread(std::bind_front(&AgentPolicyOrchestrator::PollLoop, this));

	spdlog::info("AgentPolicyOrchestrator: polling {}:{}{} every {}s",
		m_config.host, m_config.port, m_config.path, m_config.pollIntervalSec);
}

void AgentPolicyOrchestrator::Stop() noexcept
{
	m_pollThread.request_stop();

	if (m_pollThread.joinable())
	{
		m_pollThread.join();
	}
}

void AgentPolicyOrchestrator::PollLoop(std::stop_token stopToken)
{
	const auto interval = std::chrono::seconds(m_config.pollIntervalSec > 1 ? m_config.pollIntervalSec : 1);

	while (stopToken.stop_requested() == false)
	{
		auto snap = m_policyClient.FetchPolicy();

		if (snap != nullptr)
		{
			auto shared = std::shared_ptr<const agent::policy::MonitoringPolicySnapshot>(std::move(snap));
			ApplyPolicySnapshot(std::move(shared));
		}
		else if (m_config.staleBehavior != "keep_last")
		{
			// При сбое запроса применяем пустой снимок (отключение телеметрии/инъекций по конфигу).
			agent::policy::MonitoringPolicySnapshot empty{};
			empty.revision = m_currentRevision;
			ApplyPolicySnapshot(std::make_shared<const agent::policy::MonitoringPolicySnapshot>(std::move(empty)));
		}

		std::stop_callback cb(stopToken, [] {});

		std::this_thread::sleep_for(interval);
	}
}

void AgentPolicyOrchestrator::ApplyPolicySnapshot(std::shared_ptr<const agent::policy::MonitoringPolicySnapshot> snapshot)
{
	if (snapshot == nullptr)
	{
		return;
	}

	std::scoped_lock lock(m_revisionMutex);

	if (snapshot->revision <= m_currentRevision)
	{
		return;
	}

	m_currentRevision = snapshot->revision;

	spdlog::info("AgentPolicyOrchestrator: applying policy revision {} ({} target processes)",
		snapshot->revision, snapshot->targetProcessNames.size());

	m_coordinator.OnPolicyChanged(snapshot);
	m_broadcaster.Push(std::move(snapshot));
}
