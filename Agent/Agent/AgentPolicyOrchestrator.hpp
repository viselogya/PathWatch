#pragma once

namespace agent::remote {
class RemotePolicyClient;
struct PolicyConfig;
}

class ProcessInjectionCoordinator;
class HookPolicyBroadcaster;

class AgentPolicyOrchestrator
{
public:
    AgentPolicyOrchestrator(agent::remote::RemotePolicyClient& policyClient,
        ProcessInjectionCoordinator& coordinator, HookPolicyBroadcaster& broadcaster,
        const agent::remote::PolicyConfig& config, std::string agentInstanceId);
    ~AgentPolicyOrchestrator();
    AgentPolicyOrchestrator(const AgentPolicyOrchestrator&) = delete;
    AgentPolicyOrchestrator& operator=(const AgentPolicyOrchestrator&) = delete;
    void Start();
    void Stop() noexcept;

private:
    void PollLoop(std::stop_token stopToken);
    void StatusLoop(std::stop_token stopToken);

    agent::remote::RemotePolicyClient& m_policyClient;
    ProcessInjectionCoordinator& m_coordinator;
    HookPolicyBroadcaster& m_broadcaster;
    const agent::remote::PolicyConfig& m_config;
    const std::string m_agentInstanceId;
    uint64_t m_currentRevision = 0;
    std::jthread m_pollThread;
    std::jthread m_statusThread;
};
