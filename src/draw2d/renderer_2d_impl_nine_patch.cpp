// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// renderer_2d_impl_nine_patch.cpp - the frame path of renderer_2d_impl (R2D-NINEPATCH, N5b-1):
// the checks of the call (N4), the cut of the frame into parts and tiles (N2, N3), the limits of
// each tile (order section 2.1, leitura A), the mirror of the finished frame, and the transform of
// the batch, then one piece in the list (N5a).

#include "draw2d/renderer_2d_impl.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "draw2d/nine_patch_check.hpp"
#include "draw2d/nine_patch_geometry.hpp"
#include "draw2d/nine_patch_tiles.hpp"
#include "draw2d/piece_list.hpp"
#include "draw2d/pod_buffer.hpp"
#include "draw2d/quad_vertices.hpp"
#include "draw2d/texture_extent.hpp"
#include "draw2d/texture_reader_check.hpp"
#include "draw2d/triangle_batch.hpp"

namespace glintfx::draw2d {
namespace {

// The part indices of nine_patch_part (nine_patch_geometry.hpp).
constexpr std::size_t kTop = 1;
constexpr std::size_t kLeft = 3;
constexpr std::size_t kMiddle = 4;
constexpr std::size_t kRight = 5;
constexpr std::size_t kBottom = 7;

// The span of one part along x and along y: its destination and its source range, as
// nine_patch_tiles.cpp reads them.
nine_patch_tile x_span(const nine_patch_piece &piece) noexcept {
    return nine_patch_tile{piece.dest_x_min, piece.dest_x_max, piece.src_u_min, piece.src_u_max};
}

nine_patch_tile y_span(const nine_patch_piece &piece) noexcept {
    return nine_patch_tile{piece.dest_y_min, piece.dest_y_max, piece.src_v_min, piece.src_v_max};
}

// The axis of one part, built from its span, its tile length and its mode, as nine_patch_tiles.cpp
// builds it (the same fields, the same modes).
nine_patch_axis axis_of(const nine_patch_tile &span, double tile_length,
                        gltfx_nine_patch_repeat mode) noexcept {
    nine_patch_axis axis;
    axis.dest_min = span.dest_min;
    axis.dest_max = span.dest_max;
    axis.src_min = span.src_min;
    axis.src_max = span.src_max;
    axis.tile_length = tile_length;
    axis.mode = mode;
    return axis;
}

// The texel range one axis of one tile reads: lo and hi, 0 and 1 for a stretched axis.
struct texel_range {
    float lo = 0.0F;
    float hi = 1.0F;
};

// The range of one axis (section 2.1): a tiled axis reads the PART, half a texel in from each end
// of it, or the middle of it when it is shorter than a texel; a stretched axis (and a corner, or a
// thickness of a border) reads the image as one, 0 to 1.
texel_range texel_range_of_axis(bool tiled, double part_min, double part_max,
                                double extent) noexcept {
    if (!tiled) {
        return texel_range{0.0F, 1.0F};
    }
    if (part_max - part_min < 1.0) {
        const auto middle = static_cast<float>(((part_min + part_max) / 2.0) / extent);
        return texel_range{middle, middle};
    }
    return texel_range{static_cast<float>((part_min + 0.5) / extent),
                       static_cast<float>((part_max - 0.5) / extent)};
}

// The four corners of a rectangle, in the order of quad_corners_world: TL, TR, BR, BL.
quad_corners_world corners_of(const gltfx_rect_world &rect) noexcept {
    const double x0 = rect.corner.x;
    const double y0 = rect.corner.y;
    const double x1 = rect.corner.x + rect.size.x;
    const double y1 = rect.corner.y + rect.size.y;
    return {gltfx_vec2_world{x0, y0}, gltfx_vec2_world{x1, y0}, gltfx_vec2_world{x1, y1},
            gltfx_vec2_world{x0, y1}};
}

// What every tile of one call reads: the texture size in texels, the tint, the affine of the batch,
// and the mirror of the finished frame around the centre of the rectangle. The mirror reflects the
// frame; the texture coordinates stay with the corner they were given.
struct frame_reading {
    double texture_width = 0.0;
    double texture_height = 0.0;
    gltfx_rgba tint{1.0F, 1.0F, 1.0F, 1.0F};
    pixel_affine affine{};
    bool flip_x = false;
    bool flip_y = false;
    double center_x = 0.0;
    double center_y = 0.0;
};

// The reading of one call, taken once from the paint, the rectangle and the texture.
frame_reading reading_of(const gltfx_nine_patch_paint &paint, const gltfx_rect_world &rect,
                         const texture_extent &extent, const pixel_affine &affine) noexcept {
    frame_reading reading;
    reading.texture_width = static_cast<double>(extent.width);
    reading.texture_height = static_cast<double>(extent.height);
    reading.tint = paint.tint;
    reading.affine = affine;
    const auto mirror_bits = static_cast<std::uint8_t>(paint.region.mirror);
    reading.flip_x = (mirror_bits & 1U) != 0U; // flip_left_right
    reading.flip_y = (mirror_bits & 2U) != 0U; // flip_top_bottom
    reading.center_x = rect.corner.x + rect.size.x / 2.0;
    reading.center_y = rect.corner.y + rect.size.y / 2.0;
    return reading;
}

// One coordinate of a corner, reflected about the centre when the frame is mirrored on that axis.
double mirrored(double value, bool flip, double center) noexcept {
    return flip ? 2.0 * center - value : value;
}

// The four world corners of one tile, in the order of quad_corners_world, after the mirror.
quad_corners_world tile_corners(const frame_reading &reading, const nine_patch_tile &tx,
                                const nine_patch_tile &ty) noexcept {
    const double x0 = mirrored(tx.dest_min, reading.flip_x, reading.center_x);
    const double x1 = mirrored(tx.dest_max, reading.flip_x, reading.center_x);
    const double y0 = mirrored(ty.dest_min, reading.flip_y, reading.center_y);
    const double y1 = mirrored(ty.dest_max, reading.flip_y, reading.center_y);
    return {gltfx_vec2_world{x0, y0}, gltfx_vec2_world{x1, y0}, gltfx_vec2_world{x1, y1},
            gltfx_vec2_world{x0, y1}};
}

// The four texture corners of one tile, normalised by the texture size, in the order TL, TR, BR,
// BL.
quad_texture_corners tile_texture_corners(const frame_reading &reading, const nine_patch_tile &tx,
                                          const nine_patch_tile &ty) noexcept {
    const float u0 = static_cast<float>(tx.src_min / reading.texture_width);
    const float u1 = static_cast<float>(tx.src_max / reading.texture_width);
    const float v0 = static_cast<float>(ty.src_min / reading.texture_height);
    const float v1 = static_cast<float>(ty.src_max / reading.texture_height);
    return {quad_texture_corner{u0, v0, 1.0F}, quad_texture_corner{u1, v0, 1.0F},
            quad_texture_corner{u1, v1, 1.0F}, quad_texture_corner{u0, v1, 1.0F}};
}

// The tile to fill: its two spans, and the limits of its part.
struct tile_request {
    nine_patch_tile tx;
    nine_patch_tile ty;
    frame_limits limits;
};

// Fills one tile in place: the transformed corners, the texture corners, the tint and the limits.
void fill_tile_quad(frame_quad &quad, const frame_reading &reading,
                    const tile_request &tile) noexcept {
    quad.corners = quad_vertices(tile_corners(reading, tile.tx, tile.ty), reading.affine);
    quad.texture_corners = tile_texture_corners(reading, tile.tx, tile.ty);
    quad.color = reading.tint;
    quad.limits = tile.limits;
}

// Whether each axis of a part repeats: the edges and the middle, by the nine_patch_part index.
struct part_repeats {
    bool repeats_x = false;
    bool repeats_y = false;
};

part_repeats repeats_of(std::size_t index) noexcept {
    return {index == kTop || index == kBottom || index == kMiddle,
            index == kLeft || index == kRight || index == kMiddle};
}

// An axis tiles when its part repeats along it and the mode is not stretch.
bool axis_tiles(bool repeats, gltfx_nine_patch_repeat mode) noexcept {
    return repeats && mode != gltfx_nine_patch_repeat::stretch;
}

// One part of the frame, with what it needs to be cut into tiles.
struct part_input {
    const nine_patch_piece &piece;
    std::size_t index{};
    nine_patch_part_tiles lengths;
    gltfx_nine_patch_repeat repeat_x{};
    gltfx_nine_patch_repeat repeat_y{};
};

// The texture limits of one part on each axis (section 2.1, through texel_range_of_axis).
frame_limits limits_of_part(const part_input &in, const frame_reading &reading,
                            const part_repeats &repeats) noexcept {
    const texel_range u =
        texel_range_of_axis(axis_tiles(repeats.repeats_x, in.repeat_x), in.piece.src_u_min,
                            in.piece.src_u_max, reading.texture_width);
    const texel_range v =
        texel_range_of_axis(axis_tiles(repeats.repeats_y, in.repeat_y), in.piece.src_v_min,
                            in.piece.src_v_max, reading.texture_height);
    frame_limits limits;
    limits.u_min = u.lo;
    limits.u_max = u.hi;
    limits.v_min = v.lo;
    limits.v_max = v.hi;
    return limits;
}

// The tile at the given index of one axis: a repeated tile, or the whole span of the part when the
// axis does not repeat.
nine_patch_tile tile_of_axis(const nine_patch_tile &span, const nine_patch_axis &axis, bool repeats,
                             std::uint64_t index) noexcept {
    if (repeats) {
        return nine_patch_axis_tile(axis, index);
    }
    return span;
}

// Every tile of one drawn part, written from out in the order of the loops (across, then along).
// Returns how many tiles it wrote.
std::size_t emit_part_quads(const frame_reading &reading, const part_input &in,
                            frame_quad *out) noexcept {
    const part_repeats repeats = repeats_of(in.index);
    const nine_patch_tile x_part = x_span(in.piece);
    const nine_patch_tile y_part = y_span(in.piece);
    const nine_patch_axis x = axis_of(x_part, in.lengths.x, in.repeat_x);
    const nine_patch_axis y = axis_of(y_part, in.lengths.y, in.repeat_y);
    const frame_limits limits = limits_of_part(in, reading, repeats);
    const std::uint64_t across = repeats.repeats_x ? nine_patch_axis_tile_count(x) : 1;
    const std::uint64_t along = repeats.repeats_y ? nine_patch_axis_tile_count(y) : 1;
    std::size_t written = 0;
    for (std::uint64_t ix = 0; ix < across; ++ix) {
        const nine_patch_tile tx = tile_of_axis(x_part, x, repeats.repeats_x, ix);
        for (std::uint64_t iy = 0; iy < along; ++iy) {
            const nine_patch_tile ty = tile_of_axis(y_part, y, repeats.repeats_y, iy);
            fill_tile_quad(out[written], reading, tile_request{tx, ty, limits});
            ++written;
        }
    }
    return written;
}

// The parts of one frame, their tile lengths, and the patch that names how each axis repeats.
struct frame_parts {
    // References cannot take a default member initializer, so the constructor binds them (cppcheck
    // uninitMemberVarNoCtor, preci --changed of 09/12): the same three references as before.
    frame_parts(const std::array<nine_patch_piece, 9> &parts_in,
                const std::array<nine_patch_part_tiles, 9> &lengths_in,
                const gltfx_nine_patch &patch_in)
        : parts(parts_in), lengths(lengths_in), patch(patch_in) {}
    const std::array<nine_patch_piece, 9> &parts;
    const std::array<nine_patch_part_tiles, 9> &lengths;
    const gltfx_nine_patch &patch;
};

// Every drawn part of the frame, in the order of the part index. Returns how many tiles it wrote.
std::size_t emit_frame_quads(const frame_reading &reading, const frame_parts &frame,
                             frame_quad *out) noexcept {
    std::size_t written = 0;
    for (std::size_t index = 0; index < frame.parts.size(); ++index) {
        const nine_patch_piece &piece = frame.parts[index];
        if (!piece.draws) {
            continue;
        }
        const part_input in{piece, index, frame.lengths[index], frame.patch.repeat_horizontal,
                            frame.patch.repeat_vertical};
        written += emit_part_quads(reading, in, out + written);
    }
    return written;
}

} // namespace
} // namespace glintfx::draw2d

namespace glintfx {

void renderer_2d_impl::draw_nine_patch(const texture_2d_impl *texture,
                                       const gltfx_nine_patch_paint &paint,
                                       const gltfx_rect_world &rect,
                                       gltfx_draw_layer layer) noexcept {
    if (!frame_open) {
        tally.piece_outside_frame();
        return;
    }
    // The owner is read here; a null texture is texture_not_open, decided by the owner check.
    draw_frame_checked(
        draw2d::frame_owner_call{texture, paint, draw2d::refusal_of_texture_owner(texture, this)},
        rect, layer);
}

namespace {

// The values and the owner of one call, as the reason that refuses it (none when it passes). A
// null texture has no extent to read; the owner reason already refused it.
gltfx_draw_2d_refusal value_refusal_of(const draw2d::frame_owner_call &call,
                                       const gltfx_rect_world &rect) noexcept {
    const draw2d::texture_extent extent =
        call.texture == nullptr ? draw2d::texture_extent{}
                                : draw2d::texture_extent{call.texture->width, call.texture->height};
    const draw2d::nine_patch_call check{call.paint, rect, call.owner, extent};
    return draw2d::refusal_of_nine_patch_call(check);
}

} // namespace

// The atlas frame (N7b): the owner and the receipt are read by refusal_of_atlas_reading() (the same
// atom as draw_atlas_quad()), then the frame checks and the emission of draw_nine_patch().
void renderer_2d_impl::draw_atlas_nine_patch(const draw2d::atlas_nine_patch_call &call,
                                             const gltfx_rect_world &rect,
                                             gltfx_draw_layer layer) noexcept {
    if (!frame_open) {
        tally.piece_outside_frame();
        return;
    }
    draw_frame_checked(draw2d::frame_owner_call{call.texture, call.paint,
                                                draw2d::refusal_of_atlas_reading(call.texture, this,
                                                                                 call.receipt)},
                       rect, layer);
}

// The frame checks of one call, in the order of the HEAD: the values and the owner, then the pixel
// range, then the frame itself. A refused frame is counted once and draws nothing.
void renderer_2d_impl::draw_frame_checked(const draw2d::frame_owner_call &call,
                                          const gltfx_rect_world &rect,
                                          gltfx_draw_layer layer) noexcept {
    gltfx_draw_2d_refusal refusal = value_refusal_of(call, rect);
    if (refusal == gltfx_draw_2d_refusal::none) {
        refusal = pixel_refusal_of(rect);
    }
    if (refusal != gltfx_draw_2d_refusal::none) {
        tally.piece_refused(refusal);
        return;
    }
    emit_frame_piece(call.texture, call.paint, rect, layer);
}

// The pixel range of the rectangle, as the reason that refuses it (none when it is in range).
gltfx_draw_2d_refusal
renderer_2d_impl::pixel_refusal_of(const gltfx_rect_world &rect) const noexcept {
    const draw2d::quad_corners_world rect_world = draw2d::corners_of(rect);
    return draw2d::quad_in_pixel_range(rect_world, affine)
               ? gltfx_draw_2d_refusal::none
               : gltfx_draw_2d_refusal::pixel_position_out_of_range;
}

// The frame past its checks: the cut into parts and tiles, the scratch for the tiles, and one frame
// piece in the list. A frame with no tile is one piece drawn with nothing sent (P-16, the
// defaults): counted as drawn, and it adds no vertex and no draw call.
void renderer_2d_impl::emit_frame_piece(const texture_2d_impl *texture,
                                        const gltfx_nine_patch_paint &paint,
                                        const gltfx_rect_world &rect,
                                        gltfx_draw_layer layer) noexcept {
    const std::array<draw2d::nine_patch_piece, 9> parts =
        draw2d::split_nine_patch(paint.region.source, paint.patch, rect);
    const std::uint64_t tiles = draw2d::nine_patch_frame_tile_count(parts, paint.patch);
    if (end_piece_early(texture, tiles)) {
        return;
    }
    const std::array<draw2d::nine_patch_part_tiles, 9> lengths =
        draw2d::nine_patch_tile_lengths(parts);
    draw2d::pod_buffer<draw2d::frame_quad> scratch{};
    if (!reserve_frame_scratch(tiles, scratch)) {
        tally.piece_dropped_out_of_memory();
        return;
    }
    const draw2d::frame_parts frame{parts, lengths, paint.patch};
    // The texture is not null here: end_piece_early refused it above.
    const draw2d::texture_extent extent{texture->width, texture->height};
    const draw2d::frame_reading reading = draw2d::reading_of(paint, rect, extent, affine);
    const std::size_t written = draw2d::emit_frame_quads(reading, frame, scratch.data);
    add_frame_piece_to_list(texture, scratch.data, written, layer);
    scratch_allocator.release(scratch.data);
}

// Counts and ends a frame piece that has nothing to send: no tile to draw (counted as drawn, P-16),
// or a null texture (texture_not_open). True when it ended the piece.
bool renderer_2d_impl::end_piece_early(const texture_2d_impl *texture,
                                       std::uint64_t tiles) noexcept {
    if (tiles == 0) {
        tally.piece_drawn();
        return true;
    }
    if (texture == nullptr) {
        tally.piece_refused(gltfx_draw_2d_refusal::texture_not_open);
        return true;
    }
    return false;
}

// Reserves the scratch for the tiles of one frame. True when the scratch can take them.
bool renderer_2d_impl::reserve_frame_scratch(
    std::uint64_t tiles, draw2d::pod_buffer<draw2d::frame_quad> &scratch) noexcept {
    return draw2d::ensure_room(scratch_allocator, scratch, static_cast<std::size_t>(tiles)) &&
           scratch.data != nullptr;
}

// The tiles written from quads, kept as one frame piece in the list. A refused frame is counted
// once as dropped, the one way a frame piece can be lost after its checks.
void renderer_2d_impl::add_frame_piece_to_list(const texture_2d_impl *texture,
                                               draw2d::frame_quad *quads, std::size_t count,
                                               gltfx_draw_layer layer) noexcept {
    const bool added = pieces.add_frame(
        draw2d::frame_piece_input{std::span<const draw2d::frame_quad>{quads, count},
                                  texture->gl_name,
                                  texture->filter == gltfx_texture_filter::pixel_art},
        layer.value);
    if (!added) {
        tally.piece_dropped_out_of_memory();
    }
}

} // namespace glintfx
