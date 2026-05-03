/**
 * @file FileOperationStruct.hpp
 * @brief Унифицированное событие операции с файлом от хука к агенту.
 * @project CommunicationWithFileSystemHook
 */

#pragma once

enum class FileOpeationType
{
	Create,
	Write
};

/**
 * @brief Контекст процесса, тип операции, путь и параметры CreateFile/WriteFile.
 */
struct FileOperationStruct
{
	ProcessInfo processInfo;
	FileOpeationType fileOpeationType;
	std::filesystem::path filePath;

	uint32_t desiredAccess = 0;
	uint32_t shareMode = 0;
	uint32_t creationDisposition = 0;
	uint32_t flagsAndAttributes = 0;

	uint32_t bytesToWrite = 0;
	uint64_t fileOffset = 0;
};
