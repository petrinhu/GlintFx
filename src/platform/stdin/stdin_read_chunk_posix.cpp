// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

#include "platform/stdin/stdin_read_chunk_posix.hpp"

#include <cerrno>
#include <poll.h>
#include <unistd.h>

namespace glintfx::platform {

namespace {

// A descriptor left in non-blocking mode by the parent answers "no data yet" instead of waiting.
[[nodiscard]] bool is_no_data_yet(int os_error) noexcept {
    return os_error == EAGAIN || os_error == EWOULDBLOCK;
}

// Blocks until the descriptor has data or its writer is gone. Returns 0, or the errno of poll(2).
[[nodiscard]] int wait_for_input(int fd) noexcept {
    pollfd waited{fd, POLLIN, 0};
    while (::poll(&waited, 1, -1) < 0) {
        if (errno != EINTR) {
            return errno;
        }
    }
    return 0;
}

[[nodiscard]] stdin_chunk_result system_failure(int os_error) noexcept {
    return std::unexpected(stdin_read_error{stdin_read_category::io_failure, os_error});
}

[[nodiscard]] stdin_chunk_result read_chunk_of_descriptor(std::intptr_t handle, std::byte *dst,
                                                          std::size_t capacity) noexcept {
    return read_chunk_posix(static_cast<int>(handle), dst, capacity);
}

} // namespace

// One read(2) call that returns data, the end of input or a failure. An interrupted call (EINTR) is
// retried; a non-blocking descriptor with nothing to give is waited on, so it reads like any other.
stdin_chunk_result read_chunk_posix(int fd, std::byte *dst, std::size_t capacity) noexcept {
    for (;;) {
        const ssize_t got = ::read(fd, dst, capacity);
        if (got >= 0) {
            return static_cast<std::size_t>(got);
        }
        const int failure = errno;
        const int waited = is_no_data_yet(failure) ? wait_for_input(fd) : 0;
        if (waited != 0) {
            return system_failure(waited);
        }
        if (failure != EINTR && !is_no_data_yet(failure)) {
            return system_failure(failure);
        }
    }
}

std::expected<stdin_source, stdin_read_error> open_stdin_source_posix(int fd) noexcept {
    if (::isatty(fd) == 1) {
        return std::unexpected(stdin_read_error{stdin_read_category::terminal, ENOTTY});
    }
    return stdin_source{&read_chunk_of_descriptor, fd};
}

std::expected<stdin_source, stdin_read_error> process_stdin_source() noexcept {
    return open_stdin_source_posix(STDIN_FILENO);
}

} // namespace glintfx::platform
