// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <expected>

#include "platform/stdin/stdin_read_to_end.hpp"

// platform/stdin/stdin_read_chunk_posix.hpp - the operating-system reads of the stdin core on
// Linux, on a descriptor the caller names. No system header here (GODS_LAWS.md GL-19): the POSIX
// calls live in stdin_read_chunk_posix.cpp.
namespace glintfx::platform {

// The bytes read (0 means end of input) or the failure. EINTR is retried inside, and a
// non-blocking descriptor with no data yet is waited on.
[[nodiscard]] stdin_chunk_result read_chunk_posix(int fd, std::byte *dst,
                                                  std::size_t capacity) noexcept;

// A source on the descriptor. A terminal is refused at once, never waited on (leader, 25/12/2026).
[[nodiscard]] std::expected<stdin_source, stdin_read_error>
open_stdin_source_posix(int fd) noexcept;

} // namespace glintfx::platform
