// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_decode_rows.hpp"

#include <algorithm>
#include <optional>
#include <utility>

#include "compression/inflate_begin.hpp"
#include "compression/inflate_machine.hpp"
#include "compression/inflate_state.hpp"
#include "image/png_expand.hpp"
#include "image/png_idat_source.hpp"
#include "image/png_inflate_map.hpp"
#include "image/png_unfilter.hpp"

namespace glintfx::image::detail {

namespace {

using compression::detail::inflate_begin;
using compression::detail::inflate_refusal;
using compression::detail::inflate_run;
using compression::detail::inflate_state;
using compression::detail::inflate_status;
using compression::detail::inflate_work;

// The image data refused at the first IDAT, by a parse_failure token.
png_refusal data_refusal(const char *token, std::uint64_t first_idat) noexcept {
    return png_refusal{png_refusal_code::parse_failure, token, first_idat};
}

// Maps the status of an inflate call that ended before the row was full.
std::optional<png_refusal> refusal_of_status(const inflate_state &state, inflate_status status,
                                             std::uint64_t first_idat) noexcept {
    if (status == inflate_status::refused) {
        return png_map_inflate_refusal(state.refusal, first_idat);
    }
    // done or need_input: the data ends before the row is complete.
    return data_refusal("image_data_truncated", first_idat);
}

// Fills the whole of `row` (filter byte included) from the inflate. A call stops when the row is
// full; any other stop is the image data ending or failing.
std::optional<png_refusal> fill_raw_row(inflate_state &state, png_idat_source &data,
                                        std::span<std::byte> row,
                                        std::uint64_t first_idat) noexcept {
    std::size_t filled = 0;
    while (filled < row.size()) {
        const auto step = inflate_run(state, data, row.subspan(filled));
        filled += step.written;
        // A row that is whole is accepted whatever stopped the call: the stream may end on the
        // last row (status done), and no further byte is read for it. A refusal is always kept.
        if (filled == row.size() && step.status != inflate_status::refused) {
            break;
        }
        return refusal_of_status(state, step.status, first_idat);
    }
    return std::nullopt;
}

// The filter byte of `current` reverses the data against `prior`, then the data is expanded into
// the destination row. Filter types above 4 and palette indices past the entries are refused.
std::optional<png_refusal> unfilter_and_expand(const png_row_source &source,
                                               std::span<std::byte> current,
                                               std::span<const std::byte> prior,
                                               std::span<std::byte> destination) noexcept {
    const auto &geometry = source.geometry;
    const auto filter = std::to_integer<std::uint8_t>(current[0]);
    const std::size_t bpp = geometry.filter_bytes_per_pixel;
    if (!png_unfilter_row(filter, bpp, current.subspan(1), prior.subspan(1))) {
        return data_refusal("filter_type", source.walk->first_idat_at);
    }
    const png_expand_source expand{geometry.color_type, geometry.depth, source.walk->plte_data,
                                   source.walk->trns_data};
    if (!png_expand_row(expand, current.subspan(1), geometry.width, destination)) {
        return data_refusal("palette_index", source.walk->first_idat_at);
    }
    return std::nullopt;
}

// After the last row, the stream is probed with no room for output: it reads the Adler-32 only when
// the stream ends here, and produces nothing. Trailing data is not decompressed (P-30); a bad
// checksum is the one refusal this probe can give (P-33).
std::optional<png_refusal> finish_stream(inflate_state &state, png_idat_source &data,
                                         std::uint64_t first_idat, bool &checked) noexcept {
    const auto tail = inflate_run(state, data, std::span<std::byte>{});
    checked = state.adler_checked;
    if (state.refusal == inflate_refusal::adler32_mismatch) {
        return png_map_inflate_refusal(inflate_refusal::adler32_mismatch, first_idat);
    }
    // The rows are whole, but the zlib stream has not ended: its input runs out before its end
    // (the block or the Adler-32 is missing). A stream that goes on with data it does not need to
    // read stops at output_full instead, and is accepted (P-30).
    if (tail.status == inflate_status::need_input) {
        return data_refusal("image_data_truncated", first_idat);
    }
    return std::nullopt;
}

} // namespace

std::expected<png_row_result, png_refusal>
png_decode_rows(const png_row_source &source, std::span<std::byte> pixels,
                std::size_t bytes_per_row, const png_scratch_places &places) noexcept {
    const auto &geometry = source.geometry;
    const std::uint64_t first_idat = source.walk->first_idat_at;
    inflate_state &state = *places.state;
    std::span<std::byte> prior = places.prior;
    std::span<std::byte> current = places.current;
    std::fill(prior.begin(), prior.end(), std::byte{0});
    inflate_begin(state, true, source.verify_checksums);
    png_idat_source data(source.file, first_idat);
    png_row_result result{};
    for (std::uint32_t row = 0; row < geometry.height; ++row) {
        if (auto refusal = fill_raw_row(state, data, current, first_idat)) {
            return std::unexpected(*refusal);
        }
        const auto destination =
            pixels.subspan(static_cast<std::size_t>(row) * bytes_per_row,
                           static_cast<std::size_t>(geometry.min_bytes_per_row));
        if (auto refusal = unfilter_and_expand(source, current, prior, destination)) {
            return std::unexpected(*refusal);
        }
        result.work += current.size() + geometry.min_bytes_per_row;
        std::swap(prior, current);
    }
    if (auto refusal = finish_stream(state, data, first_idat, result.checksum_checked)) {
        return std::unexpected(*refusal);
    }
    result.work += source.walk->work + inflate_work(state);
    return result;
}

} // namespace glintfx::image::detail
