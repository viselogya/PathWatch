/**
 * @file FilsysytemHooks.cpp
 * @brief Хуки CreateFileW/WriteFile, фильтрация pipe, отправка событий агенту.
 * @project FileSystemHook
 */

#include "pch.h"
#include "FileSysytemHooks.h"
#include "HooksDefs.hpp"
#include "CopyControl.hpp"

#include "../NamedPipeCommunication/PipeConnection.h"
#include "../NamedPipeCommunication/PipeClient.h"

#include "../CommunicationWithFileSystemHook/FileOperationStruct.hpp"
#include "../CommunicationWithFileSystemHook/CommunicationWithAgent.h"
#include "../CommunicationWithFileSystemHook/PipeNames.hpp"

CreateFileWSign originalCreateFileW = nullptr;
WriteFileSign originalWriteFile = nullptr;
static decltype(&::CopyFileW) originalCopyFileW = nullptr;
static decltype(&::CopyFileExW) originalCopyFileExW = nullptr;
static decltype(&::CopyFile2) originalCopyFile2 = nullptr;

std::unique_ptr<CommunicationWithAgent> g_communicationWithAgent;
static thread_local bool g_inHook = false;

namespace {

bool BlockCopy(LPCWSTR source, LPCWSTR destination) noexcept
{
	if (g_inHook)
		return false;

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

BOOL WINAPI BasepCopyFileExWHook(LPCWSTR source, LPCWSTR destination, void* progressContext,
	void* callbackData, void* cancel, void* arg6, void* arg7, DWORD copyFlags, DWORD baseFlags,
	LPHANDLE sourceHandle, LPHANDLE destinationHandle, void* arg12, DWORD arg13, DWORD arg14,
	DWORD arg15, void* arg16)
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
		return HRESULT_FROM_WIN32(ERROR_WRITE_PROTECT);
	return originalCopyFile2(source, destination, parameters);
}

template<typename Function>
bool RegisterCopyHook(const char* name, Function hook, Function& original, const char* failureMessage)
{
	// API-set imports can call KernelBase directly, bypassing the kernel32 stubs.
	auto status = MH_CreateHookApi(L"KernelBase.dll", name, hook, reinterpret_cast<LPVOID*>(&original));
	if (status == MH_ERROR_MODULE_NOT_FOUND || status == MH_ERROR_FUNCTION_NOT_FOUND)
		status = MH_CreateHookApi(L"kernel32.dll", name, hook, reinterpret_cast<LPVOID*>(&original));
	if (status != MH_OK)
		::OutputDebugStringA(failureMessage);
	return status == MH_OK;
}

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
			return true;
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

void FillCurrentProcessInfo(FileOperationStruct& d)
{
	d.processInfo.pid = ::GetCurrentProcessId();

	wchar_t buf[32768];
	const DWORD n = ::GetModuleFileNameW(nullptr, buf, static_cast<DWORD>(std::size(buf)));

	if (n > 0 && n < std::size(buf))
	{
		d.processInfo.path.assign(buf, n);
	}

#if defined(_M_X64)

	d.processInfo.processArchitecture = ProcessArchitecture::x64;

#elif defined(_M_IX86)

	d.processInfo.processArchitecture = ProcessArchitecture::x86;

#else

	d.processInfo.processArchitecture = ProcessArchitecture::unknown;

#endif
}

bool IsPipePath(std::wstring_view p)
{
	return p.starts_with(L"\\\\.\\pipe\\") != false;
}

std::wstring PathFromFileHandle(HANDLE hFile)
{
	const DWORD len = ::GetFinalPathNameByHandleW(
		hFile,
		nullptr,
		0,
		FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);

	if (len == 0)
	{
		return {};
	}

	std::wstring path(static_cast<size_t>(len), L'\0');
	const DWORD r = ::GetFinalPathNameByHandleW(
		hFile,
		path.data(),
		len,
		FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);

	if (r == 0 || r >= len)
	{
		return {};
	}

	path.resize(r);

	return path;
}

// Исключения из хука не пробрасываем наружу — только лог в отладчик.
void TrySend(FileOperationStruct&& data) noexcept
{
	if (g_communicationWithAgent == nullptr)
	{
		return;
	}

	try
	{
		(void)g_communicationWithAgent->Send(std::move(data));
	}
	catch (...)
	{
		::OutputDebugStringA("[FileSystemHook] TrySend: suppressed exception\n");
	}
}

} // namespace

HANDLE WINAPI CreateFileWHook(
	LPCWSTR lpFileName,
	DWORD dwDesiredAccess,
	DWORD dwShareMode,
	LPSECURITY_ATTRIBUTES lpSecurityAttributes,
	DWORD dwCreationDisposition,
	DWORD dwFlagsAndAttributes,
	HANDLE hTemplateFile)
{
	if (lpFileName == nullptr || g_inHook != false)
	{
		return originalCreateFileW(
			lpFileName,
			dwDesiredAccess,
			dwShareMode,
			lpSecurityAttributes,
			dwCreationDisposition,
			dwFlagsAndAttributes,
			hTemplateFile);
	}

	const std::wstring_view path(lpFileName);

	if (IsPipePath(path) != false)
	{
		return originalCreateFileW(
			lpFileName,
			dwDesiredAccess,
			dwShareMode,
			lpSecurityAttributes,
			dwCreationDisposition,
			dwFlagsAndAttributes,
			hTemplateFile);
	}

	g_inHook = true;

	try
	{
		FileOperationStruct s{};
		FillCurrentProcessInfo(s);
		s.fileOpeationType = FileOpeationType::Create;
		s.filePath.assign(lpFileName);
		s.desiredAccess = dwDesiredAccess;
		s.shareMode = dwShareMode;
		s.creationDisposition = dwCreationDisposition;
		s.flagsAndAttributes = dwFlagsAndAttributes;
		TrySend(std::move(s));
	}
	catch (...)
	{
		::OutputDebugStringA("[FileSystemHook] CreateFileWHook: suppressed exception\n");
	}

	g_inHook = false;

	return originalCreateFileW(
		lpFileName,
		dwDesiredAccess,
		dwShareMode,
		lpSecurityAttributes,
		dwCreationDisposition,
		dwFlagsAndAttributes,
		hTemplateFile);
}

BOOL WINAPI WriteFileHook(
	HANDLE hFile,
	LPCVOID lpBuffer,
	DWORD nNumberOfBytesToWrite,
	LPDWORD lpNumberOfBytesWritten,
	LPOVERLAPPED lpOverlapped)
{
	if (g_inHook != false)
	{
		return originalWriteFile(hFile, lpBuffer, nNumberOfBytesToWrite, lpNumberOfBytesWritten, lpOverlapped);
	}

	const BOOL ok = originalWriteFile(
		hFile,
		lpBuffer,
		nNumberOfBytesToWrite,
		lpNumberOfBytesWritten,
		lpOverlapped);

	if (ok == FALSE || nNumberOfBytesToWrite == 0)
	{
		return ok;
	}

	g_inHook = true;

	try
	{
		const std::wstring widePath = PathFromFileHandle(hFile);

		if (widePath.empty() == true || IsPipePath(widePath) != false)
		{
			g_inHook = false;

			return ok;
		}

		FileOperationStruct s{};
		FillCurrentProcessInfo(s);
		s.fileOpeationType = FileOpeationType::Write;
		s.filePath.assign(widePath);

		DWORD nbytes = nNumberOfBytesToWrite;

		if (lpNumberOfBytesWritten != nullptr)
		{
			nbytes = *lpNumberOfBytesWritten;
		}

		s.bytesToWrite = nbytes;

		if (lpOverlapped != nullptr)
		{
			s.fileOffset =
				(static_cast<uint64_t>(lpOverlapped->OffsetHigh) << 32) |
				static_cast<uint64_t>(lpOverlapped->Offset);
		}

		TrySend(std::move(s));
	}
	catch (...)
	{
		::OutputDebugStringA("[FileSystemHook] WriteFileHook: suppressed exception\n");
	}

	g_inHook = false;

	return ok;
}

void InstallHooks()
{
	g_communicationWithAgent = std::make_unique<CommunicationWithAgent>(ipc::kFileSystemHookPipeName);

	if (MH_Initialize() != MH_OK)
	{
		return;
	}

	if (MH_CreateHookApi(
			L"kernel32",
			"CreateFileW",
			&CreateFileWHook,
			reinterpret_cast<LPVOID*>(&originalCreateFileW)) != MH_OK)
	{
	}

	if (MH_CreateHookApi(
			L"kernel32",
			"WriteFile",
			&WriteFileHook,
			reinterpret_cast<LPVOID*>(&originalWriteFile)) != MH_OK)
	{
	}

	const bool copyHookRegistered = RegisterCopyHooks();

	if (MH_EnableHook(MH_ALL_HOOKS) != MH_OK)
	{
		::OutputDebugStringA("[FileSystemHook] Failed to enable hooks\n");
		return;
	}
	if (copyHookRegistered)
		copy_control::Start();
}
