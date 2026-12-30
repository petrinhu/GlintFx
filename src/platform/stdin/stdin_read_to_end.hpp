// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>

#include "platform/stdin/stdin_read_error.hpp"

// platform/stdin/stdin_read_to_end.hpp - reads a source to its end of input, in binary, in pieces
// of chunk_bytes, and hands each piece to a sink in order. It calls no operating system function:
// the source comes from stdin_read_chunk_posix or stdin_read_chunk_win, one file per system,
// chosen by CMake.
//
// The ceiling: the input may not exceed max_bytes. The count is checked before a piece is handed
// over, so the sink never receives a byte past the ceiling. A failure means the caller discards
// what the sink already holds: nothing is returned by halves.
namespace glintfx::platform {

using stdin_chunk_result = std::expected<std::size_t, stdin_read_error>;

// One open source. read_chunk returns the bytes read (0 means end of input) or the failure.
struct stdin_source {
    stdin_chunk_result (*read_chunk)(std::intptr_t handle, std::byte *dst,
                                     std::size_t capacity) noexcept;
    std::intptr_t handle;
};

// Where the pieces go. append returns false when it cannot keep the piece (no memory).
struct stdin_sink {
    bool (*append)(void *context, const std::byte *data, std::size_t size) noexcept;
    void *context;
};

using stdin_read_status = std::expected<void, stdin_read_error>;

[[nodiscard]] stdin_read_status read_to_end(const stdin_source &source, const stdin_sink &sink,
                                            std::size_t chunk_bytes,
                                            std::uint64_t max_bytes) noexcept;

// The standard input of this process, defined once per system. A terminal (a console) is refused
// here, before any read.
[[nodiscard]] std::expected<stdin_source, stdin_read_error> process_stdin_source() noexcept;

} // namespace glintfx::platform
