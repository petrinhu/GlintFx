// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

#include "platform/stdin/stdin_read_to_end.hpp"

#include "platform/stdin/stdin_read_chunk_posix.hpp"

#include <cerrno>
#include <cstddef>
#include <new>
#include <stdexcept>

namespace glintfx::platform {

namespace {

// Joins one piece of input, as read, onto what was already read: the only growth point of the loop.
void append_piece(std::vector<std::byte> &out, const std::byte *piece, std::size_t count) {
    out.insert(out.end(), piece, piece + static_cast<std::ptrdiff_t>(count));
}

// Reads pieces of at most chunk_bytes until read() reports end of input (0), joining them in order.
// A short read is normal on a pipe and just adds one more piece; the loop ends only at 0 or an
// error. The ceiling is checked before a piece is kept: a piece that would pass max_bytes ends the
// read with EFBIG, and the bytes read so far are dropped with it. It may throw when the allocator
// refuses; read_fd_to_end turns that into ENOMEM and never lets it out.
read_result read_pieces(int fd, std::size_t chunk_bytes, std::size_t max_bytes) {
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
        // Written as a subtraction so the sum never overflows: out.size() <= max_bytes always
        // holds.
        if (*got > max_bytes - out.size()) {
            return std::unexpected(EFBIG);
        }
        append_piece(out, chunk.data(), *got);
    }
}

} // namespace

// GL-22: an allocation the system refuses is an error value (ENOMEM), never an exception out of the
// core.
read_result read_fd_to_end(int fd, std::size_t chunk_bytes, std::size_t max_bytes) {
    if (chunk_bytes == 0) {
        return std::unexpected(EINVAL);
    }
    // D2 (leader, 25/12/2026): a terminal is refused, never waited on. ENOTTY is the internal code.
    if (is_terminal_posix(fd)) {
        return std::unexpected(ENOTTY);
    }
    const std::size_t ceiling = max_bytes == 0 ? k_default_max_stdin_bytes : max_bytes;
    try {
        return read_pieces(fd, chunk_bytes, ceiling);
    } catch (const std::bad_alloc &) {
        return std::unexpected(ENOMEM);
    } catch (const std::length_error &) {
        return std::unexpected(ENOMEM);
    }
}

} // namespace glintfx::platform
