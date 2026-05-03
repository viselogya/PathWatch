/**
 * @file PipeServer.cpp
 * @brief Реализация цикла CreateNamedPipe / ConnectNamedPipe и остановки через dummy Connect.
 * @project NamedPipeCommunication
 */

#include "pch.h"
#include "PipeServer.h"
#include "PipeConnection.h"

#include <cstdio>
#include <sddl.h>

namespace ipc::transport {

PipeServer::PipeServer(const std::string& pipeName, ConnectionHandler handler)
	: m_pipeName(pipeName)
	, m_handler(std::move(handler))
{
}

PipeServer::~PipeServer()
{
	Stop();
}

void PipeServer::Start()
{
	if (m_running.exchange(true) != false)
	{
		return;
	}

	m_acceptThread = std::thread(&PipeServer::AcceptLoop, this);
}

void PipeServer::Stop() noexcept
{
	if (m_running.exchange(false) == false)
	{
		return;
	}

	{
		std::lock_guard lock(m_clientsMutex);

		for (auto& conn : m_connections)
		{
			conn->Close();
		}
	}

	HANDLE dummy = CreateFileA(
		m_pipeName.c_str(),
		GENERIC_READ | GENERIC_WRITE,
		0,
		nullptr,
		OPEN_EXISTING,
		0,
		nullptr);

	if (dummy != INVALID_HANDLE_VALUE)
	{
		CloseHandle(dummy);
	}

	if (m_acceptThread.joinable() != false)
	{
		m_acceptThread.join();
	}

	std::lock_guard lock(m_clientsMutex);

	for (auto& t : m_clientThreads)
	{
		if (t.joinable() != false)
		{
			t.join();
		}
	}

	m_clientThreads.clear();
	m_connections.clear();
}

bool PipeServer::IsRunning() const
{
	return m_running.load(std::memory_order_acquire) != false;
}

void PipeServer::AcceptLoop()
{
	PSECURITY_DESCRIPTOR pSD = nullptr;
	SECURITY_ATTRIBUTES sa{};

	if (::ConvertStringSecurityDescriptorToSecurityDescriptorA(
			"D:(A;;GA;;;WD)(A;;GA;;;AC)", SDDL_REVISION_1, &pSD, nullptr) != FALSE)
	{
		sa.nLength = sizeof(sa);
		sa.lpSecurityDescriptor = pSD;
		sa.bInheritHandle = FALSE;
	}

	while (m_running.load(std::memory_order_acquire) != false)
	{
		HANDLE pipe = CreateNamedPipeA(
			m_pipeName.c_str(),
			PIPE_ACCESS_DUPLEX,
			PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT,
			PIPE_UNLIMITED_INSTANCES,
			8192,
			8192,
			0,
			pSD != nullptr ? &sa : nullptr);

		if (pipe == INVALID_HANDLE_VALUE)
		{
			char buf[128];
			std::snprintf(
				buf,
				sizeof(buf),
				"[PipeServer] CreateNamedPipe failed, error=%lu\n",
				::GetLastError());
			::OutputDebugStringA(buf);

			break;
		}

		BOOL connected = ConnectNamedPipe(pipe, nullptr);
		DWORD err = GetLastError();

		if (connected == FALSE && err != ERROR_PIPE_CONNECTED)
		{
			char buf[128];
			std::snprintf(buf, sizeof(buf), "[PipeServer] ConnectNamedPipe failed, error=%lu\n", err);
			::OutputDebugStringA(buf);
			CloseHandle(pipe);

			continue;
		}

		if (m_running.load(std::memory_order_acquire) == false)
		{
			DisconnectNamedPipe(pipe);
			CloseHandle(pipe);

			break;
		}

		auto conn = std::make_shared<PipeConnection>(pipe);
		auto handler = m_handler;

		std::lock_guard lock(m_clientsMutex);
		m_connections.push_back(conn);
		m_clientThreads.emplace_back([handler, conn]() { handler(conn); });
	}

	if (pSD != nullptr)
	{
		::LocalFree(pSD);
	}
}

} // namespace ipc::transport
