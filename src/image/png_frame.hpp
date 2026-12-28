// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

#include "image/png_chunk_type.hpp"
#include "image/png_refusal.hpp"

// image/png_frame.hpp - frames one chunk of a PNG file (PNG 3 section 5.3): its Length, its Type,
// the data, and whether its CRC-32 is right. It does not judge the chunk: the walk decides what a
// wrong checksum or an unknown type means. Internal to the library.

namespace glintfx::image::detail {

struct png_frame {
    // Where the chunk starts (the first byte of its Length field).
    std::uint64_t offset = 0;
    png_chunk_type type{};
    std::span<const std::byte> data{};
    // true when the checksum matches, or when it was not checked (verify_checksums is false).
    bool crc_ok = true;
    // Where the next chunk starts.
    std::uint64_t next = 0;
};

// Frames the chunk at `at`. Refused "chunk_length" when its length is above 2147483647 or when the
// chunk (12 bytes plus its length) does not fit in what is left of `file`, and "chunk_type" when a
// byte of its type is not an ASCII letter. Adds the bytes it reads to `work`.
[[nodiscard]] std::expected<png_frame, png_refusal> png_frame_chunk(std::span<const std::byte> file,
                                                                    std::uint64_t at,
                                                                    bool verify_checksums,
                                                                    std::uint64_t &work) noexcept;

} // namespace glintfx::image::detail
