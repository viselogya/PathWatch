#include "pch.h"
#include "CopyControl.hpp"
#include "CopyRuleMatcher.hpp"

#include "../CommunicationWithFileSystemHook/CommunicationWithAgent.h"
#include "../CommunicationWithFileSystemHook/FileOperationStruct.hpp"
#include "../CommunicationWithFileSystemHook/PipeNames.hpp"
#include "../MonitoringPolicy/CopyPolicyWire.hpp"
#include "../NamedPipeCommunication/PipeClient.h"
#include "../NamedPipeCommunication/PolicyPipe.hpp"

namespace copy_control {
namespace {

using agent::policy::CopyPolicyVersion;
using agent::policy::CopyRule;
using agent::policy::MonitoringPolicySnapshot;
using ipc::policy::Handle;

constexpr size_t MaxQueuedEvents = 256;

struct State
{
	ProcessInfo process;
	std::wstring executable;
	std::atomic<std::shared_ptr<const MonitoringPolicySnapshot>> snapshot;
	std::mutex eventsMutex;
	std::condition_variable eventsReady;
	std::deque<FileOperationStruct> events;
};

std::atomic<State*> currentState = nullptr;

void RefreshPolicy(State& state)
{
	using ipc::policy::Receive;
	using ipc::policy::Send;

	const Handle pipe(::CreateFileA(ipc::kPolicyControlPipeName, GENERIC_READ | FILE_WRITE_DATA,
		0, nullptr, OPEN_EXISTING, FILE_FLAG_OVERLAPPED | SECURITY_SQOS_PRESENT | SECURITY_IDENTIFICATION,
		nullptr));
	if (!pipe)
	{
		return;
	}

	const auto current = state.snapshot.load();
	const auto revision = current ? nlohmann::json(current->revision) : nlohmann::json(nullptr);
	const nlohmann::json request{{"version", CopyPolicyVersion}, {"revision", revision}};

	std::string frame;
	if (!Send(pipe.Get(), request.dump()) || !Receive(pipe.Get(), frame))
	{
		return;
	}

	Send(pipe.Get(), "received");
	const auto response = nlohmann::json::parse(frame);
	const auto& payload = response.at("snapshot");
	if (response.at("version") != CopyPolicyVersion || payload.is_null())
	{
		return;
	}

	auto next = std::make_shared<const MonitoringPolicySnapshot>(agent::policy::DecodePolicy(payload));
	if (!current || next->revision > current->revision)
	{
		state.snapshot.store(std::move(next));
	}
}

void PollPolicy(State& state)
{
	for (;;)
	{
		try
		{
			RefreshPolicy(state);
		}
		catch (...)
		{
			::OutputDebugStringA("[PathWatch] Policy exchange failed; keeping the last snapshot\n");
		}

		std::this_thread::sleep_for(std::chrono::milliseconds(500));
	}
}

void SendEvents(State& state)
{
	CommunicationWithAgent sender(ipc::kFileSystemHookPipeName);
	for (;;)
	{
		std::unique_lock lock(state.eventsMutex);
		state.eventsReady.wait(lock, [&state] { return !state.events.empty(); });
		auto event = std::move(state.events.front());
		state.events.pop_front();
		lock.unlock();

		if (!sender.Send(std::move(event)))
		{
			::OutputDebugStringA("[PathWatch] Could not send a copy-block event to the agent\n");
		}
	}
}

void RecordBlock(
	State& state,
	LPCWSTR source,
	LPCWSTR destination,
	const CopyRule& rule,
	uint64_t revision) noexcept
{
	try
	{
		FileOperationStruct event{};
		event.fileOpeationType = FileOpeationType::CopyBlocked;
		event.processInfo = state.process;
		event.filePath = source;
		const auto attemptedAt = std::chrono::duration_cast<std::chrono::milliseconds>(
			std::chrono::system_clock::now().time_since_epoch());
		event.copyBlock = CopyBlockInfo{destination, rule.id, rule.name, revision, attemptedAt.count()};

		{
			std::scoped_lock lock(state.eventsMutex);
			if (state.events.size() >= MaxQueuedEvents)
			{
				::OutputDebugStringA("[PathWatch] Copy-block event queue is full\n");
				return;
			}

			state.events.push_back(std::move(event));
		}

		state.eventsReady.notify_one();
	}
	catch (...)
	{
		::OutputDebugStringA("[PathWatch] Could not record a copy-block event\n");
	}
}

} // namespace

void Start()
{
	// The DLL is pinned and the workers and their state live until process termination.
	auto* state = new State;
	state->process.pid = ::GetCurrentProcessId();
#if defined(_M_X64)
	state->process.processArchitecture = ProcessArchitecture::x64;
#elif defined(_M_IX86)
	state->process.processArchitecture = ProcessArchitecture::x86;
#endif
	std::wstring path(32768, L'\0');
	const DWORD length = ::GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
	if (length && length < path.size())
	{
		path.resize(length);
		state->process.path = std::move(path);
		state->executable = agent::policy::LowerName(
			std::filesystem::path(state->process.path).filename().wstring());
	}
	std::thread([state] {
		try
		{
			SendEvents(*state);
		}
		catch (...)
		{
			::OutputDebugStringA("[PathWatch] Copy-block event worker stopped unexpectedly\n");
		}
	}).detach();
	currentState.store(state);
	std::thread(PollPolicy, std::ref(*state)).detach();
}

bool ShouldBlock(LPCWSTR source, LPCWSTR destination) noexcept
{
	try
	{
		auto* state = currentState.load();
		if (!state)
		{
			return false;
		}

		const auto snapshot = state->snapshot.load();
		if (!snapshot || !source || !destination)
		{
			return false;
		}

		const auto* rule = FindCopyRule(*snapshot, state->executable, source, destination);
		if (!rule)
		{
			return false;
		}

		RecordBlock(*state, source, destination, *rule, snapshot->revision);
		return true;
	}
	catch (...)
	{
		::OutputDebugStringA("[PathWatch] Copy policy check failed\n");
		return false;
	}
}

} // namespace copy_control
