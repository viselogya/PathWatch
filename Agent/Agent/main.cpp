/**
 * @file main.cpp
 * @brief Точка входа: поиск конфигурации, логирование, запуск агента до сигнала остановки.
 * @project Agent
 */

#include "pch.h"
#include "Agent.h"
#include "AgentConfig.hpp"

#include <cstdio>
#include <filesystem>

namespace {

std::filesystem::path GetExecutableDirectory()
{
	wchar_t buf[MAX_PATH]{};
	const DWORD n = ::GetModuleFileNameW(nullptr, buf, MAX_PATH);

	if (n == 0 || n >= MAX_PATH)
	{
		return std::filesystem::current_path();
	}

	return std::filesystem::path(buf).parent_path();
}

std::filesystem::path FindAgentConfigFile()
{
	const std::filesystem::path name = L"agent_config.json";
	const std::filesystem::path configDirName = L"config";

	auto tryFromRoot = [&name, &configDirName](std::filesystem::path root) -> std::filesystem::path {
		for (int i = 0; i < 16 && root.empty() == false; ++i)
		{
			const auto candidate = root / configDirName / name;

			if (std::filesystem::exists(candidate) != false)
			{
				return candidate;
			}

			if (root.has_parent_path() == false)
			{
				break;
			}

			root = root.parent_path();
		}

		return {};
	};

	if (auto p = tryFromRoot(GetExecutableDirectory()); p.empty() == false)
	{
		return p;
	}

	if (auto p = tryFromRoot(std::filesystem::current_path()); p.empty() == false)
	{
		return p;
	}

	return {};
}

HANDLE g_shutdownEvent = nullptr;

BOOL WINAPI ConsoleCtrlHandler(DWORD ctrlType)
{
	switch (ctrlType)
	{
	case CTRL_C_EVENT:
	case CTRL_BREAK_EVENT:
	case CTRL_CLOSE_EVENT:

		if (g_shutdownEvent != nullptr)
		{
			::SetEvent(g_shutdownEvent);
		}

		return TRUE;

	default:

		return FALSE;
	}
}

} // namespace

/** @brief Инициализация spdlog: консоль + файл, единый паттерн и сброс при err. */
void SetupLogging(const std::filesystem::path& agentLogFile)
{
	try
	{
		auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();

		const std::string logFileForSpdlog = agentLogFile.string();
		spdlog::sink_ptr file_sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(logFileForSpdlog, true);

		std::vector<spdlog::sink_ptr> sinks{ console_sink, file_sink };
		auto combined_logger = std::make_shared<spdlog::logger>("multi_sink", sinks.begin(), sinks.end());

		combined_logger->set_pattern("[%^%l%$] [%Y-%m-%d %H:%M:%S.%e] [thread %t] %v");

		spdlog::set_default_logger(combined_logger);
		spdlog::set_level(spdlog::level::trace);
		spdlog::flush_on(spdlog::level::err);
	}
	catch (const spdlog::spdlog_ex& ex)
	{
		std::printf("Log initialization failed: %s\n", ex.what());
	}
}

int main()
{
	const std::filesystem::path configPath = FindAgentConfigFile();

	if (configPath.empty() == true)
	{
		std::fprintf(
			stderr,
			"Cannot find config/agent_config.json (search parent directories from the executable and from the current directory).\n");

		return 1;
	}

	AgentConfig config;
	std::string configError;

	if (LoadAgentConfigFromJsonFile(configPath, config, configError) == false)
	{
		std::fprintf(stderr, "%s\n", configError.c_str());

		return 1;
	}

	{
		std::error_code ec;
		std::filesystem::create_directories(config.logging.agentLogFile.parent_path(), ec);
		std::filesystem::create_directories(config.logging.fsActivityLogFile.parent_path(), ec);
	}

	SetupLogging(config.logging.agentLogFile);

	g_shutdownEvent = ::CreateEventW(nullptr, TRUE, FALSE, nullptr);

	if (g_shutdownEvent == nullptr)
	{
		spdlog::critical("CreateEvent failed, error {}", ::GetLastError());

		return 1;
	}

	if (::SetConsoleCtrlHandler(ConsoleCtrlHandler, TRUE) == FALSE)
	{
		spdlog::critical("SetConsoleCtrlHandler failed, error {}", ::GetLastError());
		::CloseHandle(g_shutdownEvent);
		g_shutdownEvent = nullptr;

		return 1;
	}

	std::unique_ptr<Agent> agent = std::make_unique<Agent>(config);

	agent->Start();

	spdlog::info("Agent is running. Press Ctrl+C to stop.");

	::WaitForSingleObject(g_shutdownEvent, INFINITE);

	::CloseHandle(g_shutdownEvent);
	g_shutdownEvent = nullptr;

	return 0;
}
