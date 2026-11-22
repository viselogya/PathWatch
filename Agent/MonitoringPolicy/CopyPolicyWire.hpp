#pragma once

#include "MonitoringPolicySnapshot.hpp"
#include "../CommunicationWithFileSystemHook/PathUtf8.hpp"

namespace agent::policy {

inline constexpr int CopyPolicyVersion = 1;

inline std::wstring LowerName(std::wstring value)
{
    std::transform(value.begin(), value.end(), value.begin(),
        [](wchar_t ch) { return static_cast<wchar_t>(std::towlower(ch)); });
    return value;
}

inline bool IsLocalAbsolute(std::wstring_view path)
{
    return path.size() >= 3 &&
        ((path[0] >= L'A' && path[0] <= L'Z') || (path[0] >= L'a' && path[0] <= L'z')) &&
        path[1] == L':' && (path[2] == L'\\' || path[2] == L'/') &&
        path.substr(2).find_first_of(L":*?\"<>|") == std::wstring_view::npos &&
        path.find(L'\0') == std::wstring_view::npos;
}

inline MonitoringPolicySnapshot DecodePolicy(const nlohmann::json& json)
{
    if (!json.at("revision").is_number_unsigned())
        throw std::invalid_argument("Invalid policy revision");
    MonitoringPolicySnapshot snapshot;
    snapshot.revision = json.at("revision").get<uint64_t>();
    if (!snapshot.revision || snapshot.revision > 9007199254740991ULL)
        throw std::invalid_argument("Invalid policy revision");

    const auto& targets = json.at("target_processes");
    if (!targets.is_array())
        throw std::invalid_argument("Invalid policy targets");
    for (const auto& item : targets)
    {
        snapshot.targetProcessNames.push_back(LowerName(ipc::pathutf8::Utf8ToWide(item.get<std::string>())));
    }
    if (!json.contains("copy_rules"))
        return snapshot;
    const auto& rules = json.at("copy_rules");
    if (!rules.is_array())
        throw std::invalid_argument("Invalid copy rules");
    for (const auto& item : rules)
    {
        CopyRule rule;
        rule.id = item.at("id").get<std::string>();
        rule.name = item.at("name").get<std::string>();
        rule.process = LowerName(ipc::pathutf8::Utf8ToWide(item.at("process").get<std::string>()));
        rule.sourceFolder = ipc::pathutf8::Utf8ToWide(item.at("source_folder").get<std::string>());
        rule.enabled = item.at("enabled").get<bool>();
        const bool hasTarget = std::find(snapshot.targetProcessNames.begin(),
            snapshot.targetProcessNames.end(), rule.process) != snapshot.targetProcessNames.end();
        if (rule.id.empty() || rule.name.empty() || !hasTarget ||
            !IsLocalAbsolute(rule.sourceFolder) || item.at("destination") != "removable" ||
            std::any_of(snapshot.copyRules.begin(), snapshot.copyRules.end(),
                [&rule](const CopyRule& other) { return other.id == rule.id; }))
        {
            throw std::invalid_argument("Invalid copy rule");
        }
        snapshot.copyRules.push_back(std::move(rule));
    }
    return snapshot;
}

inline nlohmann::json EncodePolicy(const MonitoringPolicySnapshot& snapshot)
{
    auto targets = nlohmann::json::array();
    auto rules = nlohmann::json::array();
    for (const auto& name : snapshot.targetProcessNames)
        targets.push_back(ipc::pathutf8::WideToUtf8(name));
    for (const auto& rule : snapshot.copyRules)
    {
        rules.push_back({{"id", rule.id}, {"name", rule.name},
            {"process", ipc::pathutf8::WideToUtf8(rule.process)},
            {"source_folder", ipc::pathutf8::WideToUtf8(rule.sourceFolder)},
            {"destination", "removable"}, {"enabled", rule.enabled}});
    }
    return {{"revision", snapshot.revision}, {"target_processes", std::move(targets)},
        {"copy_rules", std::move(rules)}};
}

} // namespace agent::policy
