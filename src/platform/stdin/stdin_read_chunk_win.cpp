// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

#include "platform/stdin/stdin_read_chunk_win.hpp"

#include <algorithm>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace glintfx::platform {

namespace {

// ReadFile takes a DWORD count; a smaller ceiling keeps every call well inside it.
constexpr std::size_t k_max_read_chunk = std::size_t{1} << 30U;

// The pause before asking an empty non-blocking pipe again. That mode offers nothing to wait on.
constexpr DWORD k_no_data_pause_ms = 10;

[[nodiscard]] stdin_read_error system_failure(DWORD code) noexcept {
    return {stdin_read_category::io_failure, static_cast<int>(code)};
}

// A pipe, and not a socket (which also reports FILE_TYPE_PIPE): only a pipe can complete a read
// with zero bytes while its writer is still there.
[[nodiscard]] bool is_pipe(HANDLE handle) noexcept {
    DWORD flags = 0;
    return GetFileType(handle) == FILE_TYPE_PIPE &&
           GetNamedPipeInfo(handle, &flags, nullptr, nullptr, nullptr) != 0;
}

// A pipe left in PIPE_NOWAIT by the parent answers "no data yet" instead of waiting.
[[nodiscard]] bool is_no_data_yet(HANDLE handle, DWORD code) noexcept {
    return code == ERROR_NO_DATA && is_pipe(handle);
}

// A failed ReadFile: a pipe whose writer closed is the end of input, anything else is an error.
[[nodiscard]] stdin_chunk_result outcome_of_failure(DWORD code) noexcept {
    if (code == ERROR_BROKEN_PIPE || code == ERROR_HANDLE_EOF) {
        return std::size_t{0};
    }
    return std::unexpected(system_failure(code));
}

[[nodiscard]] bool is_console(HANDLE handle) noexcept {
    DWORD mode = 0;
    return GetConsoleMode(handle, &mode) != 0;
}

// True when the system does not recognise the handle at all.
[[nodiscard]] bool is_unusable(HANDLE handle) noexcept {
    SetLastError(NO_ERROR);
    return GetFileType(handle) == FILE_TYPE_UNKNOWN && GetLastError() != NO_ERROR;
}

[[nodiscard]] stdin_chunk_result read_chunk_of_handle(std::intptr_t handle, std::byte *dst,
                                                      std::size_t capacity) noexcept {
    // NOLINTNEXTLINE(performance-no-int-to-ptr) reason: undoes the HANDLE cast in stdin_source.
    return read_chunk_win32(reinterpret_cast<void *>(handle), dst, capacity);
}

} // namespace

stdin_chunk_result read_chunk_win32(void *handle, std::byte *dst, std::size_t capacity) noexcept {
    const auto wanted = static_cast<DWORD>(std::min(capacity, k_max_read_chunk));
    for (;;) {
        DWORD got = 0;
        if (ReadFile(handle, dst, wanted, &got, nullptr) != 0) {
            if (got > 0 || !is_pipe(handle)) {
                return static_cast<std::size_t>(got);
            }
            continue;
        }
        const DWORD code = GetLastError();
        // A message-mode pipe hands over a message longer than the buffer in parts: these bytes
        // are good, and the next call gives the rest.
        if (code == ERROR_MORE_DATA && got > 0) {
            return static_cast<std::size_t>(got);
        }
        if (!is_no_data_yet(handle, code)) {
            return outcome_of_failure(code);
        }
        Sleep(k_no_data_pause_ms);
    }
}

std::expected<stdin_source, stdin_read_error> open_stdin_source_win32(void *handle) noexcept {
    if (handle == nullptr || handle == INVALID_HANDLE_VALUE || is_unusable(handle)) {
        return std::unexpected(system_failure(ERROR_INVALID_HANDLE));
    }
    if (is_console(handle)) {
        return std::unexpected(stdin_read_error{stdin_read_category::terminal, 0});
    }
    return stdin_source{&read_chunk_of_handle, reinterpret_cast<std::intptr_t>(handle)};
}

std::expected<stdin_source, stdin_read_error> process_stdin_source() noexcept {
    return open_stdin_source_win32(GetStdHandle(STD_INPUT_HANDLE));
}

} // namespace glintfx::platform
