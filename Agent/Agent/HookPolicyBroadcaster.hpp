/**
 * @file HookPolicyBroadcaster.hpp
 * @brief Сервер именованного pipe: рассылает снимок политики подключённым DLL-хукам.
 * @project Agent
 */

#pragma once

namespace agent::policy
{
	struct MonitoringPolicySnapshot;
}

namespace ipc::transport
{
	class PipeServer;

	class PipeConnection;
}

/**
 * @brief Хранит последнюю политику и при подключении клиента сразу отправляет кадр с ревизией и целями.
 */
class HookPolicyBroadcaster
{
public:

	explicit HookPolicyBroadcaster(const std::string& pipeName);

	~HookPolicyBroadcaster();

	HookPolicyBroadcaster(const HookPolicyBroadcaster&) = delete;

	HookPolicyBroadcaster& operator=(const HookPolicyBroadcaster&) = delete;

	void Start();

	void Stop() noexcept;

	void Push(std::shared_ptr<const agent::policy::MonitoringPolicySnapshot> policy);

private:

	void OnHookConnected(std::shared_ptr<ipc::transport::PipeConnection> connection);

	static std::vector<uint8_t> Serialize(const agent::policy::MonitoringPolicySnapshot& snap);

private:

	std::unique_ptr<ipc::transport::PipeServer> m_server;

	std::mutex m_connectionsMutex;
	std::vector<std::shared_ptr<ipc::transport::PipeConnection>> m_connections;

	std::shared_ptr<const agent::policy::MonitoringPolicySnapshot> m_lastPolicy;
	std::mutex m_policyMutex;
};
