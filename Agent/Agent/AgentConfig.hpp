/**
 * @file AgentConfig.hpp
 * @brief Агрегат настроек агента: логи, ingest, политика; загрузка из JSON.
 * @project Agent
 */

#pragma once

#include "../AgentRemoteTransport/RemoteIngestConfig.hpp"
#include "../AgentRemoteTransport/PolicyConfig.hpp"

/**
 * @brief Полная конфигурация процесса Agent.exe после разбора agent_config.json.
 */
struct AgentConfig
{
	int schemaVersion = 1;
	std::string agentInstanceId;

	struct Logging
	{
		std::filesystem::path agentLogFile;
		std::filesystem::path fsActivityLogFile;
	} logging;

	/** Абсолютный путь к FileSystemHook.dll для удалённого LoadLibraryW (задаётся в JSON явно). */
	struct Injection
	{
		std::filesystem::path hookDllPath;
	} injection;

	agent::remote::RemoteIngestConfig remoteIngest;
	agent::remote::PolicyConfig policy;
};

/**
 * @brief Читает и валидирует JSON-файл конфигурации.
 * @param configPath путь к файлу
 * @param out заполняемая структура
 * @param errorMessage текст ошибки для пользователя
 * @return true при успехе
 */
bool LoadAgentConfigFromJsonFile(const std::filesystem::path& configPath, AgentConfig& out, std::string& errorMessage);
