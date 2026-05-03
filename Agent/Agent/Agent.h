/**
 * @file Agent.h
 * @brief Публичный интерфейс процесса агента (мониторинг ФС, доставка событий, политика).
 * @project Agent
 */

#pragma once

struct AgentConfig;
struct FileOperationStruct;

/**
 * @brief Корневой объект агента: IPC с хуком, логи, HTTP-отправка и оркестрация политики.
 */
class Agent
{
public:

	explicit Agent(const AgentConfig& config);

	~Agent();

	void Start();

	void Stop();

private:

	void DataReceivedProcessing(FileOperationStruct& fileOperationStruct);

	struct Impl;

	std::unique_ptr<Impl> m_impl;
};
