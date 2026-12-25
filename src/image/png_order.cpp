// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_order.hpp"

namespace glintfx::image::detail {
namespace {

png_refusal order_refusal(std::uint64_t offset) noexcept {
    return png_refusal{png_refusal_code::parse_failure, "chunk_order", offset};
}

// D-WP1-0173 (leader, 04/12): the first chunk of the file is IHDR, whatever its case. Any other
// chunk there refuses, ancillary ones included.
std::optional<png_refusal> check_first_chunk(const png_walk_state &state,
                                             const png_chunk_type &type,
                                             std::uint64_t offset) noexcept {
    if (!state.ihdr_seen && !png_type_equals(type, "IHDR")) {
        return order_refusal(offset);
    }
    return std::nullopt;
}

// IHDR and PLTE come once, and PLTE comes before the first IDAT.
std::optional<png_refusal> check_once_and_before_data(const png_walk_state &state,
                                                      const png_chunk_type &type,
                                                      std::uint64_t offset) noexcept {
    if (png_type_equals(type, "IHDR") && state.ihdr_seen) {
        return order_refusal(offset);
    }
    if (png_type_equals(type, "PLTE") && (state.plte_seen || state.idat_seen)) {
        return order_refusal(offset);
    }
    return std::nullopt;
}

// A run of IDAT chunks is consecutive: an IDAT after another chunk ended the run is out of place.
std::optional<png_refusal> check_idat_run(const png_walk_state &state, const png_chunk_type &type,
                                          std::uint64_t offset) noexcept {
    if (png_type_equals(type, "IDAT") && state.idat_run_ended) {
        return order_refusal(offset);
    }
    return std::nullopt;
}

} // namespace

std::optional<png_refusal> png_check_order(const png_walk_state &state, const png_chunk_type &type,
                                           std::uint64_t offset) noexcept {
    if (auto refusal = check_first_chunk(state, type, offset)) {
        return refusal;
    }
    if (auto refusal = check_once_and_before_data(state, type, offset)) {
        return refusal;
    }
    return check_idat_run(state, type, offset);
}

void png_record_chunk(png_walk_state &state, const png_chunk_type &type) noexcept {
    if (png_type_equals(type, "IHDR")) {
        state.ihdr_seen = true;
    }
    if (png_type_equals(type, "PLTE")) {
        state.plte_seen = true;
    }
    if (png_type_equals(type, "IDAT")) {
        state.idat_seen = true;
    } else if (state.idat_seen) {
        state.idat_run_ended = true;
    }
}

} // namespace glintfx::image::detail
