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

std::unique_ptr<CommunicationWithAgent> g_communicationWithAgent;
static thread_local bool g_inHook = false;

BOOL WINAPI CopyFileWHook(LPCWSTR source, LPCWSTR destination, BOOL failIfExists)
{
	const DWORD savedError = ::GetLastError();
	if (!g_inHook)
	{
		g_inHook = true;
		const bool blocked = copy_control::ShouldBlock(source, destination);
		g_inHook = false;
		if (blocked)
		{
			::SetLastError(ERROR_ACCESS_DENIED);
			return FALSE;
		}
	}
	::SetLastError(savedError);
	return originalCopyFileW(source, destination, failIfExists);
}

namespace {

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

	const bool copyHookRegistered = MH_CreateHookApi(L"kernel32", "CopyFileW", &CopyFileWHook,
		reinterpret_cast<LPVOID*>(&originalCopyFileW)) == MH_OK;
	if (!copyHookRegistered)
	{
		::OutputDebugStringA("[FileSystemHook] Failed to register CopyFileW\n");
	}

	if (MH_EnableHook(MH_ALL_HOOKS) != MH_OK)
	{
		::OutputDebugStringA("[FileSystemHook] Failed to enable hooks\n");
		return;
	}
	if (copyHookRegistered)
		copy_control::Start();
}
