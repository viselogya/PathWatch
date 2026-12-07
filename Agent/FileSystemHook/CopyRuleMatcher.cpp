#include "pch.h"
#include "CopyRuleMatcher.hpp"

#include "../MonitoringPolicy/CopyPolicyWire.hpp"
#include "../NamedPipeCommunication/PolicyPipe.hpp"

namespace copy_control {
namespace {

using ipc::policy::Handle;

std::wstring_view LocalPath(std::wstring_view path)
{
	constexpr std::wstring_view extended = LR"(\\?\)";
	if (path.starts_with(extended))
	{
		path.remove_prefix(extended.size());
	}

	return agent::policy::IsLocalAbsolute(path) ? path : std::wstring_view{};
}

std::wstring FinalPath(const wchar_t* path)
{
	const Handle handle(::CreateFileW(path, FILE_READ_ATTRIBUTES,
		FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
		FILE_FLAG_BACKUP_SEMANTICS, nullptr));
	if (!handle)
	{
		return {};
	}

	const DWORD capacity = ::GetFinalPathNameByHandleW(handle.Get(), nullptr, 0, FILE_NAME_NORMALIZED);
	if (!capacity)
	{
		return {};
	}

	std::wstring buffer(capacity, L'\0');
	const DWORD length = ::GetFinalPathNameByHandleW(handle.Get(), buffer.data(), capacity, FILE_NAME_NORMALIZED);
	if (!length || length >= capacity)
	{
		return {};
	}

	buffer.resize(length);
	return std::wstring(LocalPath(buffer));
}

std::optional<bool> IsRemovable(const wchar_t* destination)
{
	auto actual = FinalPath(destination);
	if (actual.empty())
	{
		const auto attributes = ::GetFileAttributesW(destination);
		const auto error = ::GetLastError();
		if (attributes != INVALID_FILE_ATTRIBUTES ||
			(error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND))
		{
			return std::nullopt;
		}

		const auto parent = std::filesystem::path(destination).parent_path();
		if (parent.empty())
		{
			return std::nullopt;
		}

		actual = FinalPath(parent.c_str());
	}

	if (actual.empty())
	{
		return std::nullopt;
	}

	std::wstring volume(32768, L'\0');
	if (!::GetVolumePathNameW(actual.c_str(), volume.data(), static_cast<DWORD>(volume.size())))
	{
		return std::nullopt;
	}

	const auto type = ::GetDriveTypeW(volume.c_str());
	if (type == DRIVE_UNKNOWN || type == DRIVE_NO_ROOT_DIR)
	{
		return std::nullopt;
	}

	return type == DRIVE_REMOVABLE;
}

bool IsUnderFolder(std::wstring_view file, std::wstring_view folder)
{
	return file.size() > folder.size() &&
		(folder.back() == L'\\' || file[folder.size()] == L'\\') &&
		::CompareStringOrdinal(file.data(), static_cast<int>(folder.size()),
			folder.data(), static_cast<int>(folder.size()), TRUE) == CSTR_EQUAL;
}

} // namespace

using agent::policy::CopyRule;
using agent::policy::MonitoringPolicySnapshot;

const CopyRule* FindCopyRule(const MonitoringPolicySnapshot& snapshot,
	const std::wstring& executable, const wchar_t* source, const wchar_t* destination)
{
	if (LocalPath(source).empty() || LocalPath(destination).empty())
	{
		::OutputDebugStringA("[PathWatch] Copy path outside the supported local absolute format\n");
		return nullptr;
	}

	const auto appliesToProcess = [&executable](const CopyRule& rule) {
		return rule.enabled && rule.process == executable;
	};
	if (std::none_of(snapshot.copyRules.begin(), snapshot.copyRules.end(), appliesToProcess))
	{
		return nullptr;
	}

	const auto removable = IsRemovable(destination);
	if (!removable)
	{
		::OutputDebugStringA("[PathWatch] Could not determine the copy destination volume\n");
		return nullptr;
	}

	if (!*removable)
	{
		return nullptr;
	}

	const auto file = FinalPath(source);
	if (file.empty())
	{
		::OutputDebugStringA("[PathWatch] Could not resolve the source file path\n");
		return nullptr;
	}

	const CopyRule* selected = nullptr;
	size_t selectedFolderLength = 0;
	for (const auto& rule : snapshot.copyRules)
	{
		if (!appliesToProcess(rule))
		{
			continue;
		}

		auto folder = FinalPath(rule.sourceFolder.c_str());
		if (folder.empty())
		{
			::OutputDebugStringA("[PathWatch] Could not resolve a configured source folder\n");
			continue;
		}

		while (folder.size() > 3 && folder.back() == L'\\')
		{
			folder.pop_back();
		}

		if (!IsUnderFolder(file, folder))
		{
			continue;
		}

		if (!selected || folder.size() > selectedFolderLength ||
			(folder.size() == selectedFolderLength && rule.id < selected->id))
		{
			selected = &rule;
			selectedFolderLength = folder.size();
		}
	}

	return selected;
}

} // namespace copy_control
