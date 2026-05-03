/**
 * @file RemoteIngestSerialization.cpp
 * @brief Сборка protobuf RemoteIngestEnvelope из события хука.
 * @project AgentRemoteTransport
 */

#include "pch.h"
#include "RemoteIngestSerialization.hpp"

#include "../CommunicationWithFileSystemHook/FileEventProtoSerialization.hpp"
#include "../CommunicationWithFileSystemHook/FileOperationStruct.hpp"
#include "../CommunicationWithFileSystemHook/PathUtf8.hpp"
#include "RemoteIngestEnvelope.pb.h"

#include <filesystem>

namespace agent::remote {

std::string SerializeRemoteIngestEnvelope(const FileOperationStruct& op, std::string_view agentInstanceId)
{
	agent::transport::RemoteIngestEnvelope envelope;
	envelope.set_agent_instance_id(std::string(agentInstanceId));

	const std::string hookPayload = ipc::SerializeFileOperationToProtoBytes(op);

	if (envelope.mutable_file_system_event()->ParseFromString(hookPayload) == false)
	{
		return {};
	}

	const auto exeName = std::filesystem::path(op.processInfo.path).filename().wstring();

	if (exeName.empty() == false)
	{
		envelope.set_process_executable_name(ipc::pathutf8::WideToUtf8(exeName));
	}

	return envelope.SerializeAsString();
}

} // namespace agent::remote
