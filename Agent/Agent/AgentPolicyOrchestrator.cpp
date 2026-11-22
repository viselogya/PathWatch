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
    const agent::remote::PolicyConfig& config,
    std::string agentInstanceId)
    : m_policyClient(policyClient), m_coordinator(coordinator), m_broadcaster(broadcaster),
      m_config(config), m_agentInstanceId(std::move(agentInstanceId))
{
}

AgentPolicyOrchestrator::~AgentPolicyOrchestrator()
{
    Stop();
}

void AgentPolicyOrchestrator::Start()
{
    if (!m_config.enabled)
        return;
    m_pollThread = std::jthread([this](std::stop_token stop) { PollLoop(stop); });
    m_statusThread = std::jthread([this](std::stop_token stop) { StatusLoop(stop); });
}

void AgentPolicyOrchestrator::Stop() noexcept
{
    m_statusThread.request_stop();
    m_pollThread.request_stop();
    if (m_pollThread.joinable())
        m_pollThread.join();
    if (m_statusThread.joinable())
        m_statusThread.join();
}

void AgentPolicyOrchestrator::PollLoop(std::stop_token stopToken)
{
    const auto interval = std::chrono::seconds((std::max)(m_config.pollIntervalSec, 1));
    std::mutex mutex;
    std::condition_variable_any wait;
    while (!stopToken.stop_requested())
    {
        auto snapshot = m_policyClient.FetchPolicy();
        if (snapshot && snapshot->revision > m_currentRevision)
        {
            m_currentRevision = snapshot->revision;
            const auto shared = std::shared_ptr<const agent::policy::MonitoringPolicySnapshot>(std::move(snapshot));
            m_broadcaster.Push(shared);
            m_coordinator.OnPolicyChanged(shared);
            spdlog::info("Applied policy revision {} ({} targets, {} copy rules)",
                m_currentRevision, shared->targetProcessNames.size(), shared->copyRules.size());
        }
        std::unique_lock lock(mutex);
        wait.wait_for(lock, stopToken, interval, [] { return false; });
    }
}

void AgentPolicyOrchestrator::StatusLoop(std::stop_token stopToken)
{
    std::mutex mutex;
    std::condition_variable_any wait;
    while (!stopToken.stop_requested())
    {
        try
        {
            auto processes = nlohmann::json::array();
            for (const auto& status : m_broadcaster.GetStatuses())
            {
                processes.push_back({{"pid", status.pid}, {"process", status.process},
                    {"revision", status.revision ? nlohmann::json(*status.revision) : nlohmann::json(nullptr)}});
            }
            m_policyClient.ReportStatus(nlohmann::json{
                {"agent_id", m_agentInstanceId}, {"processes", std::move(processes)}}.dump());
        }
        catch (const std::exception& ex)
        {
            spdlog::warn("Policy status update failed: {}", ex.what());
        }
        std::unique_lock lock(mutex);
        wait.wait_for(lock, stopToken, std::chrono::seconds(2), [] { return false; });
    }
}
