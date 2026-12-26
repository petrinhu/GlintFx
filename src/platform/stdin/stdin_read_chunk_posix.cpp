// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

#include "platform/stdin/stdin_read_chunk_posix.hpp"

#include <cerrno>
#include <unistd.h>

namespace glintfx::platform {

// One read(2) call, retried while it is only interrupted by a signal (EINTR).
std::expected<std::size_t, int> read_chunk_posix(int fd, std::byte *dst, std::size_t capacity) {
    for (;;) {
        const ssize_t got = ::read(fd, dst, capacity);
        if (got >= 0) {
            return static_cast<std::size_t>(got);
        }
        if (errno != EINTR) {
            return std::unexpected(errno);
        }
    }
}

bool is_terminal_posix(int fd) noexcept { return ::isatty(fd) == 1; }

} // namespace glintfx::platform
