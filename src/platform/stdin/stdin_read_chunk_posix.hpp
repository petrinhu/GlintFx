// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <expected>

// platform/stdin/stdin_read_chunk_posix.hpp - STDIN-BYTES (plano-stdin.md, F0/F1): the one
// operating-system read the stdin core needs, on a descriptor the caller names. No system header
// here (GODS_LAWS.md GL-19): the POSIX call lives in stdin_read_chunk_posix.cpp.
//
// Returns the number of bytes read (0 means end of input) or the errno of the failed read.
// EINTR is retried inside, so a signal never shows up as a failure.
namespace glintfx::platform {

[[nodiscard]] std::expected<std::size_t, int> read_chunk_posix(int fd, std::byte *dst,
                                                               std::size_t capacity);

// True when the descriptor is a terminal (isatty). A closed or invalid descriptor is not a
// terminal.
[[nodiscard]] bool is_terminal_posix(int fd) noexcept;

} // namespace glintfx::platform
