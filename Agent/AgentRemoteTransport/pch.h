/**
 * @file pch.h
 * @brief Предкомпилированные заголовки HTTP-транспорта агента.
 * @project AgentRemoteTransport
 */

#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

// windows (LEAN to avoid winsock.h before cpp-httplib)
#include <Windows.h>

// stl
#include <string>
#include <string_view>
#include <memory>
#include <mutex>
#include <functional>
#include <filesystem>

#include "../ProcessMonitor/ProcessInfo.hpp"

// spdlog
#include <spdlog/spdlog.h>
