/**
 * @file Injector.cpp
 * @brief Реализация очереди инъекций и удалённого вызова LoadLibraryW.
 * @project Injector
 */

#include "pch.h"
#include "Injector.h"

#include "../Helper/ProcessHelper.h"

Injector::~Injector()
{
	Stop();
}

void Injector::Start()
{
	m_injectionThread = std::jthread(std::bind_front(&Injector::InjectionThread, this));
}

void Injector::Stop() noexcept
{
	m_injectionThread.request_stop();
	m_cv.notify_all();

	if (m_injectionThread.joinable() != false)
	{
		m_injectionThread.join();
	}
}

void Injector::AddProcessToInject(const InjectionInfo& injectionInfo)
{
	std::scoped_lock lock(m_mutex);

	m_processesToInject.emplace(injectionInfo);
	m_cv.notify_all();
}

void Injector::InjectionThread(std::stop_token stopToken)
{
	while (stopToken.stop_requested() == false)
	{
		InjectionInfo injectionInfo;

		{
			std::unique_lock lock(m_mutex);

			m_cv.wait(lock, [this, &stopToken]
				{
					return m_processesToInject.empty() == false || stopToken.stop_requested() != false;
				});

			if (stopToken.stop_requested() != false)
			{
				return;
			}

			injectionInfo = std::move(m_processesToInject.front());
			m_processesToInject.pop();
		}

		Inject(std::move(injectionInfo));
	}
}

void Injector::Inject(InjectionInfo&& injectionInfo)
{
	// Ограничение текущей реализации: только целевой образ x64.
	if (injectionInfo.targetProcessInfo.processArchitecture != ProcessArchitecture::x64)
	{
		spdlog::error("Injector::Inject: Unsupported architecture. Target must be x64.");

		return;
	}

	HANDLE hProcess = ::OpenProcess(
		PROCESS_CREATE_THREAD | PROCESS_VM_OPERATION | PROCESS_VM_WRITE,
		FALSE,
		injectionInfo.targetProcessInfo.pid);

	if (hProcess == nullptr)
	{
		spdlog::error("Injector::Inject: Failed to open target process. Error: {}", ::GetLastError());

		return;
	}

	size_t pathSizeBytes = (injectionInfo.dllPath.size() + 1) * sizeof(wchar_t);
	LPVOID pRemoteMem = ::VirtualAllocEx(hProcess, nullptr, pathSizeBytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);

	if (pRemoteMem == nullptr)
	{
		spdlog::error("Injector::Inject: Failed to allocate remote memory. Error: {}", ::GetLastError());
		::CloseHandle(hProcess);

		return;
	}

	if (::WriteProcessMemory(hProcess, pRemoteMem, injectionInfo.dllPath.c_str(), pathSizeBytes, nullptr) == FALSE)
	{
		spdlog::error("Injector::Inject: Failed to write to remote memory. Error: {}", ::GetLastError());
		::VirtualFreeEx(hProcess, pRemoteMem, 0, MEM_RELEASE);
		::CloseHandle(hProcess);

		return;
	}

	HMODULE hLocalKernel32 = ::GetModuleHandleW(L"kernel32.dll");

	if (hLocalKernel32 == nullptr)
	{
		spdlog::error("Injector::Inject: Failed to get local kernel32.dll handle. Error: {}", ::GetLastError());
		::VirtualFreeEx(hProcess, pRemoteMem, 0, MEM_RELEASE);
		::CloseHandle(hProcess);

		return;
	}

	FARPROC pLocalLoadLibrary = ::GetProcAddress(hLocalKernel32, "LoadLibraryW");

	if (pLocalLoadLibrary == nullptr)
	{
		spdlog::error("Injector::Inject: Failed to find LoadLibraryW address. Error: {}", ::GetLastError());
		::VirtualFreeEx(hProcess, pRemoteMem, 0, MEM_RELEASE);
		::CloseHandle(hProcess);

		return;
	}

	HMODULE hRemoteKernel32 = ProcessHelper::GetRemoteModuleHandle(injectionInfo.targetProcessInfo.pid, L"kernel32.dll");

	if (hRemoteKernel32 == nullptr)
	{
		spdlog::error("Injector::Inject: Failed to find kernel32.dll in the target process.");
		::VirtualFreeEx(hProcess, pRemoteMem, 0, MEM_RELEASE);
		::CloseHandle(hProcess);

		return;
	}

	uintptr_t functionOffset = reinterpret_cast<uintptr_t>(pLocalLoadLibrary) - reinterpret_cast<uintptr_t>(hLocalKernel32);
	LPTHREAD_START_ROUTINE pRemoteLoadLibrary = reinterpret_cast<LPTHREAD_START_ROUTINE>(
		reinterpret_cast<uintptr_t>(hRemoteKernel32) + functionOffset);

	HANDLE hThread = ::CreateRemoteThread(hProcess, nullptr, 0, pRemoteLoadLibrary, pRemoteMem, 0, nullptr);

	if (hThread == nullptr)
	{
		spdlog::error("Injector::Inject: Failed to create remote thread. Error: {}", ::GetLastError());
		::VirtualFreeEx(hProcess, pRemoteMem, 0, MEM_RELEASE);
		::CloseHandle(hProcess);

		return;
	}

	HANDLE handles[] = { hThread, m_injectionThread.native_handle() };
	DWORD waitResult = ::WaitForMultipleObjects(2, handles, FALSE, INFINITE);

	if (waitResult == WAIT_OBJECT_0)
	{
		DWORD exitCode = 0;

		if (::GetExitCodeThread(hThread, &exitCode) != FALSE && exitCode != 0)
		{
			spdlog::info("Injector::Inject: DLL successfully injected! Base address: 0x{:X}", exitCode);
		}
		else
		{
			spdlog::error("Injector::Inject: Thread exited, but LoadLibraryW returned NULL.");
		}
	}
	else
	{
		spdlog::error("Injector::Inject: Wait operation failed or injection thread aborted. Result: {}", waitResult);
	}

	::VirtualFreeEx(hProcess, pRemoteMem, 0, MEM_RELEASE);
	::CloseHandle(hThread);
	::CloseHandle(hProcess);
}
