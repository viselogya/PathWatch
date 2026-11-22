/**
 * @file pch.h
 * @brief Предкомпилированные заголовки исполняемого агента.
 * @project Agent
 */

#pragma once

// windows
#include <winsock2.h>
#include <windows.h>
#include <winternl.h>
#include <tlhelp32.h>

// stl
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cwctype>
#include <exception>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <queue>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

// spdlog
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/basic_file_sink.h>

// krabs
#include <krabs.hpp>
#include <krabs/parser.hpp>

#include "../ProcessMonitor/ProcessInfo.hpp"