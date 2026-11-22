#pragma once

namespace ipc::policy {

inline constexpr DWORD MaxFrame = 256 * 1024;
inline constexpr DWORD TimeoutMs = 800;

class Handle
{
    HANDLE m_handle;
public:
    explicit Handle(HANDLE handle) : m_handle(handle) {}
    ~Handle() { if (*this) ::CloseHandle(m_handle); }
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    explicit operator bool() const { return m_handle && m_handle != INVALID_HANDLE_VALUE; }
    HANDLE Get() const { return m_handle; }
};

inline bool Await(HANDLE pipe, OVERLAPPED& task, DWORD& count, ULONGLONG deadline)
{
    const ULONGLONG now = ::GetTickCount64();
    const DWORD wait = now >= deadline ? 0 : static_cast<DWORD>(deadline - now);
    if (::WaitForSingleObject(task.hEvent, wait) == WAIT_OBJECT_0)
        return ::GetOverlappedResult(pipe, &task, &count, FALSE) != FALSE;
    ::CancelIoEx(pipe, &task);
    // The caller owns OVERLAPPED and the buffer until cancellation has completed.
    ::GetOverlappedResult(pipe, &task, &count, TRUE);
    return false;
}

inline bool Connect(HANDLE pipe)
{
    const Handle event(::CreateEventW(nullptr, TRUE, FALSE, nullptr));
    if (!event)
        return false;
    OVERLAPPED task{};
    task.hEvent = event.Get();
    if (::ConnectNamedPipe(pipe, &task))
        return true;
    const auto error = ::GetLastError();
    if (error == ERROR_PIPE_CONNECTED)
        return true;
    DWORD unused = 0;
    return error == ERROR_IO_PENDING && Await(pipe, task, unused, ::GetTickCount64() + TimeoutMs);
}

inline bool Transfer(HANDLE pipe, char* buffer, DWORD size, bool write, ULONGLONG deadline)
{
    const Handle event(::CreateEventW(nullptr, TRUE, FALSE, nullptr));
    if (!event)
        return false;
    DWORD offset = 0;
    while (offset < size && ::GetTickCount64() < deadline)
    {
        ::ResetEvent(event.Get());
        OVERLAPPED task{};
        task.hEvent = event.Get();
        DWORD transferred = 0;
        const BOOL immediate = write
            ? ::WriteFile(pipe, buffer + offset, size - offset, &transferred, &task)
            : ::ReadFile(pipe, buffer + offset, size - offset, &transferred, &task);
        if (!immediate &&
            (::GetLastError() != ERROR_IO_PENDING || !Await(pipe, task, transferred, deadline)))
            return false;
        if (!transferred)
            return false;
        offset += transferred;
    }
    return offset == size;
}

inline bool Send(HANDLE pipe, std::string payload)
{
    if (payload.empty() || payload.size() > MaxFrame)
        return false;
    DWORD count = static_cast<DWORD>(payload.size());
    const auto deadline = ::GetTickCount64() + TimeoutMs;
    return Transfer(pipe, reinterpret_cast<char*>(&count), sizeof(count), true, deadline) &&
        Transfer(pipe, payload.data(), count, true, deadline);
}

inline bool Receive(HANDLE pipe, std::string& payload)
{
    DWORD count = 0;
    const auto deadline = ::GetTickCount64() + TimeoutMs;
    if (!Transfer(pipe, reinterpret_cast<char*>(&count), sizeof(count), false, deadline) ||
        !count || count > MaxFrame)
        return false;
    payload.resize(count);
    return Transfer(pipe, payload.data(), count, false, deadline);
}

} // namespace ipc::policy
