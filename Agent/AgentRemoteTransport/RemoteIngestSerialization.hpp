/**
 * @file RemoteIngestSerialization.hpp
 * @brief Объявление функции упаковки FileOperationStruct в protobuf-тело для HTTP.
 * @project AgentRemoteTransport
 */

#pragma once

struct FileOperationStruct;

namespace agent::remote {

std::string SerializeRemoteIngestEnvelope(const FileOperationStruct& op, std::string_view agentInstanceId);

} // namespace agent::remote
