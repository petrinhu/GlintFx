// SPDX-License-Identifier: AGPL-3.0-or-later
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

bool win_name_is_directory(const wchar_t *path) noexcept {
    const DWORD attributes = ::GetFileAttributesW(path);
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

// SECURITY_ANONYMOUS with SECURITY_SQOS_PRESENT: a server reached through a named pipe can neither
// impersonate the caller nor query its identity; a local file read needs neither.
native_fd win_open_read(const wchar_t *path, unsigned long *os_code) noexcept {
    const HANDLE handle = ::CreateFileW(
        path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | SECURITY_SQOS_PRESENT | SECURITY_ANONYMOUS, nullptr);
    if (handle == INVALID_HANDLE_VALUE) {
        *os_code = ::GetLastError();
        return -1;
    }
    return reinterpret_cast<native_fd>(handle);
}

// A disk handle that is not a directory. FILE_TYPE_DISK excludes pipes, character devices and
// consoles; a volume or physical-drive handle is also FILE_TYPE_DISK, so the attribute read must
// succeed too. Any failure of either call is a refusal (fail secure).
bool win_fd_is_regular(native_fd fd) noexcept {
    const HANDLE handle = reinterpret_cast<HANDLE>(fd);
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
    if (::ReadFile(reinterpret_cast<HANDLE>(fd), buffer, static_cast<DWORD>(count), &got,
                   nullptr) == FALSE) {
        *os_code = ::GetLastError();
        return -1;
    }
    return static_cast<long long>(got);
}

void win_close(native_fd fd) noexcept { ::CloseHandle(reinterpret_cast<HANDLE>(fd)); }

} // namespace glintfx::asset::detail
