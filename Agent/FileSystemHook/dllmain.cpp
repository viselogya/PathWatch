/**
 * @file dllmain.cpp
 * @brief Отложенная инициализация хуков в отдельном потоке после DLL_PROCESS_ATTACH.
 * @project FileSystemHook
 */

#include "pch.h"
#include "FileSysytemHooks.h"

static HANDLE g_initThread = nullptr;

static DWORD WINAPI DeferredInit(LPVOID /*param*/)
{
	InstallHooks();

	return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID /*lpReserved*/)
{
	switch (ul_reason_for_call)
	{
	case DLL_PROCESS_ATTACH:
	{
		::DisableThreadLibraryCalls(hModule);

		g_initThread = ::CreateThread(nullptr, 0, DeferredInit, nullptr, 0, nullptr);

		break;
	}

	case DLL_THREAD_ATTACH:

		break;

	case DLL_THREAD_DETACH:

		break;

	case DLL_PROCESS_DETACH:

		if (g_initThread != nullptr)
		{
			::WaitForSingleObject(g_initThread, INFINITE);
			::CloseHandle(g_initThread);
			g_initThread = nullptr;
		}

		UninstallHooks();

		break;
	}

	return TRUE;
}
