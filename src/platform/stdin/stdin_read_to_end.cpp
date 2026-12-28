// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

#include "platform/stdin/stdin_read_to_end.hpp"

#include "platform/stdin/stdin_read_chunk_posix.hpp"

#include <cerrno>

namespace glintfx::platform {

namespace {

// Joins one piece of input, as read, onto what was already read: the only growth point of the loop.
void append_piece(std::vector<std::byte> &out, const std::byte *piece, std::size_t count) {
    out.insert(out.end(), piece, piece + static_cast<std::ptrdiff_t>(count));
}

} // namespace

// Reads pieces of at most chunk_bytes until read() reports end of input (0), joining them in order.
// A short read is normal on a pipe and just adds one more piece; the loop ends only at 0 or an
// error.
std::expected<std::vector<std::byte>, int> read_fd_to_end(int fd, std::size_t chunk_bytes) {
    if (chunk_bytes == 0) {
        return std::unexpected(EINVAL);
    }
    std::vector<std::byte> chunk(chunk_bytes);
    std::vector<std::byte> out;
    for (;;) {
        const auto got = read_chunk_posix(fd, chunk.data(), chunk.size());
        if (!got) {
            return std::unexpected(got.error());
        }
        if (*got == 0) {
            return out;
        }
        append_piece(out, chunk.data(), *got);
    }
}

} // namespace glintfx::platform
