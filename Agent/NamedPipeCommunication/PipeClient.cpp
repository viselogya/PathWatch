/**
 * @file PipeClient.cpp
 * @brief Реализация клиента именованного канала.
 * @project NamedPipeCommunication
 */

#include "pch.h"
#include "PipeClient.h"
#include "PipeConnection.h"

#include <cstdio>

namespace ipc::transport {

PipeClient::PipeClient(const std::string& pipeName)
	: m_pipeName(pipeName)
{
}

std::shared_ptr<PipeConnection> PipeClient::CreateConnection()
{
	HANDLE pipe = CreateFileA(
		m_pipeName.c_str(),
		GENERIC_READ | GENERIC_WRITE,
		0,
		nullptr,
		OPEN_EXISTING,
		0,
		nullptr);

	if (pipe == INVALID_HANDLE_VALUE)
	{
		char buf[256];
		std::snprintf(
			buf,
			sizeof(buf),
			"[PipeClient] CreateFile failed for '%s', error=%lu\n",
			m_pipeName.c_str(),
			::GetLastError());
		::OutputDebugStringA(buf);

		return nullptr;
	}

	DWORD mode = PIPE_READMODE_BYTE;
	SetNamedPipeHandleState(pipe, &mode, nullptr, nullptr);

	return std::make_shared<PipeConnection>(pipe);
}

} // namespace ipc::transport
