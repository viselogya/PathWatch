/**
 * @file PolicyConfig.hpp
 * @brief Параметры HTTP-клиента опроса политики (хост, путь, интервал, поведение при сбое).
 * @project AgentRemoteTransport
 */

#pragma once

namespace agent::remote {

/**
 * @brief Настройки удалённой политики, читаемые из JSON конфигурации агента.
 */
struct PolicyConfig
{
	bool enabled = false;
	std::string host = "127.0.0.1";
	int port = 8080;
	std::string path = "/api/v1/policy";
	int pollIntervalSec = 10;
	std::string staleBehavior = "keep_last";
	int connectionTimeoutSec = 3;
	int readTimeoutSec = 3;
};

} // namespace agent::remote
