// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <expected>
#include <vector>

// platform/stdin/stdin_read_to_end.hpp - STDIN-BYTES (plano-stdin.md, F0/F1): reads a descriptor to
// its end of input, in binary, in pieces of chunk_bytes, and joins them in order. The descriptor is
// a PARAMETER, so the core never has to be pointed at the process's stdin to be tested.
//
// Not yet here (the plan's later slices): the size ceiling (F2, D1) and the terminal refusal (F3,
// D2). Until those land, this function has no limit on the size of its input, and says so.
//
// Errors are returned as the errno of the failed step: EINVAL for chunk_bytes == 0, otherwise the
// errno of read(2). Nothing is returned by halves.
namespace glintfx::platform {

using read_result = std::expected<std::vector<std::byte>, int>;

[[nodiscard]] read_result read_fd_to_end(int fd, std::size_t chunk_bytes);

} // namespace glintfx::platform
