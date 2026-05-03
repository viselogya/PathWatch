/**
 * @file CommunicationWithAgent.cpp
 * @brief Реализация подключения к pipe и отправки сериализованного события.
 * @project CommunicationWithFileSystemHook
 */

#include "pch.h"
#include "CommunicationWithAgent.h"
#include "FileEventProtoSerialization.hpp"
#include "FileOperationStruct.hpp"

#include "../NamedPipeCommunication/PipeConnection.h"
#include "../NamedPipeCommunication/PipeClient.h"

using namespace ipc::transport;

CommunicationWithAgent::CommunicationWithAgent(const std::string& pipeName)
	:
	m_pipeClient(std::make_unique<PipeClient>(pipeName))
{
}

bool CommunicationWithAgent::EnsureConnected()
{
	if (m_connection != nullptr && m_connection->IsAlive() != false)
	{
		return true;
	}

	m_connection = m_pipeClient->CreateConnection();

	return m_connection != nullptr;
}

bool CommunicationWithAgent::Send(FileOperationStruct&& fileOperationStruct)
{
	std::lock_guard lock(m_mutex);

	try
	{
		if (EnsureConnected() == false)
		{
			return false;
		}

		const std::string data = ipc::SerializeFileOperationToProtoBytes(fileOperationStruct);

		if (m_connection->SendFramed(
				reinterpret_cast<const uint8_t*>(data.data()), data.size()) != false)
		{
			return true;
		}

		m_connection.reset();

		if (EnsureConnected() == false)
		{
			return false;
		}

		return m_connection->SendFramed(
			reinterpret_cast<const uint8_t*>(data.data()), data.size()) != false;
	}
	catch (...)
	{
		m_connection.reset();

		return false;
	}
}
