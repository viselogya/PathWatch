#include "pch.h"
#include "HookPolicyBroadcaster.hpp"

#include <sddl.h>

#include "../MonitoringPolicy/CopyPolicyWire.hpp"
#include "../NamedPipeCommunication/PolicyPipe.hpp"

using namespace ipc::policy;

namespace {

PSECURITY_DESCRIPTOR CreatePolicyPipeSecurity()
{
    HANDLE tokenHandle = nullptr;
    if (!::OpenProcessToken(::GetCurrentProcess(), TOKEN_QUERY, &tokenHandle))
    {
        return nullptr;
    }
    const Handle token(tokenHandle);

    alignas(TOKEN_USER) BYTE buffer[sizeof(TOKEN_USER) + SECURITY_MAX_SID_SIZE];
    DWORD length = 0;
    if (!::GetTokenInformation(token.Get(), TokenUser, buffer, sizeof(buffer), &length))
    {
        return nullptr;
    }

    LPWSTR sid = nullptr;
    const auto& user = *reinterpret_cast<const TOKEN_USER*>(buffer);
    if (!::ConvertSidToStringSidW(user.User.Sid, &sid))
    {
        return nullptr;
    }
    const std::unique_ptr<wchar_t, decltype(&::LocalFree)> userSid(sid, ::LocalFree);

    // 0x0012008B grants FILE_GENERIC_READ and FILE_WRITE_DATA to this account.
    // A medium integrity label lets its ordinary processes reach an elevated agent.
    const std::wstring sddl = std::wstring(L"D:(A;;GA;;;SY)(A;;GA;;;BA)(A;;0x0012008B;;;") +
        userSid.get() + L")S:(ML;;NW;;;ME)";
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    if (!::ConvertStringSecurityDescriptorToSecurityDescriptorW(sddl.c_str(), SDDL_REVISION_1,
        &descriptor, nullptr))
    {
        return nullptr;
    }

    return descriptor;
}

std::string ProcessName(ULONG pid)
{
    const Handle process(::OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid));
    if (!process)
        return {};
    wchar_t path[32768];
    DWORD length = ARRAYSIZE(path);
    if (!::QueryFullProcessImageNameW(process.Get(), 0, path, &length))
        return {};
    const auto name = std::filesystem::path(std::wstring_view(path, length)).filename().wstring();
    return ipc::pathutf8::WideToUtf8(agent::policy::LowerName(name));
}

} // namespace

HookPolicyBroadcaster::HookPolicyBroadcaster(const std::string& pipeName) : m_pipeName(pipeName)
{
}

HookPolicyBroadcaster::~HookPolicyBroadcaster()
{
    Stop();
}

void HookPolicyBroadcaster::Start()
{
    if (!m_thread.joinable())
        m_thread = std::jthread([this](std::stop_token stop) { Run(stop); });
}

void HookPolicyBroadcaster::Stop() noexcept
{
    m_thread.request_stop();
    if (m_thread.joinable())
        m_thread.join();
}

void HookPolicyBroadcaster::Push(std::shared_ptr<const agent::policy::MonitoringPolicySnapshot> policy)
{
    std::scoped_lock lock(m_mutex);
    m_lastPolicy = std::move(policy);
}

std::vector<HookPolicyStatus> HookPolicyBroadcaster::GetStatuses() const
{
    std::scoped_lock lock(m_mutex);
    std::vector<HookPolicyStatus> statuses;
    const auto cutoff = std::chrono::steady_clock::now() - std::chrono::seconds(4);
    for (const auto& [pid, observation] : m_observations)
    {
        if (observation.seenAt >= cutoff)
            statuses.push_back(observation.status);
    }
    return statuses;
}

void HookPolicyBroadcaster::Run(std::stop_token stop)
{
    const std::unique_ptr<void, decltype(&::LocalFree)> security(CreatePolicyPipeSecurity(), ::LocalFree);
    if (!security)
    {
        spdlog::error("Failed to configure the policy pipe security descriptor");
        return;
    }
    SECURITY_ATTRIBUTES attributes{sizeof(SECURITY_ATTRIBUTES), security.get(), FALSE};

    using agent::policy::CopyPolicyVersion;
    while (!stop.stop_requested())
    {
        const Handle pipe(::CreateNamedPipeA(m_pipeName.c_str(),
            PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED | FILE_FLAG_FIRST_PIPE_INSTANCE,
            PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS,
            1, 8192, 8192, 0, &attributes));
        if (!pipe)
        {
            spdlog::warn("Policy pipe unavailable: {}", ::GetLastError());
            std::this_thread::sleep_for(std::chrono::milliseconds(300));
            continue;
        }
        if (!Connect(pipe.Get()) || stop.stop_requested())
            continue;

        try
        {
            ULONG pid = 0;
            std::string frame;
            if (!::GetNamedPipeClientProcessId(pipe.Get(), &pid) || !Receive(pipe.Get(), frame))
                continue;
            const auto request = nlohmann::json::parse(frame);
            if (request.at("version") != CopyPolicyVersion)
                continue;
            std::optional<uint64_t> revision;
            if (!request.at("revision").is_null())
            {
                if (!request.at("revision").is_number_unsigned())
                    continue;
                revision = request.at("revision").get<uint64_t>();
            }
            const auto process = ProcessName(pid);
            std::shared_ptr<const agent::policy::MonitoringPolicySnapshot> snapshot;
            {
                std::scoped_lock lock(m_mutex);
                snapshot = m_lastPolicy;
                const auto now = std::chrono::steady_clock::now();
                std::erase_if(m_observations, [now](const auto& entry) {
                    return now - entry.second.seenAt > std::chrono::seconds(15);
                });
                if (!process.empty())
                    m_observations[pid] = {{pid, process, revision}, now};
            }
            auto response = nlohmann::json{{"version", CopyPolicyVersion}, {"snapshot", nullptr}};
            if (snapshot && (!revision || *revision < snapshot->revision))
                response["snapshot"] = agent::policy::EncodePolicy(*snapshot);

            // Keep the pipe open until the client has read the entire reply.
            if (Send(pipe.Get(), response.dump()))
                Receive(pipe.Get(), frame);
        }
        catch (const std::exception& ex)
        {
            spdlog::debug("Policy pipe request rejected: {}", ex.what());
        }
    }
}
