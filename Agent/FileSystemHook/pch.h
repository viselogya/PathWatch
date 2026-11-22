/**
 * @file pch.h
 * @brief Предкомпилированные заголовки DLL хуков ФС (MinHook).
 * @project FileSystemHook
 */

#pragma once

// windows
#include <Windows.h>

// stl
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cwctype>
#include <deque>
#include <functional>
#include <optional>
#include <stdexcept>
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
#include <nlohmann/json.hpp>
