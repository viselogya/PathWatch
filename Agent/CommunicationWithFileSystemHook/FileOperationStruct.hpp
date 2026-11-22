/**
 * @file FileOperationStruct.hpp
 * @brief Унифицированное событие операции с файлом от хука к агенту.
 * @project CommunicationWithFileSystemHook
 */

#pragma once


enum class FileOpeationType
{
	Create,
	Write,
	CopyBlocked
};

struct CopyBlockInfo
{
	std::filesystem::path destination;
	std::string ruleId;
	std::string ruleName;
	uint64_t policyRevision;
	int64_t attemptedAtUnixMs;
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
	std::optional<CopyBlockInfo> copyBlock;
};
