/**
 * @file CommunicationWithFileSystemHook.cpp
 * @brief Цикл чтения кадров и разбор protobuf в структуру для агента.
 * @project CommunicationWithFileSystemHook
 */

#include "pch.h"
#include "CommunicationWithFileSystemHook.h"
#include "FileOperationStruct.hpp"
#include "PathUtf8.hpp"

#include "generated/FileSystemHookProtocol.pb.h"

#include "../NamedPipeCommunication/PipeConnection.h"
#include "../NamedPipeCommunication/PipeServer.h"

using namespace ipc::transport;

CommunicationWithFileSystemHook::CommunicationWithFileSystemHook(const std::string& pipeName)
	:
	m_pipeServer(std::make_unique<PipeServer>(pipeName, std::bind_front(
		&CommunicationWithFileSystemHook::ConnectionHandler, this)))
{
}

CommunicationWithFileSystemHook::~CommunicationWithFileSystemHook()
{
	Stop();
}

void CommunicationWithFileSystemHook::Start(DataReceived&& dataReceivedCallback)
{
	m_dataReceivedCallback = std::move(dataReceivedCallback);
	m_pipeServer->Start();
}

void CommunicationWithFileSystemHook::Stop() noexcept
{
	m_pipeServer->Stop();
}

void CommunicationWithFileSystemHook::ConnectionHandler(std::shared_ptr<PipeConnection> connection)
{
	while (connection->IsAlive() != false)
	{
		std::vector<uint8_t> bytes;

		if (connection->ReceiveFramed(bytes) == false)
		{
			return;
		}

		std::string strBytes{ reinterpret_cast<const char*>(bytes.data()), bytes.size() };

		FileSystemHook::FileSystemHookProtocol fileSystemHookProtocol;

		if (fileSystemHookProtocol.ParseFromString(strBytes) == false)
		{
			::OutputDebugStringA("[CommunicationWithFileSystemHook] ParseFromString failed\n");

			continue;
		}

		FileOperationStruct data;

		const auto& pi = fileSystemHookProtocol.process_info();
		data.processInfo.pid = static_cast<uint32_t>(pi.pid());
		data.processInfo.path = ipc::pathutf8::Utf8ToWide(pi.path());

		switch (pi.architecture())
		{
		case 1:

			data.processInfo.processArchitecture = ProcessArchitecture::x86;
			break;

		case 2:

			data.processInfo.processArchitecture = ProcessArchitecture::x64;
			break;

		default:

			data.processInfo.processArchitecture = ProcessArchitecture::unknown;
			break;
		}

		data.filePath = ipc::pathutf8::Utf8ToPath(fileSystemHookProtocol.file_path());
		data.fileOpeationType = static_cast<FileOpeationType>(fileSystemHookProtocol.operation_type());
		data.desiredAccess = fileSystemHookProtocol.desired_access();
		data.shareMode = fileSystemHookProtocol.share_mode();
		data.creationDisposition = fileSystemHookProtocol.creation_disposition();
		data.flagsAndAttributes = fileSystemHookProtocol.flags_and_attributes();
		data.bytesToWrite = fileSystemHookProtocol.bytes_to_write();
		data.fileOffset = fileSystemHookProtocol.file_offset();
		if (fileSystemHookProtocol.has_copy_block())
		{
			const auto& block = fileSystemHookProtocol.copy_block();
			data.copyBlock = CopyBlockInfo{ipc::pathutf8::Utf8ToPath(block.destination_path()),
				block.rule_id(), block.rule_name(), block.policy_revision(), block.attempted_at_unix_ms()};
		}

		try
		{
			m_dataReceivedCallback(data);
		}
		catch (const std::exception& ex)
		{
			(void)ex;
			::OutputDebugStringA("[CommunicationWithFileSystemHook] dataReceivedCallback exception\n");
		}
		catch (...)
		{
			::OutputDebugStringA("[CommunicationWithFileSystemHook] dataReceivedCallback unknown exception\n");
		}
	}
}
