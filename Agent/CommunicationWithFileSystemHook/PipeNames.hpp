/**
 * @file PipeNames.hpp
 * @brief Имена именованных каналов IPC между агентом, хуком и политикой (без .cpp).
 * @project CommunicationWithFileSystemHook
 */

#pragma once

namespace ipc {

/** @brief Pipe для событий ФС от инжектированной DLL к агенту. */
inline constexpr const char* kFileSystemHookPipeName = R"(\\.\pipe\Local\MyPipeName)";

/** @brief Pipe рассылки снимка политики от агент к хукам. */
inline constexpr const char* kPolicyControlPipeName = R"(\\.\pipe\Local\PathWatchPolicyControl)";

} // namespace ipc
