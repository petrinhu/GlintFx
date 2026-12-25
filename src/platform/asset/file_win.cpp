// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// file_win.cpp - ASSET-FILE-TETO: the Win32 layer of gltfx_load_file_bytes, compiled only on
// Windows and linked into the library. It is the one place windows.h is included for the file
// reader, so no consumer receives windows.h through include/glintfx/platform/asset/file.hpp
// (leader's decision of 23/12/2026, GL-19: the OS boundary lives in the library's own platform
// layer).
//
// Each function is the Win32 half of a declaration in file.hpp, and reports through an
// out-parameter (os_code) instead of errno: errno is set by the consumer's header code, never
// across the library boundary, where it could belong to another C runtime. None of these allocates
// or throws.

#include <cstddef>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <glintfx/platform/asset/file.hpp>

namespace glintfx::asset::detail {

namespace {

// The HANDLE behind a native_fd. native_fd is an std::intptr_t that win_open_read() filled from a
// HANDLE, so the cast only undoes that round trip; the same idiom as win32/display_adapter.cpp.
HANDLE handle_of(native_fd fd) noexcept {
    // NOLINTNEXTLINE(performance-no-int-to-ptr) reason: undoes win_open_read's HANDLE cast.
    return reinterpret_cast<HANDLE>(fd);
}

// Reads only the attributes of a name, to tell a directory from a file after ERROR_ACCESS_DENIED.
// FILE_READ_ATTRIBUTES is the only access asked for; no data is read through this handle.
bool name_is_directory_by_attributes(const wchar_t *path) noexcept {
    HANDLE handle = ::CreateFileW(
        path, FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
        OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | SECURITY_SQOS_PRESENT | SECURITY_ANONYMOUS,
        nullptr);
    if (handle == INVALID_HANDLE_VALUE) {
        return false;
    }
    BY_HANDLE_FILE_INFORMATION info{};
    const bool directory = ::GetFileInformationByHandle(handle, &info) != FALSE &&
                           (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    ::CloseHandle(handle);
    return directory;
}

} // namespace

// Opens a file for reading, WITHOUT FILE_FLAG_BACKUP_SEMANTICS. A directory fails with
// ERROR_ACCESS_DENIED; only then is its attribute read, so *is_directory tells a directory apart
// from a file the caller may not read. SECURITY_ANONYMOUS with SECURITY_SQOS_PRESENT: a named-pipe
// server can neither impersonate the caller nor query its identity.
native_fd win_open_read(const wchar_t *path, unsigned long *os_code, bool *is_directory) noexcept {
    *is_directory = false;
    HANDLE handle = ::CreateFileW(
        path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | SECURITY_SQOS_PRESENT | SECURITY_ANONYMOUS, nullptr);
    if (handle != INVALID_HANDLE_VALUE) {
        return reinterpret_cast<native_fd>(handle);
    }
    *os_code = ::GetLastError();
    *is_directory = *os_code == ERROR_ACCESS_DENIED && name_is_directory_by_attributes(path);
    return -1;
}

// A disk handle that is not a directory. FILE_TYPE_DISK excludes pipes, character devices and
// consoles; a volume or physical-drive handle is also FILE_TYPE_DISK, so the attribute read must
// succeed too. Any failure of either call is a refusal (fail secure).
bool win_fd_is_regular(native_fd fd) noexcept {
    HANDLE handle = handle_of(fd);
    if (::GetFileType(handle) != FILE_TYPE_DISK) {
        return false;
    }
    BY_HANDLE_FILE_INFORMATION info{};
    if (::GetFileInformationByHandle(handle, &info) == FALSE) {
        return false;
    }
    return (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

long long win_read(native_fd fd, char *buffer, std::size_t count, unsigned long *os_code) noexcept {
    DWORD got = 0;
    if (::ReadFile(handle_of(fd), buffer, static_cast<DWORD>(count), &got, nullptr) == FALSE) {
        *os_code = ::GetLastError();
        return -1;
    }
    return static_cast<long long>(got);
}

void win_close(native_fd fd) noexcept { ::CloseHandle(handle_of(fd)); }

} // namespace glintfx::asset::detail
