/**
 * @file Agent.cpp
 * @brief Реализация агента: сбор событий, запись в файл, удалённая отправка.
 * @project Agent
 */

#include "pch.h"
#include "Agent.h"

#include "AgentConfig.hpp"

#include "../CommunicationWithFileSystemHook/FileOperationStruct.hpp"
#include "../CommunicationWithFileSystemHook/PathUtf8.hpp"
#include "../CommunicationWithFileSystemHook/PipeNames.hpp"

#include "../ProcessMonitor/ProcessMonitor.h"
#include "../Injector/Injector.h"
#include "../ProcessInjectionCoordinator/ProcessInjectionCoordinator.h"

#include "../CommunicationWithFileSystemHook/CommunicationWithFileSystemHook.h"

#include "../AgentRemoteTransport/HttpIngestClient.h"
#include "../AgentRemoteTransport/RemotePolicyClient.hpp"

#include "HookPolicyBroadcaster.hpp"
#include "AgentPolicyOrchestrator.hpp"

namespace {

const char* OperationTypeName(FileOpeationType t)
{
	switch (t)
	{
	case FileOpeationType::Create:

		return "Create";

	case FileOpeationType::Write:

		return "Write";

	case FileOpeationType::CopyBlocked:
		return "CopyBlocked";

	default:

		return "Unknown";
	}
}

const char* ArchitectureName(ProcessArchitecture a)
{
	switch (a)
	{
	case ProcessArchitecture::x64:

		return "x64";

	case ProcessArchitecture::x86:

		return "x86";

	default:

		return "unknown";
	}
}

} // namespace

struct Agent::Impl
{
	std::unique_ptr<ProcessMonitor> m_processMonitor;
	std::unique_ptr<Injector> m_injector;
	std::unique_ptr<ProcessInjectionCoordinator> m_processInjectionCoordinator;
	std::unique_ptr<CommunicationWithFileSystemHook> m_communicationWithFileSystemHook;
	std::unique_ptr<agent::remote::HttpIngestClient> m_remoteIngest;

	std::unique_ptr<agent::remote::RemotePolicyClient> m_policyClient;
	std::unique_ptr<HookPolicyBroadcaster> m_hookPolicyBroadcaster;
	std::unique_ptr<AgentPolicyOrchestrator> m_policyOrchestrator;

	AgentConfig m_config;
	std::mutex m_fsActivityLogMutex;
};

Agent::Agent(const AgentConfig& config)
	: m_impl(std::make_unique<Impl>())
{
	m_impl->m_config = config;
	m_impl->m_processMonitor = std::make_unique<ProcessMonitor>();
	m_impl->m_injector = std::make_unique<Injector>();
	m_impl->m_processInjectionCoordinator = std::make_unique<ProcessInjectionCoordinator>(
		*m_impl->m_processMonitor,
		*m_impl->m_injector,
		m_impl->m_config.injection.hookDllPath.wstring());
	m_impl->m_communicationWithFileSystemHook = std::make_unique<CommunicationWithFileSystemHook>(
		ipc::kFileSystemHookPipeName);

	m_impl->m_remoteIngest = std::make_unique<agent::remote::HttpIngestClient>(m_impl->m_config.remoteIngest);

	m_impl->m_policyClient = std::make_unique<agent::remote::RemotePolicyClient>(m_impl->m_config.policy);
	m_impl->m_hookPolicyBroadcaster = std::make_unique<HookPolicyBroadcaster>(ipc::kPolicyControlPipeName);
	m_impl->m_policyOrchestrator = std::make_unique<AgentPolicyOrchestrator>(
		*m_impl->m_policyClient,
		*m_impl->m_processInjectionCoordinator,
		*m_impl->m_hookPolicyBroadcaster,
		m_impl->m_config.policy,
		m_impl->m_config.agentInstanceId);
}

Agent::~Agent()
{
	try
	{
		Stop();
	}
	catch (const std::exception& ex)
	{
		spdlog::error("Agent::~Agent: Exception: {}", ex.what());
	}
}

void Agent::Start()
{
	m_impl->m_communicationWithFileSystemHook->Start(std::bind_front(&Agent::DataReceivedProcessing, this));
	m_impl->m_hookPolicyBroadcaster->Start();
	m_impl->m_processInjectionCoordinator->Start();
	m_impl->m_policyOrchestrator->Start();
}

void Agent::Stop()
{
	m_impl->m_policyOrchestrator->Stop();
	m_impl->m_processInjectionCoordinator->Stop();
	m_impl->m_hookPolicyBroadcaster->Stop();
	m_impl->m_communicationWithFileSystemHook->Stop();
}

void Agent::DataReceivedProcessing(FileOperationStruct& fileOperationStruct)
{
	try
	{
		std::ostringstream block;
		block << "agent_instance_id: " << m_impl->m_config.agentInstanceId << '\n';
		block << "operation_type: " << OperationTypeName(fileOperationStruct.fileOpeationType) << '\n';
		block << "file_path: " << ipc::pathutf8::PathToUtf8(fileOperationStruct.filePath) << '\n';
		block << "process_id: " << fileOperationStruct.processInfo.pid << '\n';
		block << "process_path: " << ipc::pathutf8::WideToUtf8(fileOperationStruct.processInfo.path) << '\n';
		block << "process_architecture: " << ArchitectureName(fileOperationStruct.processInfo.processArchitecture) << '\n';
		block << "desired_access: " << fileOperationStruct.desiredAccess << '\n';
		block << "share_mode: " << fileOperationStruct.shareMode << '\n';
		block << "creation_disposition: " << fileOperationStruct.creationDisposition << '\n';
		block << "flags_and_attributes: " << fileOperationStruct.flagsAndAttributes << '\n';
		block << "bytes_to_write: " << fileOperationStruct.bytesToWrite << '\n';
		block << "file_offset: " << fileOperationStruct.fileOffset << '\n';
		if (fileOperationStruct.copyBlock)
		{
			const auto& copy = *fileOperationStruct.copyBlock;
			block << "destination_path: " << ipc::pathutf8::PathToUtf8(copy.destination) << '\n';
			block << "rule_id: " << copy.ruleId << '\n';
			block << "rule_name: " << copy.ruleName << '\n';
			block << "policy_revision: " << copy.policyRevision << '\n';
			block << "attempted_at_unix_ms: " << copy.attemptedAtUnixMs << '\n';
		}
		block << '\n';

		{
			std::scoped_lock lock(m_impl->m_fsActivityLogMutex);
			std::ofstream out(m_impl->m_config.logging.fsActivityLogFile, std::ios::out | std::ios::app);

			if (out)
			{
				out << block.str();
			}
		}

		m_impl->m_remoteIngest->SendNoThrow(fileOperationStruct);
	}
	catch (const std::exception& ex)
	{
		spdlog::error("DataReceivedProcessing: {}", ex.what());
	}
	catch (...)
	{
		spdlog::error("DataReceivedProcessing: unknown error");
	}
}
