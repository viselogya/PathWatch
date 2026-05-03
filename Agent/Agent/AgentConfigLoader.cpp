/**
 * @file AgentConfigLoader.cpp
 * @brief Разбор agent_config.json: пути логов относительно каталога конфига, ingest и policy.
 * @project Agent
 */

#include "pch.h"
#include "AgentConfig.hpp"

#include "../CommunicationWithFileSystemHook/PathUtf8.hpp"

#include <nlohmann/json.hpp>

#include <fstream>
#include <sstream>

namespace {

std::string TrimCopy(std::string s)
{
	const auto start = s.find_first_not_of(" \t\r\n");

	if (start == std::string::npos)
	{
		return {};
	}

	s.erase(0, start);
	const auto end = s.find_last_not_of(" \t\r\n");

	if (end != std::string::npos)
	{
		s.erase(end + 1);
	}

	return s;
}

/** @brief Стабильный идентификатор экземпляра, если в JSON поле пустое. */
std::string DefaultWindowsInstanceId()
{
	HKEY hKey = nullptr;

	if (::RegOpenKeyExW(
			HKEY_LOCAL_MACHINE,
			L"SOFTWARE\\Microsoft\\Cryptography",
			0,
			KEY_READ | KEY_WOW64_64KEY,
			&hKey) == ERROR_SUCCESS)
	{
		wchar_t buf[256]{};
		DWORD bufBytes = sizeof(buf);
		DWORD type = 0;

		if (::RegQueryValueExW(
				hKey,
				L"MachineGuid",
				nullptr,
				&type,
				reinterpret_cast<LPBYTE>(buf),
				&bufBytes) == ERROR_SUCCESS
			&& (type == REG_SZ || type == REG_EXPAND_SZ))
		{
			::RegCloseKey(hKey);
			const size_t nChars = bufBytes / sizeof(wchar_t);
			size_t len = nChars;

			if (len > 0 && buf[len - 1] == L'\0')
			{
				--len;
			}

			return ipc::pathutf8::WideToUtf8(std::wstring_view(buf, len));
		}

		::RegCloseKey(hKey);
	}

	wchar_t name[MAX_COMPUTERNAME_LENGTH + 1]{};
	DWORD n = MAX_COMPUTERNAME_LENGTH + 1;

	if (::GetComputerNameW(name, &n) != FALSE && n > 0)
	{
		return ipc::pathutf8::WideToUtf8(std::wstring_view(name, n));
	}

	return "unknown-host";
}

std::filesystem::path ResolveAgainstBase(std::filesystem::path baseDir, const std::string& relativeOrAbsoluteUtf8)
{
	if (relativeOrAbsoluteUtf8.empty() == true)
	{
		return {};
	}

	std::filesystem::path p = ipc::pathutf8::Utf8ToPath(relativeOrAbsoluteUtf8);

	if (p.is_absolute() != false)
	{
		return p.lexically_normal();
	}

	return (baseDir / p).lexically_normal();
}

} // namespace

bool LoadAgentConfigFromJsonFile(const std::filesystem::path& configPath, AgentConfig& out, std::string& errorMessage)
{
	errorMessage.clear();

	std::ifstream in(configPath, std::ios::in | std::ios::binary);

	if (in.is_open() == false)
	{
		errorMessage = "Cannot open config file: " + configPath.string();

		return false;
	}

	std::ostringstream ss;
	ss << in.rdbuf();

	nlohmann::json j;

	try
	{
		j = nlohmann::json::parse(ss.str());
	}
	catch (const nlohmann::json::exception& e)
	{
		errorMessage = std::string("JSON parse error: ") + e.what();

		return false;
	}

	try
	{
		out = AgentConfig{};
		out.schemaVersion = j.value("schema_version", 1);

		if (out.schemaVersion != 1)
		{
			errorMessage = "Unsupported schema_version (expected 1)";

			return false;
		}

		out.agentInstanceId = TrimCopy(j.value("agent_instance_id", std::string{}));

		if (out.agentInstanceId.empty() == true)
		{
			out.agentInstanceId = DefaultWindowsInstanceId();
		}

		const auto baseDir = configPath.parent_path().empty() == true ? std::filesystem::current_path() : configPath.parent_path();

		const auto logging = j.value("logging", nlohmann::json::object());
		out.logging.agentLogFile = ResolveAgainstBase(
			baseDir,
			logging.value("agent_log_file", std::string("logs/agent_log.txt")));
		out.logging.fsActivityLogFile = ResolveAgainstBase(
			baseDir,
			logging.value("fs_activity_log_file", std::string("logs/fs_activity.log")));

		nlohmann::json inj = j.value("injection", nlohmann::json::object());

		if (inj.is_object() == false)
		{
			inj = nlohmann::json::object();
		}

		{
			const std::string hookDllUtf8 = TrimCopy(inj.value("hook_dll", std::string{}));

			if (hookDllUtf8.empty() == false)
			{
				std::filesystem::path hookPath = ipc::pathutf8::Utf8ToPath(hookDllUtf8);

				if (hookPath.is_absolute() == false)
				{
					errorMessage =
						"injection.hook_dll must be an absolute Windows path to FileSystemHook.dll "
						"(e.g. D:\\\\build\\\\x64\\\\Debug\\\\FileSystemHook.dll). Relative paths are not accepted.";
					return false;
				}

				out.injection.hookDllPath = hookPath.lexically_normal();
			}
		}

		nlohmann::json ri = j.value("remote_ingest", nlohmann::json::object());

		if (ri.is_object() == false)
		{
			ri = nlohmann::json::object();
		}

		out.remoteIngest.enabled = ri.value("enabled", false);
		out.remoteIngest.host = ri.value("host", std::string("127.0.0.1"));
		out.remoteIngest.port = ri.value("port", 8080);
		out.remoteIngest.path = ri.value("path", std::string("/api/v1/fs-events"));
		out.remoteIngest.connectionTimeoutSec = ri.value("connection_timeout_sec", 3);
		out.remoteIngest.readTimeoutSec = ri.value("read_timeout_sec", 3);
		out.remoteIngest.agentInstanceId = out.agentInstanceId;

		nlohmann::json pol = j.value("policy", nlohmann::json::object());

		if (pol.is_object() == false)
		{
			pol = nlohmann::json::object();
		}

		out.policy.enabled = pol.value("enabled", false);
		out.policy.host = pol.value("host", out.remoteIngest.host);
		out.policy.port = pol.value("port", out.remoteIngest.port);
		out.policy.path = pol.value("path", std::string("/api/v1/policy"));
		out.policy.pollIntervalSec = pol.value("poll_interval_sec", 10);
		out.policy.staleBehavior = pol.value("stale_behavior", std::string("keep_last"));
		out.policy.connectionTimeoutSec = pol.value("connection_timeout_sec", 3);
		out.policy.readTimeoutSec = pol.value("read_timeout_sec", 3);
	}
	catch (const nlohmann::json::exception& e)
	{
		errorMessage = std::string("Invalid config structure: ") + e.what();

		return false;
	}

	return true;
}
