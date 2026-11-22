#include "pch.h"
#include "FileSysytemHooks.h"

namespace {

DWORD WINAPI DeferredInit(LPVOID module)
{
    HMODULE pinned = nullptr;
    if (!::GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
        static_cast<LPCWSTR>(module), &pinned))
    {
        return 1;
    }
    try
    {
        InstallHooks();
    }
    catch (...)
    {
        ::OutputDebugStringA("[FileSystemHook] Initialization failed\n");
    }
    return 0;
}

} // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        ::DisableThreadLibraryCalls(module);
        const HANDLE thread = ::CreateThread(nullptr, 0, DeferredInit, module, 0, nullptr);
        if (thread)
            ::CloseHandle(thread);
    }
    return TRUE;
}
