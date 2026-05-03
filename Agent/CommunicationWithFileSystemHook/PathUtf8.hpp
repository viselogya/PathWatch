/**
 * @file PathUtf8.hpp
 * @brief Конвертация путей Win32 между UTF-8 и wide/native для JSON и protobuf.
 * @project CommunicationWithFileSystemHook
 */

#pragma once

namespace ipc::pathutf8 {

inline std::string WideToUtf8(std::wstring_view w)
{
	if (w.empty() == true)
	{
		return {};
	}

	const int size = ::WideCharToMultiByte(
		CP_UTF8,
		0,
		w.data(),
		static_cast<int>(w.size()),
		nullptr,
		0,
		nullptr,
		nullptr);

	if (size <= 0)
	{
		return {};
	}

	std::string out(static_cast<size_t>(size), '\0');
	::WideCharToMultiByte(
		CP_UTF8,
		0,
		w.data(),
		static_cast<int>(w.size()),
		out.data(),
		size,
		nullptr,
		nullptr);

	return out;
}

inline std::wstring Utf8ToWide(std::string_view utf8)
{
	if (utf8.empty() == true)
	{
		return {};
	}

	const int n = ::MultiByteToWideChar(
		CP_UTF8,
		0,
		utf8.data(),
		static_cast<int>(utf8.size()),
		nullptr,
		0);

	if (n <= 0)
	{
		return {};
	}

	std::wstring w(static_cast<size_t>(n), L'\0');
	::MultiByteToWideChar(
		CP_UTF8,
		0,
		utf8.data(),
		static_cast<int>(utf8.size()),
		w.data(),
		n);

	return w;
}

inline std::string PathToUtf8(const std::filesystem::path& p)
{
	return WideToUtf8(p.native());
}

inline std::filesystem::path Utf8ToPath(const std::string& utf8)
{
	return std::filesystem::path(Utf8ToWide(utf8));
}

} // namespace ipc::pathutf8
