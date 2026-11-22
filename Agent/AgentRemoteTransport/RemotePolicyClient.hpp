/**
 * @file RemotePolicyClient.hpp
 * @brief HTTP-клиент для получения JSON-политики и преобразования в снимок мониторинга.
 * @project AgentRemoteTransport
 */

#pragma once

namespace agent::policy
{
	struct MonitoringPolicySnapshot;
}

namespace agent::remote
{

struct PolicyConfig;

/**
 * @brief Потокобезопасный GET запроса политики; результат — владеющий указатель на снимок или nullptr.
 */
class RemotePolicyClient
{
public:

	explicit RemotePolicyClient(const PolicyConfig& config);

	~RemotePolicyClient();

	RemotePolicyClient(const RemotePolicyClient&) = delete;

	RemotePolicyClient& operator=(const RemotePolicyClient&) = delete;

	std::unique_ptr<const agent::policy::MonitoringPolicySnapshot> FetchPolicy() noexcept;
	void ReportStatus(std::string_view json) noexcept;

private:

	struct Impl;

	std::unique_ptr<Impl> m_impl;
};

} // namespace agent::remote
