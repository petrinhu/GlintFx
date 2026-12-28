// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>

#include "image/png_refusal.hpp"
#include "image/png_walk_options.hpp"

// image/png_ihdr.hpp - the IHDR chunk, PNG 3 section 11.2.1: its 13 bytes, field by field, and the
// limits of the caller (image/png_info.hpp, THE CHUNK WALK). Internal to the library.

namespace glintfx::image::detail {

// The fields of IHDR as the file stores them, each already checked against section 11.2.1.
struct png_header {
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint8_t depth = 0;
    std::uint8_t color_type = 0;
    std::uint8_t interlace = 0;
};

// Parses the IHDR data (`data`, which the walk found at `offset`). Refuses in the order of the walk
// (D-WP1-0175: the field that comes first in the file wins): length, width, height, colour type,
// bit depth, compression, filter, interlace.
[[nodiscard]] std::expected<png_header, png_refusal> png_parse_ihdr(std::span<const std::byte> data,
                                                                    std::uint64_t offset) noexcept;

// The caller's limits, checked after the fields of the format pass: width, then height, then pixels
// counted in 64 bits (D-WP1-0175 for the same group). Empty when the image is within the limits.
[[nodiscard]] std::optional<png_refusal> png_check_ihdr_limits(const png_header &header,
                                                               const png_walk_options &options,
                                                               std::uint64_t offset) noexcept;

} // namespace glintfx::image::detail
