/**
 * @file pch.h
 * @brief Предкомпилированные заголовки DLL хуков ФС (MinHook).
 * @project FileSystemHook
 */

#pragma once

// windows
#include <Windows.h>

// stl
#include <filesystem>
#include <string>
#include <string_view>
#include <mutex>
#include <thread>
#include <vector>
#include <memory>
#include <utility>

#include "../ProcessMonitor/ProcessInfo.hpp"

// MinHook
#include <MinHook.h>
