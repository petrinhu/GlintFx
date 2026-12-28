// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

// image/png_expand.hpp - expands one unfiltered PNG row to rgba8 (IMG-PNG, ordem 2.2; the rules of
// image/png_decode.hpp, the rgba8 form). Internal to the library. The colour is never converted:
// only the sample is rescaled to 8 bits, and tRNS only sets alpha.

namespace glintfx::image::detail {

// What a row needs from the file: its colour type and depth, the PLTE bytes (3 per entry) and the
// tRNS bytes (empty when there is none).
struct png_expand_source {
    std::uint8_t color_type = 0;
    std::uint8_t depth = 0;
    std::span<const std::byte> palette{};
    std::span<const std::byte> trns{};
};

// Writes `width` pixels of rgba8 into `out` (4 bytes each). Returns false, with `out` partly
// written, when an indexed pixel names an entry the palette does not have.
[[nodiscard]] bool png_expand_row(const png_expand_source &source, std::span<const std::byte> row,
                                  std::uint32_t width, std::span<std::byte> out) noexcept;

} // namespace glintfx::image::detail
