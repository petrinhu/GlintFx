// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_plte.hpp"

#include <expected>

#include "image/png_format.hpp"

namespace glintfx::image::detail {
namespace {

png_refusal plte_refusal(std::uint64_t offset) noexcept {
    return png_refusal{png_refusal_code::parse_failure, "plte", offset};
}

// A PLTE is a whole number of 3-byte entries, one to 256 of them (section 11.2.2).
bool entry_count_ok(std::size_t size) noexcept {
    return size != 0 && size % 3 == 0 && size / 3 <= k_png_palette_entries_max;
}

// Greyscale images (colour types 0 and 4) have no palette at all (section 11.2.2).
bool colour_type_takes_palette(std::uint8_t color_type) noexcept {
    return color_type != 0 && color_type != 4;
}

// An indexed image indexes its palette with `depth` bits: entries past 2^depth cannot be used.
bool fits_bit_depth(std::size_t entries, const png_header &header) noexcept {
    if (header.color_type != 3) {
        return true;
    }
    return entries <= (std::size_t{1} << header.depth);
}

} // namespace

std::expected<std::size_t, png_refusal> png_check_plte(std::span<const std::byte> data,
                                                       const png_header &header,
                                                       std::uint64_t offset) noexcept {
    const std::size_t size = data.size();
    if (!entry_count_ok(size) || !colour_type_takes_palette(header.color_type)) {
        return std::unexpected(plte_refusal(offset));
    }
    const std::size_t entries = size / 3;
    if (!fits_bit_depth(entries, header)) {
        return std::unexpected(plte_refusal(offset));
    }
    return entries;
}

} // namespace glintfx::image::detail
