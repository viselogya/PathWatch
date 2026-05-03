/**
 * @file CommunicationWithAgent.h
 * @brief Клиент pipe со стороны хука: ленивое подключение и отправка кадров.
 * @project CommunicationWithFileSystemHook
 */

#pragma once

namespace ipc::transport
{
	class PipeClient;

	class PipeConnection;
}

struct FileOperationStruct;

/**
 * @brief Потокобезопасная отправка события; при обрыве — переподключение и повтор кадра.
 */
class CommunicationWithAgent
{
public:

	explicit CommunicationWithAgent(const std::string& pipeName);

	bool Send(FileOperationStruct&& fileOperationStruct);

private:

	bool EnsureConnected();

	std::unique_ptr<ipc::transport::PipeClient> m_pipeClient;
	std::shared_ptr<ipc::transport::PipeConnection> m_connection;
	std::mutex m_mutex;
};
