// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>

#include "glintfx/image/png_info.hpp"
#include "image/png_read_options.hpp"
#include "image/png_read_refusal.hpp"
#include "image/png_walk.hpp"
#include "image/png_walk_state.hpp"

// image/png_read_info.cpp - the public reader of the information struct (image/png_info.hpp). It
// runs THE CHUNK WALK over the bytes and copies the header and the ancillary results into
// gltfx_png_info, field by field.

namespace glintfx::image {
namespace {

using detail::png_walk_state;

gltfx_png_info to_info(const png_walk_state &state) noexcept {
    gltfx_png_info info{};
    info.width = state.header.width;
    info.height = state.header.height;
    info.bit_depth = state.header.depth;
    info.color_type = static_cast<gltfx_png_color_type>(state.header.color_type);
    info.interlace = static_cast<gltfx_png_interlace>(state.header.interlace);
    const auto &collected = state.collected;
    info.is_animated = collected.is_animated;
    info.static_image_is_first_frame = collected.static_image_is_first_frame;
    info.animation_frame_count = collected.animation_frame_count;
    info.has_background = collected.has_background;
    info.background.gray = collected.background.gray;
    info.background.red = collected.background.red;
    info.background.green = collected.background.green;
    info.background.blue = collected.background.blue;
    info.background.palette_index = collected.background.palette_index;
    return info;
}

void copy_physical(const png_walk_state &state, gltfx_png_info &info) noexcept {
    const auto &physical = state.collected.physical_dimensions;
    info.has_physical_dimensions = state.collected.has_physical_dimensions;
    info.physical_dimensions.pixels_per_unit_x = physical.pixels_per_unit_x;
    info.physical_dimensions.pixels_per_unit_y = physical.pixels_per_unit_y;
    info.physical_dimensions.unit = static_cast<gltfx_png_physical_unit>(physical.unit);
}

void copy_counters(const png_walk_state &state, gltfx_png_info &info) noexcept {
    info.ancillary_dropped_bad_crc = state.collected.ancillary_dropped_bad_crc;
    info.ancillary_dropped_malformed = state.collected.ancillary_dropped_malformed;
    info.ancillary_not_read = state.collected.ancillary_not_read;
}

} // namespace

gltfx_rslt<gltfx_png_info> gltfx_png_read_info(std::span<const std::byte> file,
                                               const gltfx_png_read_options &options) noexcept {
    png_walk_state state{};
    const auto walked = detail::png_walk_file(file, detail::to_walk_options(options), state);
    if (!walked) {
        return gltfx_rslt<gltfx_png_info>::err(detail::refusal_to_err(walked.error()));
    }
    gltfx_png_info info = to_info(state);
    copy_physical(state, info);
    copy_counters(state, info);
    return gltfx_rslt<gltfx_png_info>::ok(info);
}

} // namespace glintfx::image
