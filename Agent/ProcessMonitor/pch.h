/**
 * @file pch.h
 * @brief Предкомпилированные заголовки библиотеки мониторинга процессов (ETW krabs).
 * @project ProcessMonitor
 */

#pragma once

// windows
#include <winsock2.h>
#include <windows.h>
#include <winternl.h>
#include <tlhelp32.h>

// stl
#include <cstdint>
#include <functional>
#include <string>
#include <thread>
#include <vector>
#include <optional>

#include "ProcessInfo.hpp"

// spdlog
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/basic_file_sink.h>

// krabs
#include <krabs.hpp>
#include <krabs/parser.hpp> 