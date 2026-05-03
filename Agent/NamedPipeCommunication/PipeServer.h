/**
 * @file PipeServer.h
 * @brief Сервер именованного pipe: AcceptLoop и поток на каждое подключение.
 * @project NamedPipeCommunication
 */

#pragma once

namespace ipc::transport {

class PipeConnection;

/**
 * @brief Создаёт pipe с DACL для текущего пользователя и All Application Packages; вызывает handler на клиента.
 */
class PipeServer
{
public:

	using ConnectionHandler = std::function<void(std::shared_ptr<PipeConnection>)>;

	PipeServer(const std::string& pipeName, ConnectionHandler handler);

	~PipeServer();

	PipeServer(const PipeServer&) = delete;

	PipeServer& operator=(const PipeServer&) = delete;

	void Start();

	void Stop() noexcept;

	bool IsRunning() const;

private:

	void AcceptLoop();

private:

	std::string m_pipeName;
	ConnectionHandler m_handler;
	std::atomic<bool> m_running{ false };
	std::thread m_acceptThread;

	std::mutex m_clientsMutex;
	std::vector<std::shared_ptr<PipeConnection>> m_connections;
	std::vector<std::thread> m_clientThreads;
};

} // namespace ipc::transport
