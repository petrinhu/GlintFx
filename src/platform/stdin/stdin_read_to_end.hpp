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
// k_default_max_stdin_bytes. The default value is a PROPOSAL, not the leader's decision (D1 in
// plano-stdin.md sec. 7): it is the file ceiling, 512 MiB, and it is marked here until D1 is
// answered.
//
// Not yet here: the terminal refusal (F3, D2). Descriptor 0 is never read by this core on its own.
//
// Errors are returned as the errno of the failed step: EINVAL for chunk_bytes == 0, EFBIG when the
// input is over the ceiling (the internal code until the public API review names it, D4), otherwise
// the errno of read(2). Nothing is returned by halves.
namespace glintfx::platform {

using read_result = std::expected<std::vector<std::byte>, int>;

// PROPOSTA (plano-stdin.md D1, pendente do líder): 512 MiB, igual ao teto de arquivo.
inline constexpr std::size_t k_default_max_stdin_bytes = std::size_t{512} << 20U;

[[nodiscard]] read_result read_fd_to_end(int fd, std::size_t chunk_bytes,
                                         std::size_t max_bytes = 0);

} // namespace glintfx::platform
