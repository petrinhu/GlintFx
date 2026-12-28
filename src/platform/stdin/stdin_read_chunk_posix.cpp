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

} // namespace

// One read(2) call that returns data, the end of input or a failure. An interrupted call (EINTR) is
// retried; a non-blocking descriptor with nothing to give is waited on, so it reads like any other.
std::expected<std::size_t, int> read_chunk_posix(int fd, std::byte *dst, std::size_t capacity) {
    for (;;) {
        const ssize_t got = ::read(fd, dst, capacity);
        if (got >= 0) {
            return static_cast<std::size_t>(got);
        }
        const int failure = errno;
        const int waited = is_no_data_yet(failure) ? wait_for_input(fd) : 0;
        if (waited != 0) {
            return std::unexpected(waited);
        }
        if (failure != EINTR && !is_no_data_yet(failure)) {
            return std::unexpected(failure);
        }
    }
}

bool is_terminal_posix(int fd) noexcept { return ::isatty(fd) == 1; }

} // namespace glintfx::platform
