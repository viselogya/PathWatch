/**
 * @file ProcessHelper.h
 * @brief Вспомогательные функции обхода модулей процесса (Toolhelp32).
 * @project Helper
 */

#pragma once

namespace ProcessHelper
{

/** @brief Ищет базовый адрес модуля по имени в адресном пространстве процесса. */
HMODULE GetRemoteModuleHandle(DWORD pid, const wchar_t* moduleName);

} // namespace ProcessHelper
