// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_colour_chunks.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

#include "image/png_be16.hpp"
#include "image/png_be32.hpp"
#include "image/png_text_keyword.hpp"

namespace glintfx::image::detail {
namespace {

using result = png_ancillary_result;

constexpr std::uint8_t k_max_intent = 3;
constexpr std::size_t k_chrm_length = 32;
constexpr std::size_t k_mdcv_length = 24;
constexpr std::size_t k_clli_length = 8;

// A colour chunk is kept only before PLTE and before the first IDAT (image/png_color.hpp).
bool colour_position_ok(const png_walk_state &state) noexcept {
    return !state.plte_seen && !state.idat_seen;
}

std::optional<std::size_t> find_zero(std::span<const std::byte> data, std::size_t from) noexcept {
    for (std::size_t index = from; index < data.size(); ++index) {
        if (data[index] == std::byte{0}) {
            return index;
        }
    }
    return std::nullopt;
}

result apply_cicp(const png_frame &frame, png_walk_state &state) noexcept {
    auto &colour = state.collected.colour;
    if (!colour_position_ok(state) || colour.has_cicp || frame.data.size() != 4) {
        return result::malformed;
    }
    const auto matrix = std::to_integer<std::uint8_t>(frame.data[2]);
    const auto full_range = std::to_integer<std::uint8_t>(frame.data[3]);
    if (matrix != 0 || full_range > 1) {
        return result::malformed;
    }
    colour.cicp = {std::to_integer<std::uint8_t>(frame.data[0]),
                   std::to_integer<std::uint8_t>(frame.data[1]), matrix, full_range};
    colour.has_cicp = true;
    return result::kept;
}

// iCCP: the name (a keyword), a zero, the compression method (0 only), then the profile, not
// decompressed.
result apply_iccp(const png_frame &frame, png_walk_state &state) noexcept {
    auto &colour = state.collected.colour;
    if (!colour_position_ok(state) || colour.has_iccp) {
        return result::malformed;
    }
    const auto zero = find_zero(frame.data, 0);
    if (!zero || !png_keyword_is_valid(frame.data.first(*zero)) || *zero + 1 >= frame.data.size() ||
        std::to_integer<std::uint8_t>(frame.data[*zero + 1]) != 0) {
        return result::malformed;
    }
    const auto name = frame.data.first(*zero);
    colour.iccp.profile_name =
        std::string_view(reinterpret_cast<const char *>(name.data()), name.size());
    colour.iccp.compressed_profile = frame.data.subspan(*zero + 2);
    colour.has_iccp = true;
    return result::kept;
}

result apply_srgb(const png_frame &frame, png_walk_state &state) noexcept {
    auto &colour = state.collected.colour;
    if (!colour_position_ok(state) || colour.has_srgb || frame.data.size() != 1) {
        return result::malformed;
    }
    const auto intent = std::to_integer<std::uint8_t>(frame.data[0]);
    if (intent > k_max_intent) {
        return result::malformed;
    }
    colour.srgb_intent = intent;
    colour.has_srgb = true;
    return result::kept;
}

result apply_gama(const png_frame &frame, png_walk_state &state) noexcept {
    auto &colour = state.collected.colour;
    if (!colour_position_ok(state) || colour.has_gama || frame.data.size() != 4) {
        return result::malformed;
    }
    colour.gamma = png_be32(frame.data, 0);
    colour.has_gama = true;
    return result::kept;
}

result apply_chrm(const png_frame &frame, png_walk_state &state) noexcept {
    auto &colour = state.collected.colour;
    if (!colour_position_ok(state) || colour.has_chrm || frame.data.size() != k_chrm_length) {
        return result::malformed;
    }
    auto &chrm = colour.chrm;
    chrm.white_point_x = png_be32(frame.data, 0);
    chrm.white_point_y = png_be32(frame.data, 4);
    chrm.red_x = png_be32(frame.data, 8);
    chrm.red_y = png_be32(frame.data, 12);
    chrm.green_x = png_be32(frame.data, 16);
    chrm.green_y = png_be32(frame.data, 20);
    chrm.blue_x = png_be32(frame.data, 24);
    chrm.blue_y = png_be32(frame.data, 28);
    colour.has_chrm = true;
    return result::kept;
}

// The number of sBIT bytes for the colour type (PNG 3 section 11.3.2.4), 0 when the type has none.
std::size_t sbit_length(std::uint8_t color_type) noexcept {
    switch (color_type) {
    case 0:
        return 1;
    case 4:
        return 2;
    case 2:
    case 3:
        return 3;
    case 6:
        return 4;
    default:
        return 0;
    }
}

// Each sample from 1 to the sample depth: the bit depth, or 8 for an indexed image.
bool sbit_samples_fit(std::span<const std::byte> data, std::uint8_t sample_depth) noexcept {
    for (const std::byte sample : data) {
        const auto value = std::to_integer<std::uint8_t>(sample);
        if (value == 0 || value > sample_depth) {
            return false;
        }
    }
    return true;
}

result apply_sbit(const png_frame &frame, png_walk_state &state) noexcept {
    auto &colour = state.collected.colour;
    const std::size_t length = sbit_length(state.header.color_type);
    if (!colour_position_ok(state) || colour.has_sbit || length == 0 ||
        frame.data.size() != length) {
        return result::malformed;
    }
    const std::uint8_t sample_depth = state.header.color_type == 3 ? 8 : state.header.depth;
    if (!sbit_samples_fit(frame.data, sample_depth)) {
        return result::malformed;
    }
    auto &sbit = colour.sbit;
    const auto at = [&](std::size_t index) {
        return std::to_integer<std::uint8_t>(frame.data[index]);
    };
    switch (state.header.color_type) {
    case 0:
        sbit.gray = at(0);
        break;
    case 4:
        sbit.gray = at(0);
        sbit.alpha = at(1);
        break;
    case 2:
    case 3:
        sbit.red = at(0);
        sbit.green = at(1);
        sbit.blue = at(2);
        break;
    default:
        sbit.red = at(0);
        sbit.green = at(1);
        sbit.blue = at(2);
        sbit.alpha = at(3);
        break;
    }
    colour.has_sbit = true;
    return result::kept;
}

// mDCV needs a cICP kept before it: a cICP dropped by its own rule takes the mDCV with it
// (image/png_color.hpp).
result apply_mdcv(const png_frame &frame, png_walk_state &state) noexcept {
    auto &colour = state.collected.colour;
    if (!colour_position_ok(state) || colour.has_mdcv || !colour.has_cicp ||
        frame.data.size() != k_mdcv_length) {
        return result::malformed;
    }
    auto &mdcv = colour.mdcv;
    mdcv.red_x = png_be16(frame.data, 0);
    mdcv.red_y = png_be16(frame.data, 2);
    mdcv.green_x = png_be16(frame.data, 4);
    mdcv.green_y = png_be16(frame.data, 6);
    mdcv.blue_x = png_be16(frame.data, 8);
    mdcv.blue_y = png_be16(frame.data, 10);
    mdcv.white_point_x = png_be16(frame.data, 12);
    mdcv.white_point_y = png_be16(frame.data, 14);
    mdcv.max_luminance = png_be32(frame.data, 16);
    mdcv.min_luminance = png_be32(frame.data, 20);
    colour.has_mdcv = true;
    return result::kept;
}

result apply_clli(const png_frame &frame, png_walk_state &state) noexcept {
    auto &colour = state.collected.colour;
    if (!colour_position_ok(state) || colour.has_clli || frame.data.size() != k_clli_length) {
        return result::malformed;
    }
    colour.clli.max_content_light_level = png_be32(frame.data, 0);
    colour.clli.max_frame_average_light_level = png_be32(frame.data, 4);
    colour.has_clli = true;
    return result::kept;
}

} // namespace

bool png_is_colour_chunk(const png_chunk_type &type) noexcept {
    return png_type_equals(type, "cICP") || png_type_equals(type, "iCCP") ||
           png_type_equals(type, "sRGB") || png_type_equals(type, "gAMA") ||
           png_type_equals(type, "cHRM") || png_type_equals(type, "sBIT") ||
           png_type_equals(type, "mDCV") || png_type_equals(type, "cLLI");
}

png_ancillary_result png_apply_colour(const png_frame &frame, png_walk_state &state) noexcept {
    if (png_type_equals(frame.type, "cICP")) {
        return apply_cicp(frame, state);
    }
    if (png_type_equals(frame.type, "iCCP")) {
        return apply_iccp(frame, state);
    }
    if (png_type_equals(frame.type, "sRGB")) {
        return apply_srgb(frame, state);
    }
    if (png_type_equals(frame.type, "gAMA")) {
        return apply_gama(frame, state);
    }
    if (png_type_equals(frame.type, "cHRM")) {
        return apply_chrm(frame, state);
    }
    if (png_type_equals(frame.type, "sBIT")) {
        return apply_sbit(frame, state);
    }
    if (png_type_equals(frame.type, "mDCV")) {
        return apply_mdcv(frame, state);
    }
    return apply_clli(frame, state);
}

} // namespace glintfx::image::detail
