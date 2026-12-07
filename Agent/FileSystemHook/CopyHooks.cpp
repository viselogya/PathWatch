#include "pch.h"
#include "CopyHooks.hpp"
#include "CopyControl.hpp"
#include "HooksDefs.hpp"

namespace {

decltype(&::CopyFileW) originalCopyFileW = nullptr;
decltype(&::CopyFileExW) originalCopyFileExW = nullptr;
decltype(&::CopyFile2) originalCopyFile2 = nullptr;

bool BlockCopy(LPCWSTR source, LPCWSTR destination) noexcept
{
	if (g_inHook)
	{
		return false;
	}

	const DWORD savedError = ::GetLastError();
	g_inHook = true;
	const bool blocked = copy_control::ShouldBlock(source, destination);
	g_inHook = false;
	::SetLastError(savedError);
	return blocked;
}

#if defined(_M_X64)
// Internal KernelBase ABI verified on 10.0.26100.9974 x64. Only the paths are inspected.
using BasepCopyFileExWFunction = BOOL (WINAPI*)(LPCWSTR, LPCWSTR, void*, void*, void*, void*, void*,
	DWORD, DWORD, LPHANDLE, LPHANDLE, void*, DWORD, DWORD, DWORD, void*);
BasepCopyFileExWFunction originalBasepCopyFileExW = nullptr;

BOOL WINAPI BasepCopyFileExWHook(
	LPCWSTR source,
	LPCWSTR destination,
	void* progressContext,
	void* callbackData,
	void* cancel,
	void* arg6,
	void* arg7,
	DWORD copyFlags,
	DWORD baseFlags,
	LPHANDLE sourceHandle,
	LPHANDLE destinationHandle,
	void* arg12,
	DWORD arg13,
	DWORD arg14,
	DWORD arg15,
	void* arg16)
{
	if (BlockCopy(source, destination))
	{
		::SetLastError(ERROR_WRITE_PROTECT);
		return FALSE;
	}

	return originalBasepCopyFileExW(source, destination, progressContext, callbackData, cancel,
		arg6, arg7, copyFlags, baseFlags, sourceHandle, destinationHandle, arg12, arg13, arg14,
		arg15, arg16);
}
#endif

BOOL WINAPI CopyFileWHook(LPCWSTR source, LPCWSTR destination, BOOL failIfExists)
{
	if (BlockCopy(source, destination))
	{
		::SetLastError(ERROR_WRITE_PROTECT);
		return FALSE;
	}
	return originalCopyFileW(source, destination, failIfExists);
}

BOOL WINAPI CopyFileExWHook(LPCWSTR source, LPCWSTR destination, LPPROGRESS_ROUTINE progress,
	LPVOID data, LPBOOL cancel, DWORD flags)
{
	if (BlockCopy(source, destination))
	{
		::SetLastError(ERROR_WRITE_PROTECT);
		return FALSE;
	}
	return originalCopyFileExW(source, destination, progress, data, cancel, flags);
}

HRESULT WINAPI CopyFile2Hook(PCWSTR source, PCWSTR destination, COPYFILE2_EXTENDED_PARAMETERS* parameters)
{
	if (BlockCopy(source, destination))
	{
		return HRESULT_FROM_WIN32(ERROR_WRITE_PROTECT);
	}

	return originalCopyFile2(source, destination, parameters);
}

template<typename Function>
bool RegisterCopyHook(const char* name, Function hook, Function& original, const char* failureMessage)
{
	// API-set imports can call KernelBase directly, bypassing the kernel32 stubs.
	auto status = MH_CreateHookApi(L"KernelBase.dll", name, hook, reinterpret_cast<LPVOID*>(&original));
	if (status == MH_ERROR_MODULE_NOT_FOUND || status == MH_ERROR_FUNCTION_NOT_FOUND)
	{
		status = MH_CreateHookApi(L"kernel32.dll", name, hook, reinterpret_cast<LPVOID*>(&original));
	}

	if (status != MH_OK)
	{
		::OutputDebugStringA(failureMessage);
	}

	return status == MH_OK;
}

} // namespace

bool RegisterCopyHooks()
{
#if defined(_M_X64)
	// All three public APIs reach BasepCopyFileExW in the verified KernelBase image.
	if (const auto module = ::GetModuleHandleW(L"KernelBase.dll"))
	{
		constexpr DWORD verifiedTimestamp = 0xA3FF6954;
		constexpr DWORD verifiedImageSize = 0x409000;
		constexpr DWORD verifiedExportOffset = 0xCED10;
		constexpr char exportName[] = "BasepCopyFileExW";
		const auto base = reinterpret_cast<const BYTE*>(module);
		const auto& dos = *reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
		const auto& pe = *reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos.e_lfanew);
		const bool verifiedImage = pe.FileHeader.TimeDateStamp == verifiedTimestamp &&
			pe.OptionalHeader.SizeOfImage == verifiedImageSize &&
			reinterpret_cast<const BYTE*>(::GetProcAddress(module, exportName)) == base + verifiedExportOffset;
		if (verifiedImage && RegisterCopyHook(exportName, &BasepCopyFileExWHook, originalBasepCopyFileExW,
			"[FileSystemHook] Failed to register BasepCopyFileExW\n"))
		{
			return true;
		}
	}
#endif
	const bool copyFileRegistered = RegisterCopyHook("CopyFileW", &CopyFileWHook, originalCopyFileW,
		"[FileSystemHook] Failed to register CopyFileW\n");
	const bool copyFileExRegistered = RegisterCopyHook("CopyFileExW", &CopyFileExWHook, originalCopyFileExW,
		"[FileSystemHook] Failed to register CopyFileExW\n");
	const bool copyFile2Registered = RegisterCopyHook("CopyFile2", &CopyFile2Hook, originalCopyFile2,
		"[FileSystemHook] Failed to register CopyFile2\n");
	return copyFileRegistered || copyFileExRegistered || copyFile2Registered;
}
