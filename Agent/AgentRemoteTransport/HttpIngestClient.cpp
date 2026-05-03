/**
 * @file HttpIngestClient.cpp
 * @brief Реализация HTTP POST с телом RemoteIngestEnvelope.
 * @project AgentRemoteTransport
 */

#include "pch.h"
#include "HttpIngestClient.h"

#include "RemoteIngestConfig.hpp"
#include "RemoteIngestSerialization.hpp"

#include <httplib.h>

namespace agent::remote {

struct HttpIngestClient::Impl
{
	RemoteIngestConfig m_config;
	std::unique_ptr<httplib::Client> m_client;
	std::mutex m_mutex;
};

HttpIngestClient::HttpIngestClient(const RemoteIngestConfig& config)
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

HttpIngestClient::~HttpIngestClient() = default;

void HttpIngestClient::SendNoThrow(const FileOperationStruct& data) noexcept
{
	if (m_impl->m_config.enabled == false || m_impl->m_client == nullptr)
	{
		return;
	}

	try
	{
		const std::string body = SerializeRemoteIngestEnvelope(data, m_impl->m_config.agentInstanceId);

		if (body.empty())
		{
			spdlog::warn("HttpIngestClient: failed to build RemoteIngestEnvelope");

			return;
		}

		std::lock_guard lock(m_impl->m_mutex);

		auto res = m_impl->m_client->Post(
			m_impl->m_config.path,
			body,
			"application/x-protobuf");

		if (res == nullptr)
		{
			spdlog::warn("HttpIngestClient: POST failed (connection error to {}:{})",
				m_impl->m_config.host, m_impl->m_config.port);
		}
		else if (res->status >= 400)
		{
			spdlog::warn("HttpIngestClient: POST returned HTTP {}", res->status);
		}
	}
	catch (const std::exception& ex)
	{
		spdlog::warn("HttpIngestClient: exception: {}", ex.what());
	}
	catch (...)
	{
		spdlog::warn("HttpIngestClient: unknown exception");
	}
}

} // namespace agent::remote
