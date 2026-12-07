/**
 * @file HooksDefs.hpp
 * @brief Типы указателей на оригинальные CreateFileW/WriteFile и объявления глобальных указателей.
 * @project FileSystemHook
 */

#pragma once

using CreateFileWSign = HANDLE(WINAPI*)(
	LPCWSTR lpFileName,
	DWORD dwDesiredAccess,
	DWORD dwShareMode,
	LPSECURITY_ATTRIBUTES lpSecurityAttributes,
	DWORD dwCreationDisposition,
	DWORD dwFlagsAndAttributes,
	HANDLE hTemplateFile);

using WriteFileSign = BOOL(WINAPI*)(
	HANDLE hFile,
	LPCVOID lpBuffer,
	DWORD nNumberOfBytesToWrite,
	LPDWORD lpNumberOfBytesWritten,
	LPOVERLAPPED lpOverlapped);

/** @brief Адрес оригинала после MH_CreateHookApi (инициализация в FilsysytemHooks.cpp). */
extern CreateFileWSign originalCreateFileW;

/** @brief Адрес оригинала WriteFile после установки хука. */
extern WriteFileSign originalWriteFile;

/** @brief Блокирует повторный вход в хуки во время обработки операции. */
extern thread_local bool g_inHook;
