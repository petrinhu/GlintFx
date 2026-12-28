// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

#include "image/png_decode_geometry.hpp"
#include "image/png_refusal.hpp"
#include "image/png_scratch.hpp"
#include "image/png_walk_state.hpp"

// image/png_decode_rows.hpp - the row loop of one decode (IMG-PNG, ordem 2.2 and 2.5): each row is
// inflated from the IDAT data, unfiltered against the row above, and expanded to rgba8 into the
// destination. It stops at the last row (P-30); the Adler-32 is read only when the stream ends
// there (P-27). Internal to the library.

namespace glintfx::image::detail {

// What the row loop reads: the file, the walk that accepted it (its palette, tRNS, first IDAT and
// work counter), the geometry, and whether the Adler-32 is checked.
struct png_row_source {
    std::span<const std::byte> file{};
    const png_walk_state *walk = nullptr;
    png_decode_geometry geometry{};
    bool verify_checksums = true;
};

// What the loop learned: whether the Adler-32 was read and matched, and the work counted so far
// (the walk, the inflate, the rows unfiltered and the bytes written; P-06).
struct png_row_result {
    bool checksum_checked = false;
    std::uint64_t work = 0;
};

// Decodes every row of `source` into `pixels`, `bytes_per_row` apart, with the working memory in
// `places`. Returns the first refusal of the image data, by its ficha and the offset of the first
// IDAT chunk.
[[nodiscard]] std::expected<png_row_result, png_refusal>
png_decode_rows(const png_row_source &source, std::span<std::byte> pixels,
                std::size_t bytes_per_row, const png_scratch_places &places) noexcept;

} // namespace glintfx::image::detail
