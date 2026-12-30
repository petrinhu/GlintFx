// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

#include "platform/stdin/stdin_read_to_end.hpp"

#include <new>
#include <stdexcept>
#include <vector>

namespace glintfx::platform {

namespace {

[[nodiscard]] stdin_read_status failed(stdin_read_category category) noexcept {
    return std::unexpected(stdin_read_error{category, 0});
}

// Reads pieces until the source reports end of input (0). A short read is normal on a pipe and
// just adds one more piece. It may throw when the allocator refuses the piece buffer; read_to_end
// turns that into out_of_memory.
stdin_read_status read_pieces(const stdin_source &source, const stdin_sink &sink,
                              std::size_t chunk_bytes, std::uint64_t max_bytes) {
    std::vector<std::byte> chunk(chunk_bytes);
    std::uint64_t total = 0;
    for (;;) {
        const auto got = source.read_chunk(source.handle, chunk.data(), chunk.size());
        if (!got) {
            return std::unexpected(got.error());
        }
        if (*got == 0) {
            return {};
        }
        // Written as a subtraction so the sum never overflows: total <= max_bytes always holds.
        if (*got > max_bytes - total) {
            return failed(stdin_read_category::over_ceiling);
        }
        if (!sink.append(sink.context, chunk.data(), *got)) {
            return failed(stdin_read_category::out_of_memory);
        }
        total += *got;
    }
}

} // namespace

// GL-22: an allocation the system refuses is an error value, never an exception out of the core.
stdin_read_status read_to_end(const stdin_source &source, const stdin_sink &sink,
                              std::size_t chunk_bytes, std::uint64_t max_bytes) noexcept {
    if (chunk_bytes == 0) {
        return failed(stdin_read_category::invalid_argument);
    }
    try {
        return read_pieces(source, sink, chunk_bytes, max_bytes);
    } catch (const std::bad_alloc &) {
        return failed(stdin_read_category::out_of_memory);
    } catch (const std::length_error &) {
        return failed(stdin_read_category::out_of_memory);
    }
}

} // namespace glintfx::platform
