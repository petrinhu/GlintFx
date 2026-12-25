// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <string_view>

// image/png_refusal.hpp - the internal refusal of the PNG chunk walk (IMG-PNG-CHUNKS). The walk
// runs before any public header exists (commits 1 and 2), so it cannot name
// gltfx_err_code::limit_exceeded yet: it returns this value, and the public layer maps it to
// gltfx_err with its code, rejected_value() and byte_offset() (commit 3 only). The token is a
// string literal, so the value never allocates. Decision points that the leader still has to answer
// are marked where they are used (plano-testes.md, E).

namespace glintfx::image::detail {

// The refusal kinds the walk can produce. They map one-to-one onto gltfx_err_code in commit 3.
enum class png_refusal_code : std::uint8_t {
    parse_failure,
    unsupported,
    limit_exceeded,
    invalid_argument,
};

struct png_refusal {
    png_refusal_code code = png_refusal_code::parse_failure;
    // The ficha of Apendice B (rejected_value()), for example "chunk_length" or "ihdr".
    std::string_view token{};
    // The byte_offset() of Apendice B: the start of the chunk at fault, or 0, or the file size.
    std::uint64_t offset = 0;
};

} // namespace glintfx::image::detail
