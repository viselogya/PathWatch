/**
 * @file RemotePolicyClient.cpp
 * @brief Реализация опроса сервера политики и разбора JSON.
 * @project AgentRemoteTransport
 */

#include "pch.h"
#include "RemotePolicyClient.hpp"

#include "PolicyConfig.hpp"

#include "../MonitoringPolicy/CopyPolicyWire.hpp"

namespace agent::remote {

struct RemotePolicyClient::Impl
{
	PolicyConfig m_config;
	std::unique_ptr<httplib::Client> m_client;
	std::mutex m_mutex;
};

RemotePolicyClient::RemotePolicyClient(const PolicyConfig& config)
	: m_impl(std::make_unique<Impl>())
{
	m_impl->m_config = config;

	if (m_impl->m_config.enabled == false)
	{
		return;
	}

	m_impl->m_client = std::make_unique<httplib::Client>(m_impl->m_config.host, m_impl->m_config.port);
	m_impl->m_client->set_connection_timeout(m_impl->m_config.connectionTimeoutSec, 0);
	m_impl->m_client->set_read_timeout(m_impl->m_config.readTimeoutSec, 0);
}

RemotePolicyClient::~RemotePolicyClient() = default;

std::unique_ptr<const agent::policy::MonitoringPolicySnapshot> RemotePolicyClient::FetchPolicy() noexcept
{
	if (m_impl->m_config.enabled == false || m_impl->m_client == nullptr)
	{
		return nullptr;
	}

	try
	{
		std::lock_guard lock(m_impl->m_mutex);

		auto res = m_impl->m_client->Get(m_impl->m_config.path);

		if (res == nullptr)
		{
			spdlog::warn("RemotePolicyClient: GET failed (connection error to {}:{})",
				m_impl->m_config.host, m_impl->m_config.port);

			return nullptr;
		}

		if (res->status != 200)
		{
			spdlog::warn("RemotePolicyClient: GET returned HTTP {}", res->status);

			return nullptr;
		}

		return std::make_unique<agent::policy::MonitoringPolicySnapshot>(
			agent::policy::DecodePolicy(nlohmann::json::parse(res->body)));
	}
	catch (const std::exception& ex)
	{
		spdlog::warn("RemotePolicyClient: exception: {}", ex.what());

		return nullptr;
	}
	catch (...)
	{
		spdlog::warn("RemotePolicyClient: unknown exception");

		return nullptr;
	}
}

void RemotePolicyClient::ReportStatus(std::string_view json) noexcept
{
	try
	{
		std::lock_guard lock(m_impl->m_mutex);
		if (m_impl->m_client)
			m_impl->m_client->Post("/api/v1/policy-status", std::string(json), "application/json");
	}
	catch (...)
	{
		spdlog::debug("RemotePolicyClient: could not report policy status");
	}
}

} // namespace agent::remote
