// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <expected>
#include <vector>

// platform/stdin/stdin_read_to_end.hpp - STDIN-BYTES (plano-stdin.md, F0/F1/F2): reads a descriptor
// to its end of input, in binary, in pieces of chunk_bytes, and joins them in order. The descriptor
// is a PARAMETER, so the core never has to be pointed at the process's stdin to be tested.
//
// The ceiling (F2): the input may not exceed max_bytes. The count is checked before each piece is
// kept, so an input one byte over the ceiling returns EFBIG and NO byte of it. max_bytes == 0 means
// k_default_max_stdin_bytes, 512 MiB, the same ceiling as the file read (leader's decision of
// 25/12/2026, decisoes-autonomas-2026-12.md).
//
// The terminal refusal (F3, D2, leader's decision of 25/12/2026): a descriptor that is a terminal
// gives ENOTTY at once, without reading. Descriptor 0 is never read by this core on its own.
//
// Errors are returned as the errno of the failed step: EINVAL for chunk_bytes == 0, ENOTTY for a
// terminal input, EFBIG when the input is over the ceiling (internal codes until the public API
// review names them, D4), otherwise the errno of read(2). Nothing is returned by halves.
namespace glintfx::platform {

using read_result = std::expected<std::vector<std::byte>, int>;

// Default ceiling for the standard input: 512 MiB, the same as the file read (leader's decision of
// 25/12/2026).
inline constexpr std::size_t k_default_max_stdin_bytes = std::size_t{512} << 20U;

[[nodiscard]] read_result read_fd_to_end(int fd, std::size_t chunk_bytes,
                                         std::size_t max_bytes = 0);

} // namespace glintfx::platform
