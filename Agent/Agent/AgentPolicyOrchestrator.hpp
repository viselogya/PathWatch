/**
 * @file AgentPolicyOrchestrator.hpp
 * @brief Периодический опрос политики с сервера и согласованное применение к инъекциям и хукам.
 * @project Agent
 */

#pragma once

namespace agent::remote
{
	class RemotePolicyClient;

	struct PolicyConfig;
}

namespace agent::policy
{
	struct MonitoringPolicySnapshot;
}

class ProcessInjectionCoordinator;

class HookPolicyBroadcaster;

/**
 * @brief Опрос HTTP API политики и доставка снимка координатору инъекций и широковещателю в pipe.
 */
class AgentPolicyOrchestrator
{
public:

	AgentPolicyOrchestrator(
		agent::remote::RemotePolicyClient& policyClient,
		ProcessInjectionCoordinator& coordinator,
		HookPolicyBroadcaster& broadcaster,
		const agent::remote::PolicyConfig& config);

	~AgentPolicyOrchestrator();

	AgentPolicyOrchestrator(const AgentPolicyOrchestrator&) = delete;

	AgentPolicyOrchestrator& operator=(const AgentPolicyOrchestrator&) = delete;

	void Start();

	void Stop() noexcept;

private:

	void PollLoop(std::stop_token stopToken);

	void ApplyPolicySnapshot(std::shared_ptr<const agent::policy::MonitoringPolicySnapshot> snapshot);

private:

	agent::remote::RemotePolicyClient& m_policyClient;
	ProcessInjectionCoordinator& m_coordinator;
	HookPolicyBroadcaster& m_broadcaster;
	const agent::remote::PolicyConfig& m_config;

	uint64_t m_currentRevision = 0;
	std::mutex m_revisionMutex;

	std::jthread m_pollThread;
};
