/**
 * @file PipeClient.h
 * @brief Фабрика клиентских подключений к существующему pipe по имени.
 * @project NamedPipeCommunication
 */

#pragma once

namespace ipc::transport {

class PipeConnection;

/**
 * @brief Открывает pipe через CreateFile и возвращает обёртку PipeConnection.
 */
class PipeClient
{
public:

	explicit PipeClient(const std::string& pipeName);

	std::shared_ptr<PipeConnection> CreateConnection();

private:

	std::string m_pipeName;
};

} // namespace ipc::transport
