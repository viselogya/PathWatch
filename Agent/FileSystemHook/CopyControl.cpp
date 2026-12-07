#include "pch.h"
#include "CopyControl.hpp"

#include "../CommunicationWithFileSystemHook/CommunicationWithAgent.h"
#include "../CommunicationWithFileSystemHook/FileOperationStruct.hpp"
#include "../CommunicationWithFileSystemHook/PipeNames.hpp"
#include "../MonitoringPolicy/CopyPolicyWire.hpp"
#include "../NamedPipeCommunication/PolicyPipe.hpp"
#include "../NamedPipeCommunication/PipeClient.h"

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

std::wstring_view LocalPath(std::wstring_view path)
{
    constexpr std::wstring_view extended = LR"(\\?\)";
    if (path.starts_with(extended))
        path.remove_prefix(extended.size());
    return agent::policy::IsLocalAbsolute(path) ? path : std::wstring_view{};
}

std::wstring FinalPath(const wchar_t* path)
{
    const Handle handle(::CreateFileW(path, FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS, nullptr));
    if (!handle)
        return {};

    const DWORD capacity = ::GetFinalPathNameByHandleW(handle.Get(), nullptr, 0, FILE_NAME_NORMALIZED);
    if (!capacity)
        return {};
    std::wstring buffer(capacity, L'\0');
    const DWORD length = ::GetFinalPathNameByHandleW(handle.Get(), buffer.data(), capacity, FILE_NAME_NORMALIZED);
    if (!length || length >= capacity)
        return {};
    buffer.resize(length);
    return std::wstring(LocalPath(buffer));
}

std::optional<bool> IsRemovable(const wchar_t* destination)
{
    auto actual = FinalPath(destination);
    if (actual.empty())
    {
        const auto attributes = ::GetFileAttributesW(destination);
        const auto error = ::GetLastError();
        if (attributes != INVALID_FILE_ATTRIBUTES ||
            (error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND))
            return std::nullopt;
        const auto parent = std::filesystem::path(destination).parent_path();
        if (parent.empty())
            return std::nullopt;
        actual = FinalPath(parent.c_str());
    }
    if (actual.empty())
        return std::nullopt;
    std::wstring volume(32768, L'\0');
    if (!::GetVolumePathNameW(actual.c_str(), volume.data(), static_cast<DWORD>(volume.size())))
        return std::nullopt;
    const auto type = ::GetDriveTypeW(volume.c_str());
    if (type == DRIVE_UNKNOWN || type == DRIVE_NO_ROOT_DIR)
        return std::nullopt;
    return type == DRIVE_REMOVABLE;
}

bool IsUnderFolder(std::wstring_view file, std::wstring_view folder)
{
    return file.size() > folder.size() &&
        (folder.back() == L'\\' || file[folder.size()] == L'\\') &&
        ::CompareStringOrdinal(file.data(), static_cast<int>(folder.size()),
            folder.data(), static_cast<int>(folder.size()), TRUE) == CSTR_EQUAL;
}

const CopyRule* FindRule(const MonitoringPolicySnapshot& snapshot,
    const std::wstring& executable, const wchar_t* source, const wchar_t* destination)
{
    const auto appliesToProcess = [&executable](const CopyRule& rule) {
        return rule.enabled && rule.process == executable;
    };
    if (std::none_of(snapshot.copyRules.begin(), snapshot.copyRules.end(), appliesToProcess))
        return nullptr;

    const auto removable = IsRemovable(destination);
    if (!removable)
        ::OutputDebugStringA("[PathWatch] Could not determine the copy destination volume\n");
    if (!removable.value_or(false))
        return nullptr;

    const auto file = FinalPath(source);
    if (file.empty())
    {
        ::OutputDebugStringA("[PathWatch] Could not resolve the source file path\n");
        return nullptr;
    }

    const CopyRule* selected = nullptr;
    size_t specificity = 0;
    for (const auto& rule : snapshot.copyRules)
    {
        if (!appliesToProcess(rule))
            continue;
        auto folder = FinalPath(rule.sourceFolder.c_str());
        if (folder.empty())
        {
            ::OutputDebugStringA("[PathWatch] Could not resolve a configured source folder\n");
            continue;
        }
        while (folder.size() > 3 && folder.back() == L'\\')
            folder.pop_back();
        if (IsUnderFolder(file, folder) &&
            (!selected || folder.size() > specificity ||
                (folder.size() == specificity && rule.id < selected->id)))
        {
            selected = &rule;
            specificity = folder.size();
        }
    }
    return selected;
}

void PollPolicy(State& state)
{
    for (;;)
    {
        try
        {
            using namespace ipc::policy;
            const Handle pipe(::CreateFileA(ipc::kPolicyControlPipeName, GENERIC_READ | FILE_WRITE_DATA,
                0, nullptr, OPEN_EXISTING, FILE_FLAG_OVERLAPPED | SECURITY_SQOS_PRESENT | SECURITY_IDENTIFICATION,
                nullptr));
            if (pipe)
            {
                const auto current = state.snapshot.load();
                const auto revision = current ? nlohmann::json(current->revision) : nlohmann::json(nullptr);
                std::string frame;
                if (Send(pipe.Get(), nlohmann::json{
                        {"version", CopyPolicyVersion}, {"revision", revision}}.dump()) &&
                    Receive(pipe.Get(), frame))
                {
                    Send(pipe.Get(), "received");
                    const auto response = nlohmann::json::parse(frame);
                    const auto& payload = response.at("snapshot");
                    if (response.at("version") == CopyPolicyVersion && !payload.is_null())
                    {
                        auto next = std::make_shared<const MonitoringPolicySnapshot>(
                            agent::policy::DecodePolicy(payload));
                        if (!current || next->revision > current->revision)
                            state.snapshot.store(std::move(next));
                    }
                }
            }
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
            ::OutputDebugStringA("[PathWatch] Could not send a copy-block event to the agent\n");
    }
}

void RecordBlock(State& state, LPCWSTR source, LPCWSTR destination, const CopyRule& rule,
                 uint64_t revision) noexcept
{
    try
    {
        FileOperationStruct event{};
        event.fileOpeationType = FileOpeationType::CopyBlocked;
        event.processInfo = state.process;
        event.filePath = source;
        event.copyBlock = CopyBlockInfo{destination, rule.id, rule.name, revision,
            std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::system_clock::now().time_since_epoch()).count()};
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
            return false;
        const auto snapshot = state->snapshot.load();
        if (!snapshot || !source || !destination)
            return false;
        if (LocalPath(source).empty() || LocalPath(destination).empty())
        {
            ::OutputDebugStringA("[PathWatch] Copy path outside the supported local absolute format\n");
            return false;
        }
        const auto* rule = FindRule(*snapshot, state->executable, source, destination);
        if (!rule)
            return false;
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
