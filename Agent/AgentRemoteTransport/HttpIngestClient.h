/**
 * @file HttpIngestClient.h
 * @brief Отправка событий ФС на HTTP endpoint в виде protobuf-тела.
 * @project AgentRemoteTransport
 */

#pragma once

struct FileOperationStruct;

namespace agent::remote
{

struct RemoteIngestConfig;

/**
 * @brief Обертка над cpp-httplib: сериализация события и POST без исключений наружу.
 */
class HttpIngestClient
{
public:

	explicit HttpIngestClient(const RemoteIngestConfig& config);

	~HttpIngestClient();

	HttpIngestClient(const HttpIngestClient&) = delete;

	HttpIngestClient& operator=(const HttpIngestClient&) = delete;

	void SendNoThrow(const FileOperationStruct& data) noexcept;

private:

	struct Impl;

	std::unique_ptr<Impl> m_impl;
};

} // namespace agent::remote
