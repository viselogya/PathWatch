#include "pch.h"

#include <shobjidl.h>
#include <wrl/client.h>

namespace {

constexpr int kCopy = 100;
HWND sourceEdit;
HWND destinationEdit;
HWND resultLabel;

enum class CopyApi { Basic, Extended, Modern };

DWORD Copy(const std::wstring& source, const std::wstring& destination, CopyApi api = CopyApi::Basic)
{
    if (!std::filesystem::path(source).is_absolute() ||
        !std::filesystem::path(destination).is_absolute())
    {
        return ERROR_INVALID_PARAMETER;
    }
    switch (api)
    {
    case CopyApi::Extended:
        return CopyFileExW(source.c_str(), destination.c_str(), nullptr, nullptr, nullptr, 0)
            ? ERROR_SUCCESS : GetLastError();
    case CopyApi::Modern:
    {
        const HRESULT result = CopyFile2(source.c_str(), destination.c_str(), nullptr);
        return SUCCEEDED(result) ? ERROR_SUCCESS : static_cast<DWORD>(result);
    }
    default:
        return CopyFileW(source.c_str(), destination.c_str(), FALSE) ? ERROR_SUCCESS : GetLastError();
    }
}

DWORD WriteProbe(const std::wstring& path)
{
    const HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr,
        CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return GetLastError();
    constexpr char content[] = "PathWatch write probe";
    DWORD written = 0;
    const DWORD result = WriteFile(file, content, sizeof(content) - 1, &written, nullptr)
        ? ERROR_SUCCESS : GetLastError();
    CloseHandle(file);
    return result;
}

HRESULT ShellCopy(const std::wstring& source, const std::filesystem::path& destination)
{
    using Microsoft::WRL::ComPtr;
    ComPtr<IFileOperation> operation;
    auto result = CoCreateInstance(CLSID_FileOperation, nullptr, CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(&operation));
    if (FAILED(result))
        return result;
    result = operation->SetOperationFlags(FOF_NO_UI | FOFX_EARLYFAILURE);
    if (FAILED(result))
        return result;

    ComPtr<IShellItem> item;
    result = SHCreateItemFromParsingName(source.c_str(), nullptr, IID_PPV_ARGS(&item));
    if (FAILED(result))
        return result;
    ComPtr<IShellItem> folder;
    result = SHCreateItemFromParsingName(destination.parent_path().c_str(), nullptr, IID_PPV_ARGS(&folder));
    if (FAILED(result))
        return result;
    result = operation->CopyItem(item.Get(), folder.Get(), destination.filename().c_str(), nullptr);
    if (FAILED(result))
        return result;
    result = operation->PerformOperations();
    if (FAILED(result))
        return result;
    BOOL aborted = FALSE;
    result = operation->GetAnyOperationsAborted(&aborted);
    return SUCCEEDED(result) && aborted ? HRESULT_FROM_WIN32(ERROR_CANCELLED) : result;
}

std::wstring ReadEdit(HWND edit)
{
    const int length = GetWindowTextLengthW(edit);
    std::wstring value(static_cast<size_t>(length) + 1, L'\0');
    GetWindowTextW(edit, value.data(), length + 1);
    value.resize(static_cast<size_t>(length));
    return value;
}

HWND AddControl(HWND window, const wchar_t* type, const wchar_t* text, DWORD style,
                int x, int y, int width, int height, INT_PTR id = 0)
{
    return CreateWindowExW(0, type, text, WS_CHILD | WS_VISIBLE | style, x, y, width, height,
        window, reinterpret_cast<HMENU>(id), GetModuleHandleW(nullptr), nullptr);
}

LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        AddControl(window, L"STATIC", L"Откуда", 0, 16, 18, 90, 22);
        sourceEdit = AddControl(window, L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 100, 16, 490, 24);
        AddControl(window, L"STATIC", L"Куда", 0, 16, 52, 90, 22);
        destinationEdit = AddControl(window, L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 100, 50, 490, 24);
        AddControl(window, L"BUTTON", L"Копировать", WS_TABSTOP | BS_DEFPUSHBUTTON, 100, 85, 130, 32, kCopy);
        resultLabel = AddControl(window, L"STATIC", L"", 0, 100, 130, 490, 60);
        return 0;
    case WM_COMMAND:
        if (LOWORD(wParam) == kCopy && HIWORD(wParam) == BN_CLICKED)
        {
            const DWORD error = Copy(ReadEdit(sourceEdit), ReadEdit(destinationEdit));
            if (error == ERROR_SUCCESS)
            {
                SetWindowTextW(resultLabel, L"Файл скопирован.");
            }
            else
            {
                wchar_t description[256]{};
                FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                    nullptr, error, 0, description, ARRAYSIZE(description), nullptr);
                const std::wstring text = L"Ошибка " + std::to_wstring(error) + L". " + description;
                SetWindowTextW(resultLabel, text.c_str());
            }
            return 0;
        }
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

} // namespace

int wmain(int argc, wchar_t** argv)
{
    if (argc == 2 && std::wstring_view(argv[1]) == L"--stdio")
    {
        const auto com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        // UTF-16 Win32 paths are transported as UTF-8 lines through a redirected console.
        std::string source;
        std::string destination;
        const auto wide = [](const std::string& value) {
            const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                value.data(), static_cast<int>(value.size()), nullptr, 0);
            std::wstring result(static_cast<size_t>(count), L'\0');
            if (count)
            {
                MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
                    static_cast<int>(value.size()), result.data(), count);
            }
            return result;
        };
        std::cout << "ready" << std::endl;
        while (std::getline(std::cin, source) && std::getline(std::cin, destination))
        {
            LARGE_INTEGER start{}, end{};
            QueryPerformanceCounter(&start);
            const auto target = wide(destination);
            DWORD error;
            if (source == ":write")
                error = WriteProbe(target);
            else if (source.starts_with(":copyex:"))
                error = Copy(wide(source.substr(8)), target, CopyApi::Extended);
            else if (source.starts_with(":copy2:"))
                error = Copy(wide(source.substr(7)), target, CopyApi::Modern);
            else if (source.starts_with(":shell:"))
                error = static_cast<DWORD>(FAILED(com) ? com : ShellCopy(wide(source.substr(7)), target));
            else
                error = Copy(wide(source), target);
            QueryPerformanceCounter(&end);
            LARGE_INTEGER frequency{};
            QueryPerformanceFrequency(&frequency);
            const auto micros = (end.QuadPart - start.QuadPart) * 1000000 / frequency.QuadPart;
            std::cout << error << ' ' << micros << std::endl;
        }
        if (SUCCEEDED(com))
            CoUninitialize();
        return 0;
    }

    FreeConsole();
    const auto module = GetModuleHandleW(nullptr);
    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = module;
    windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    windowClass.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
    windowClass.lpszClassName = L"PathWatchCopyDemo";
    if (!RegisterClassW(&windowClass))
    {
        return 1;
    }
    HWND window = CreateWindowExW(0, windowClass.lpszClassName, L"PathWatch — копирование файла",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU, CW_USEDEFAULT, CW_USEDEFAULT, 625, 240,
        nullptr, nullptr, module, nullptr);
    if (!window)
    {
        return 1;
    }
    ShowWindow(window, SW_SHOW);
    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0)
    {
        if (!IsDialogMessageW(window, &message))
        {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    return 0;
}
