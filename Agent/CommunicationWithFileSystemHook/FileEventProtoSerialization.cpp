/**
 * @file FileEventProtoSerialization.cpp
 * @brief Заполнение protobuf-сообщения полями структуры события.
 * @project CommunicationWithFileSystemHook
 */

#include "pch.h"
#include "FileEventProtoSerialization.hpp"
#include "FileOperationStruct.hpp"
#include "PathUtf8.hpp"
#include "generated/FileSystemHookProtocol.pb.h"

namespace ipc {

std::string SerializeFileOperationToProtoBytes(const FileOperationStruct& op)
{
	FileSystemHook::FileSystemHookProtocol msg;

	auto* proc = msg.mutable_process_info();
	proc->set_pid(static_cast<int32_t>(op.processInfo.pid));
	proc->set_path(pathutf8::WideToUtf8(op.processInfo.path));

	{
		int arch = 0;

		switch (op.processInfo.processArchitecture)
		{
		case ProcessArchitecture::x86:

			arch = 1;
			break;

		case ProcessArchitecture::x64:

			arch = 2;
			break;

		default:

			break;
		}

		proc->set_architecture(arch);
	}

	msg.set_file_path(pathutf8::PathToUtf8(op.filePath));
	msg.set_operation_type(static_cast<int32_t>(op.fileOpeationType));
	msg.set_desired_access(op.desiredAccess);
	msg.set_share_mode(op.shareMode);
	msg.set_creation_disposition(op.creationDisposition);
	msg.set_flags_and_attributes(op.flagsAndAttributes);
	msg.set_bytes_to_write(op.bytesToWrite);
	msg.set_file_offset(op.fileOffset);
	if (op.copyBlock)
	{
		auto* block = msg.mutable_copy_block();
		block->set_destination_path(pathutf8::PathToUtf8(op.copyBlock->destination));
		block->set_rule_id(op.copyBlock->ruleId);
		block->set_rule_name(op.copyBlock->ruleName);
		block->set_policy_revision(op.copyBlock->policyRevision);
		block->set_attempted_at_unix_ms(op.copyBlock->attemptedAtUnixMs);
	}

	return msg.SerializeAsString();
}

} // namespace ipc
