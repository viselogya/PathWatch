/**
 * @file CommunicationWithFileSystemHook.h
 * @brief Сервер pipe: приём кадров protobuf от DLL и вызов пользовательского callback.
 * @project CommunicationWithFileSystemHook
 */

#pragma once

namespace ipc::transport
{
	class PipeConnection;

	class PipeServer;
}

struct FileOperationStruct;

using DataReceived = std::function<void(FileOperationStruct&)>;

/**
 * @brief Оборачивает PipeServer и парсит FileSystemHookProtocol в FileOperationStruct.
 */
class CommunicationWithFileSystemHook
{
public:

	CommunicationWithFileSystemHook(const std::string& pipeName);

	~CommunicationWithFileSystemHook();

	void Start(DataReceived&& dataReceivedCallback);

	void Stop() noexcept;

private:

	void ConnectionHandler(std::shared_ptr<ipc::transport::PipeConnection> connection);

private:

	std::unique_ptr<ipc::transport::PipeServer> m_pipeServer;
	DataReceived m_dataReceivedCallback;
};
