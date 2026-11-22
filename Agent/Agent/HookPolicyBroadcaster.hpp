#pragma once

namespace agent::policy { struct MonitoringPolicySnapshot; }

struct HookPolicyStatus
{
    uint32_t pid;
    std::string process;
    std::optional<uint64_t> revision;
};

/** Serves the latest policy snapshot and records confirmations from attached DLLs. */
class HookPolicyBroadcaster
{
public:
    explicit HookPolicyBroadcaster(const std::string& pipeName);
    ~HookPolicyBroadcaster();
    void Start();
    void Stop() noexcept;
    void Push(std::shared_ptr<const agent::policy::MonitoringPolicySnapshot> policy);
    std::vector<HookPolicyStatus> GetStatuses() const;

private:
    void Run(std::stop_token stop);

    const std::string m_pipeName;
    mutable std::mutex m_mutex;
    std::shared_ptr<const agent::policy::MonitoringPolicySnapshot> m_lastPolicy;
    struct Observation
    {
        HookPolicyStatus status;
        std::chrono::steady_clock::time_point seenAt;
    };
    std::map<uint32_t, Observation> m_observations;
    std::jthread m_thread;
};
