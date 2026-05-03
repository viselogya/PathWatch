/**
 * @file FileEventProtoSerialization.hpp
 * @brief Объявление упаковки FileOperationStruct в байты protobuf FileSystemHookProtocol.
 * @project CommunicationWithFileSystemHook
 */

#pragma once

struct FileOperationStruct;

namespace ipc {

std::string SerializeFileOperationToProtoBytes(const FileOperationStruct& op);

} // namespace ipc
