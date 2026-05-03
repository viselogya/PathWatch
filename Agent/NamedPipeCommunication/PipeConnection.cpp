/**
 * @file PipeConnection.cpp
 * @brief Реализация записи/чтения и кадров с длиной.
 * @project NamedPipeCommunication
 */

#include "pch.h"
#include "PipeConnection.h"

#include <cstdio>

namespace ipc::transport {

PipeConnection::PipeConnection(HANDLE pipe)
	:
	m_pipe(pipe),
	m_alive(pipe != INVALID_HANDLE_VALUE)
{
}

PipeConnection::~PipeConnection()
{
	Close();
}

PipeConnection::PipeConnection(PipeConnection&& other) noexcept
	:
	m_pipe(other.m_pipe),
	m_alive(other.m_alive.load(std::memory_order_relaxed))
{
	other.m_pipe = INVALID_HANDLE_VALUE;
	other.m_alive.store(false, std::memory_order_relaxed);
}

PipeConnection& PipeConnection::operator=(PipeConnection&& other) noexcept
{
	if (this != &other)
	{
		Close();
		m_pipe = other.m_pipe;
		m_alive.store(other.m_alive.load(std::memory_order_relaxed), std::memory_order_relaxed);
		other.m_pipe = INVALID_HANDLE_VALUE;
		other.m_alive.store(false, std::memory_order_relaxed);
	}

	return *this;
}

bool PipeConnection::WriteAll(const uint8_t* data, size_t size)
{
	size_t totalWritten = 0;

	while (totalWritten < size)
	{
		DWORD toWrite = static_cast<DWORD>(std::min<size_t>(size - totalWritten, 0xFFFFFFFFu));
		DWORD written = 0;

		if (::WriteFile(m_pipe, data + totalWritten, toWrite, &written, nullptr) == FALSE)
		{
			char buf[128];
			std::snprintf(
				buf,
				sizeof(buf),
				"[PipeConnection] WriteFile failed, error=%lu\n",
				::GetLastError());
			::OutputDebugStringA(buf);
			m_alive.store(false, std::memory_order_release);

			return false;
		}

		if (written == 0)
		{
			::OutputDebugStringA("[PipeConnection] WriteFile wrote 0 bytes\n");
			m_alive.store(false, std::memory_order_release);

			return false;
		}

		totalWritten += written;
	}

	return true;
}

bool PipeConnection::Send(const uint8_t* data, size_t size)
{
	std::lock_guard lock(m_sendMutex);

	if (m_alive.load(std::memory_order_acquire) == false)
	{
		return false;
	}

	return WriteAll(data, size);
}

bool PipeConnection::Receive(std::vector<uint8_t>& out)
{
	if (m_alive.load(std::memory_order_acquire) == false)
	{
		return false;
	}

	uint8_t buffer[8192];
	DWORD bytesRead = 0;

	if (::ReadFile(m_pipe, buffer, sizeof(buffer), &bytesRead, nullptr) == FALSE)
	{
		char buf[128];
		std::snprintf(
			buf,
			sizeof(buf),
			"[PipeConnection] ReadFile failed, error=%lu\n",
			::GetLastError());
		::OutputDebugStringA(buf);
		m_alive.store(false, std::memory_order_release);

		return false;
	}

	if (bytesRead == 0)
	{
		::OutputDebugStringA("[PipeConnection] ReadFile returned 0 bytes\n");
		m_alive.store(false, std::memory_order_release);

		return false;
	}

	out.assign(buffer, buffer + bytesRead);

	return true;
}

bool PipeConnection::ReadExact(uint8_t* dest, size_t size)
{
	size_t totalRead = 0;

	while (totalRead < size)
	{
		if (m_alive.load(std::memory_order_acquire) == false)
		{
			return false;
		}

		DWORD toRead = static_cast<DWORD>(std::min<size_t>(size - totalRead, 0xFFFFFFFFu));
		DWORD bytesRead = 0;

		if (::ReadFile(m_pipe, dest + totalRead, toRead, &bytesRead, nullptr) == FALSE)
		{
			char buf[128];
			std::snprintf(
				buf,
				sizeof(buf),
				"[PipeConnection] ReadExact: ReadFile failed, error=%lu\n",
				::GetLastError());
			::OutputDebugStringA(buf);
			m_alive.store(false, std::memory_order_release);

			return false;
		}

		if (bytesRead == 0)
		{
			::OutputDebugStringA("[PipeConnection] ReadExact: ReadFile returned 0 bytes\n");
			m_alive.store(false, std::memory_order_release);

			return false;
		}

		totalRead += bytesRead;
	}

	return true;
}

bool PipeConnection::SendFramed(const uint8_t* data, size_t size)
{
	std::lock_guard lock(m_sendMutex);

	if (m_alive.load(std::memory_order_acquire) == false)
	{
		return false;
	}

	uint32_t len = static_cast<uint32_t>(size);

	if (WriteAll(reinterpret_cast<const uint8_t*>(&len), sizeof(len)) == false)
	{
		return false;
	}

	return WriteAll(data, size);
}

bool PipeConnection::ReceiveFramed(std::vector<uint8_t>& out)
{
	uint32_t len = 0;

	if (ReadExact(reinterpret_cast<uint8_t*>(&len), sizeof(len)) == false)
	{
		return false;
	}

	if (len == 0 || len > 64 * 1024 * 1024)
	{
		char buf[128];
		std::snprintf(buf, sizeof(buf), "[PipeConnection] ReceiveFramed: invalid frame length %u\n", len);
		::OutputDebugStringA(buf);
		m_alive.store(false, std::memory_order_release);

		return false;
	}

	out.resize(len);

	return ReadExact(out.data(), len);
}

void PipeConnection::Close()
{
	bool expected = true;

	if (m_alive.compare_exchange_strong(expected, false) != false)
	{
		HANDLE h = m_pipe;
		m_pipe = INVALID_HANDLE_VALUE;

		if (h != INVALID_HANDLE_VALUE)
		{
			CancelIoEx(h, nullptr);
			CloseHandle(h);
		}
	}
}

bool PipeConnection::IsAlive() const
{
	return m_alive.load(std::memory_order_acquire) != false;
}

} // namespace ipc::transport
