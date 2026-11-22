/**
 * @file pch.h
 * @brief Предкомпилированные заголовки координатора инъекций.
 * @project ProcessInjectionCoordinator
 */

#pragma once

// stl
#include <cstdint>
#include <vector>
#include <functional>
#include <string>
#include <thread>
#include <condition_variable>
#include <filesystem>
#include <queue>
#include <memory>
#include <mutex>
#include <set>

// boost
#include <boost/algorithm/string.hpp>

// spdlog
#include <spdlog/spdlog.h>

// krabs
#include <krabs.hpp>
#include <krabs/parser.hpp>

#include "../ProcessMonitor/ProcessInfo.hpp"