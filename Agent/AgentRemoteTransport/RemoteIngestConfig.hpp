/**
 * @file RemoteIngestConfig.hpp
 * @brief Параметры отправки событий ФС на HTTP endpoint (ingest).
 * @project AgentRemoteTransport
 */

#pragma once

namespace agent::remote {

/**
 * @brief Настройки HTTP-отправки protobuf-событий на сервер приёма.
 */
struct RemoteIngestConfig
{
	bool enabled = false;
	std::string agentInstanceId;
	std::string host = "127.0.0.1";
	int port = 8080;
	std::string path = "/api/v1/fs-events";
	int connectionTimeoutSec = 3;
	int readTimeoutSec = 3;
};

} // namespace agent::remote
