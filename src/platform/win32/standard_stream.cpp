// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

#include "platform/win32/standard_stream.hpp"

#include <algorithm>
#include <cstddef>
#include <span>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "platform/standard_stream.hpp"

namespace glintfx::platform {

namespace {

// WriteFile takes a DWORD count; a smaller ceiling keeps every attempt well inside it.
constexpr std::size_t k_max_write_chunk = std::size_t{1} << 30;

// One WriteFile attempt on a handle, in DWORD-sized chunks.
class win32_handle_port {
  public:
    explicit win32_handle_port(HANDLE handle) noexcept : handle_(handle) {}

    [[nodiscard]] standard_stream_attempt write_some(std::span<const std::byte> rest) noexcept {
        const auto chunk = static_cast<DWORD>(std::min(rest.size(), k_max_write_chunk));
        DWORD written = 0;
        if (WriteFile(handle_, rest.data(), chunk, &written, nullptr) == 0) {
            return std::unexpected(failure_from_win32(GetLastError()));
        }
        return static_cast<std::size_t>(written);
    }

  private:
    HANDLE handle_;
};

} // namespace

standard_stream_failure failure_from_win32(unsigned long os_code) noexcept {
    switch (os_code) {
    case ERROR_BROKEN_PIPE:
    case ERROR_NO_DATA:
        return {standard_stream_error::broken_pipe, static_cast<int>(os_code)};
    case ERROR_DISK_FULL:
    case ERROR_HANDLE_DISK_FULL:
        return {standard_stream_error::no_space, static_cast<int>(os_code)};
    default:
        return {standard_stream_error::io_failure, static_cast<int>(os_code)};
    }
}

standard_stream_result write_standard_handle(void *handle,
                                             std::span<const std::byte> bytes) noexcept {
    if (handle == nullptr || handle == INVALID_HANDLE_VALUE) {
        return std::unexpected(standard_stream_failure{standard_stream_error::io_failure,
                                                       static_cast<int>(ERROR_INVALID_HANDLE)});
    }
    win32_handle_port port(static_cast<HANDLE>(handle));
    return write_all(port, bytes);
}

} // namespace glintfx::platform
