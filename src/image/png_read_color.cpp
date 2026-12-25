// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "glintfx/image/png_color.hpp"
#include "image/png_colour_decide.hpp"
#include "image/png_read_options.hpp"
#include "image/png_read_refusal.hpp"
#include "image/png_walk.hpp"
#include "image/png_walk_state.hpp"

// image/png_read_color.cpp - the public reader of the colour struct (image/png_color.hpp). It runs
// THE CHUNK WALK, decides the colour (image/png_colour_decide.hpp) and copies the kept colour
// chunks as stored.

namespace glintfx::image {
namespace {

using detail::png_colour_fields;

void copy_colour_chunks(const png_colour_fields &colour, gltfx_png_color &out) noexcept {
    out.has_cicp = colour.has_cicp;
    out.cicp.color_primaries = colour.cicp.color_primaries;
    out.cicp.transfer_function = colour.cicp.transfer_function;
    out.cicp.matrix_coefficients = colour.cicp.matrix_coefficients;
    out.cicp.video_full_range_flag = colour.cicp.video_full_range_flag;
    out.has_iccp = colour.has_iccp;
    out.iccp.profile_name = colour.iccp.profile_name;
    out.iccp.compressed_profile = colour.iccp.compressed_profile;
    out.has_srgb = colour.has_srgb;
    out.srgb_rendering_intent = static_cast<gltfx_png_rendering_intent>(colour.srgb_intent);
    out.has_gama = colour.has_gama;
    out.gamma_times_100000 = colour.gamma;
}

void copy_colour_measures(const png_colour_fields &colour, gltfx_png_color &out) noexcept {
    out.has_chrm = colour.has_chrm;
    out.chromaticities.white_point_x = colour.chrm.white_point_x;
    out.chromaticities.white_point_y = colour.chrm.white_point_y;
    out.chromaticities.red_x = colour.chrm.red_x;
    out.chromaticities.red_y = colour.chrm.red_y;
    out.chromaticities.green_x = colour.chrm.green_x;
    out.chromaticities.green_y = colour.chrm.green_y;
    out.chromaticities.blue_x = colour.chrm.blue_x;
    out.chromaticities.blue_y = colour.chrm.blue_y;
    out.has_sbit = colour.has_sbit;
    out.significant_bits.gray = colour.sbit.gray;
    out.significant_bits.red = colour.sbit.red;
    out.significant_bits.green = colour.sbit.green;
    out.significant_bits.blue = colour.sbit.blue;
    out.significant_bits.alpha = colour.sbit.alpha;
}

void copy_mastering_and_light(const png_colour_fields &colour, gltfx_png_color &out) noexcept {
    out.has_mdcv = colour.has_mdcv;
    out.mastering_display.red_x_times_50000 = colour.mdcv.red_x;
    out.mastering_display.red_y_times_50000 = colour.mdcv.red_y;
    out.mastering_display.green_x_times_50000 = colour.mdcv.green_x;
    out.mastering_display.green_y_times_50000 = colour.mdcv.green_y;
    out.mastering_display.blue_x_times_50000 = colour.mdcv.blue_x;
    out.mastering_display.blue_y_times_50000 = colour.mdcv.blue_y;
    out.mastering_display.white_point_x_times_50000 = colour.mdcv.white_point_x;
    out.mastering_display.white_point_y_times_50000 = colour.mdcv.white_point_y;
    out.mastering_display.max_luminance_times_10000 = colour.mdcv.max_luminance;
    out.mastering_display.min_luminance_times_10000 = colour.mdcv.min_luminance;
    out.has_clli = colour.has_clli;
    out.content_light_level.max_content_light_level_times_10000 =
        colour.clli.max_content_light_level;
    out.content_light_level.max_frame_average_light_level_times_10000 =
        colour.clli.max_frame_average_light_level;
}

gltfx_png_color to_color(const detail::png_colour_decision &decision,
                         const png_colour_fields &colour) noexcept {
    gltfx_png_color out{};
    out.deciding_chunk = static_cast<gltfx_png_color_chunk>(decision.deciding);
    out.interpretation = static_cast<gltfx_png_color_interpretation>(decision.interpretation);
    copy_colour_chunks(colour, out);
    copy_colour_measures(colour, out);
    copy_mastering_and_light(colour, out);
    return out;
}

} // namespace

gltfx_rslt<gltfx_png_color> gltfx_png_read_color(std::span<const std::byte> file,
                                                 const gltfx_png_read_options &options) noexcept {
    detail::png_walk_state state{};
    const auto walked = detail::png_walk_file(file, detail::to_walk_options(options), state);
    if (!walked) {
        return gltfx_rslt<gltfx_png_color>::err(detail::refusal_to_err(walked.error()));
    }
    const auto decision = detail::png_decide_colour(state.collected.colour);
    return gltfx_rslt<gltfx_png_color>::ok(to_color(decision, state.collected.colour));
}

} // namespace glintfx::image
