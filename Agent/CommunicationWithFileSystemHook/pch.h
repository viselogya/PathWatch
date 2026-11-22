/**
 * @file pch.h
 * @brief Предкомпилированные заголовки IPC и сериализации событий ФС.
 * @project CommunicationWithFileSystemHook
 */

#pragma once

// Windows
#include <windows.h>

// stl
#include <cstdint>
#include <exception>
#include <filesystem>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "../ProcessMonitor/ProcessInfo.hpp"
