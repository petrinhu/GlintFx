// SPDX-License-Identifier: AGPL-3.0-or-later
#include <glintfx/draw2d/frame_2d_report.hpp>

namespace glintfx {

std::string_view gltfx_draw_2d_refusal_name(gltfx_draw_2d_refusal reason) noexcept {
    switch (reason) {
    case gltfx_draw_2d_refusal::none:
        return "none";
    case gltfx_draw_2d_refusal::not_a_number:
        return "not_a_number";
    case gltfx_draw_2d_refusal::infinite:
        return "infinite";
    case gltfx_draw_2d_refusal::negative_size:
        return "negative_size";
    case gltfx_draw_2d_refusal::index_out_of_range:
        return "index_out_of_range";
    case gltfx_draw_2d_refusal::count_not_multiple_of_three:
        return "count_not_multiple_of_three";
    case gltfx_draw_2d_refusal::unknown_option:
        return "unknown_option";
    case gltfx_draw_2d_refusal::too_many_vertices:
        return "too_many_vertices";
    case gltfx_draw_2d_refusal::pixel_position_out_of_range:
        return "pixel_position_out_of_range";
    case gltfx_draw_2d_refusal::texture_not_open:
        return "texture_not_open";
    case gltfx_draw_2d_refusal::texture_other_renderer:
        return "texture_other_renderer";
    case gltfx_draw_2d_refusal::region_out_of_range:
        return "region_out_of_range";
    case gltfx_draw_2d_refusal::degenerate_quad:
        return "degenerate_quad";
    case gltfx_draw_2d_refusal::stencil_unavailable:
        return "stencil_unavailable";
    case gltfx_draw_2d_refusal::stale_region:
        return "stale_region";
    case gltfx_draw_2d_refusal::region_other_atlas:
        return "region_other_atlas";
    case gltfx_draw_2d_refusal::invalid_contour_ends:
        return "invalid_contour_ends";
    case gltfx_draw_2d_refusal::too_many_crossings:
        return "too_many_crossings";
    }
    return "unknown"; // a value a NEWER glintfx produced (docs/api-conventions.md R4)
}

} // namespace glintfx
