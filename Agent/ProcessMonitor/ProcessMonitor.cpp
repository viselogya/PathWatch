/**
 * @file ProcessMonitor.cpp
 * @brief Реализация ETW-провайдера и обхода снимка процессов Toolhelp32.
 * @project ProcessMonitor
 */

#include "pch.h"
#include "ProcessMonitor.h"

ProcessMonitor::~ProcessMonitor()
{
	StopMonitoring();
}

void ProcessMonitor::StartMonitoring(ProcessEventCallback&& callback)
{
	if (m_isRunning != false)
	{
		return;
	}

	m_workerThread = std::jthread(std::bind_front(&ProcessMonitor::Monitoring, this, std::move(callback)));
}

void ProcessMonitor::StopMonitoring() noexcept
{
	if (m_isRunning == false)
	{
		return;
	}

	m_trace.stop();

	m_isRunning = false;
}

void ProcessMonitor::Monitoring(ProcessEventCallback&& callback)
{
	m_isRunning = true;

	try
	{
		krabs::provider<> processProvider(krabs::guid(L"{22fb2cd6-0e7b-422b-a0c7-2fad1fd0e716}"));

		processProvider.add_on_event_callback([&callback, this](const EVENT_RECORD& record, const krabs::trace_context& context)
			{
				krabs::schema schema(record, context.schema_locator);
				krabs::parser parser(schema);

				if (record.EventHeader.EventDescriptor.Id == 1)
				{
					try
					{
						uint32_t pid = parser.parse<uint32_t>(L"ProcessID");
						std::wstring name = parser.parse<std::wstring>(L"ImageName");

						ProcessInfo processInfo{
							pid,
							std::move(name),
							GetProcessArchitecture(pid)
						};

						callback(processInfo);
					}
					catch (const std::exception& ex)
					{
						spdlog::warn("ProcessMonitor::Monitoring: Exception: {}", ex.what());
					}
					catch (...)
					{
						spdlog::error("ProcessMonitor::Monitoring: Unhandled exception!!!");

						throw;
					}
				}
			});

		m_trace.enable(processProvider);

		m_trace.start();
	}
	catch (const std::exception& ex)
	{
		spdlog::error("ProcessMonitor::StartMonitoring: Exception: {}", ex.what());
	}
}

std::vector<ProcessInfo> ProcessMonitor::GetProcessesSnapshot()
{
	HANDLE hSnapshot = ::CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);

	if (hSnapshot == INVALID_HANDLE_VALUE)
	{
		throw std::runtime_error("Error to get processes snapshot");
	}

	PROCESSENTRY32W pe32;
	pe32.dwSize = sizeof(PROCESSENTRY32W);
	std::vector<ProcessInfo> processesInfo;

	if (::Process32FirstW(hSnapshot, &pe32) != FALSE)
	{
		do
		{
			std::wstring fullPath;
			HANDLE hProcess = ::OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe32.th32ProcessID);

			if (hProcess != nullptr)
			{
				wchar_t pathBuffer[MAX_PATH];
				DWORD size = MAX_PATH;

				if (::QueryFullProcessImageNameW(hProcess, 0, pathBuffer, &size) != FALSE)
				{
					fullPath = pathBuffer;
				}

				::CloseHandle(hProcess);
			}

			if (fullPath.empty() == true)
			{
				continue;
			}

			processesInfo.emplace_back(pe32.th32ProcessID, std::move(fullPath));
		}
		while (::Process32NextW(hSnapshot, &pe32) != FALSE);
	}

	::CloseHandle(hSnapshot);

	return processesInfo;
}

ProcessArchitecture ProcessMonitor::GetProcessArchitecture(DWORD pid)
{
	HANDLE hProcess = ::OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);

	if (hProcess == nullptr)
	{
		return ProcessArchitecture::unknown;
	}

	BOOL isWow64 = FALSE;

	if (::IsWow64Process(hProcess, &isWow64) != FALSE)
	{
		::CloseHandle(hProcess);

		return isWow64 != FALSE ? ProcessArchitecture::x86 : ProcessArchitecture::x64;
	}

	::CloseHandle(hProcess);

	return ProcessArchitecture::unknown;
}
