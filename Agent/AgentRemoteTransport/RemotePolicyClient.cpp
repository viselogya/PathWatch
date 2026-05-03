/**
 * @file RemotePolicyClient.cpp
 * @brief Реализация опроса сервера политики и разбора JSON.
 * @project AgentRemoteTransport
 */

#include "pch.h"
#include "RemotePolicyClient.hpp"

#include "PolicyConfig.hpp"

#include "../CommunicationWithFileSystemHook/PathUtf8.hpp"
#include "../MonitoringPolicy/MonitoringPolicySnapshot.hpp"

#include <httplib.h>
#include <nlohmann/json.hpp>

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

		auto j = nlohmann::json::parse(res->body);

		auto snap = std::make_unique<agent::policy::MonitoringPolicySnapshot>();
		snap->revision = j.value("revision", uint64_t{0});

		if (j.contains("target_processes") && j["target_processes"].is_array())
		{
			for (const auto& item : j["target_processes"])
			{
				if (item.is_string() == false)
				{
					continue;
				}

				std::wstring name = ipc::pathutf8::Utf8ToWide(item.get<std::string>());
				std::transform(name.begin(), name.end(), name.begin(), ::towlower);
				snap->targetProcessNames.push_back(std::move(name));
			}
		}

		return snap;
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

} // namespace agent::remote
