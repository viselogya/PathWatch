/**
 * @file ProcessHelper.cpp
 * @brief Реализация перечисления модулей процесса.
 * @project Helper
 */

#include "pch.h"
#include "ProcessHelper.h"

namespace ProcessHelper
{

HMODULE GetRemoteModuleHandle(DWORD pid, const wchar_t* moduleName)
{
	HANDLE hSnapshot = ::CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);

	if (hSnapshot == INVALID_HANDLE_VALUE)
	{
		return nullptr;
	}

	MODULEENTRY32W me32;
	me32.dwSize = sizeof(MODULEENTRY32W);

	if (::Module32FirstW(hSnapshot, &me32) != FALSE)
	{
		do
		{
			if (_wcsicmp(me32.szModule, moduleName) == 0)
			{
				::CloseHandle(hSnapshot);

				return reinterpret_cast<HMODULE>(me32.modBaseAddr);
			}
		}
		while (::Module32NextW(hSnapshot, &me32) != FALSE);
	}

	::CloseHandle(hSnapshot);

	return nullptr;
}

} // namespace ProcessHelper
