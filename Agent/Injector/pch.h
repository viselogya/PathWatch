/**
 * @file pch.h
 * @brief Предкомпилированные заголовки модуля инъекции DLL.
 * @project Injector
 */

#pragma once

// windows
#include <Windows.h>
#include <tlhelp32.h>

// stl
#include <queue>
#include <functional>
#include <thread>
#include <condition_variable>
#include <mutex>
#include <memory>

#include "../ProcessMonitor/ProcessInfo.hpp"

// spdlog
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/basic_file_sink.h>