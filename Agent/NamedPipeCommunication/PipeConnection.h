/**
 * @file PipeConnection.h
 * @brief Дуплексное соединение с кадрами uint32 length + payload.
 * @project NamedPipeCommunication
 */

#pragma once

namespace ipc::transport {

/**
 * @brief Потокобезопасная запись и чтение с флагом «живости» после ошибок Win32.
 */
class PipeConnection
{
public:

	explicit PipeConnection(HANDLE pipe);

	~PipeConnection();

	PipeConnection(const PipeConnection&) = delete;

	PipeConnection& operator=(const PipeConnection&) = delete;

	PipeConnection(PipeConnection&& other) noexcept;

	PipeConnection& operator=(PipeConnection&& other) noexcept;

	bool Send(const uint8_t* data, size_t size);

	bool Receive(std::vector<uint8_t>& out);

	bool ReadExact(uint8_t* dest, size_t size);

	bool SendFramed(const uint8_t* data, size_t size);

	bool ReceiveFramed(std::vector<uint8_t>& out);

	void Close();

	bool IsAlive() const;

private:

	bool WriteAll(const uint8_t* data, size_t size);

	HANDLE m_pipe = INVALID_HANDLE_VALUE;
	std::mutex m_sendMutex;
	std::atomic<bool> m_alive{ false };
};

} // namespace ipc::transport
