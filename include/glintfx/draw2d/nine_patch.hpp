// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/core/color.hpp>
#include <glintfx/draw2d/texture_region.hpp>

// draw2d/nine_patch.hpp. A frame drawn from
// one region of a texture: four corners kept whole, and four edges and a middle that stretch or
// repeat to fill a rectangle of any size, the way dialog boxes, inventory panels and speech
// bubbles are drawn. The words are those of CSS border-image (CSS Backgrounds and Borders Level
// 3, section 5), so a reader who knows CSS knows this header. draw_nine_patch()
// (renderer_2d.hpp) draws it, and draw_atlas_nine_patch() (renderer_2d.hpp) draws the same frame
// from one image of a texture atlas (texture_atlas.hpp).
//
// THE NINE PARTS. Four cuts (`slices`, in texels) split the source region into nine parts: four
// corners, four edges and the middle. Four widths (`border_widths`, in world units) split the
// destination rectangle the same way, into nine boxes. Each corner fills its box. The top and
// bottom edges are as tall as their rows and the left and right edges as wide as their columns.
// Along their length, the top and bottom edges follow repeat_horizontal, the left and right
// edges follow repeat_vertical, and the middle follows both (gltfx_nine_patch_repeat, below).
// The middle is drawn only when fill_center is set (gltfx_nine_patch, below). The widths choose
// how large the corners are drawn: a corner 6 texels wide, in a column 12 units wide, is drawn
// at twice its size.
// Proved by: nine_patch_geometry_test (the nine parts of a region whose four cuts all differ:
// the box and the source of each, against values decided in the test, nine counted).
// Proved by: draw2d_texture_parity_test (NP1: the nine parts of a texture whose four cuts all
// differ, read on the real context: the eight outer parts and the two stripes of the middle).
//
// THE LENGTH OF A TILE. Along its length, an edge repeats a tile: the edge itself, scaled by the
// factor its thickness got, the width of its row or column divided by its cut. A top edge 16
// texels long and 4 thick, in a row 8 units tall, has tiles 32 units long. The middle takes its
// horizontal factor from the top edge, or from the bottom edge when the top one has none (its
// cut or its width is zero), or 1 world unit per texel when neither has one; and its vertical
// factor from the left edge, then the right edge, then 1 world unit per texel.
// Proved by: nine_patch_tiles_test (the tile of each edge and of the middle, with each step of
// the middle's fallback taken in turn).
//
// WHEN THE CUTS OR THE WIDTHS DO NOT FIT. A cut larger than the region counts as the region's
// size on its axis. When the left and right cuts together reach the region's width, the top and
// bottom edges and the middle draw nothing; when the top and bottom cuts reach its height, the
// left and right edges and the middle draw nothing. When the widths do not fit the rectangle,
// all four are multiplied by one factor, f = min(rect width / (left + right), rect height /
// (top + bottom)), whenever f is less than 1; a pair of widths that adds up to zero sets no
// limit. The frame shrinks with its shape kept, and no two boxes overlap. A part whose source or
// whose box has no width or no height draws nothing, so zero top and bottom cuts and widths make
// a frame of three parts: a left cap, a right cap and, with fill_center set, the middle between
// them.
// Proved by: nine_patch_geometry_test (a cut past the region; cuts that meet, on each axis;
// widths reduced by f on each axis and on both; the frame of three parts, lying and standing).
// Proved by: draw2d_texture_parity_test (NP2: the frame of three parts, lying and standing; NP4:
// the corners of a box smaller than them, shrunk by f = 0.5).
//
// NO CRACK BETWEEN PARTS. The edges between neighboring parts, and between neighboring tiles
// of a part, are computed once and shared, so no crack and no overlap opens between them at any
// position, size or transform. The gaps of `space` are the only room left between tiles.
// Proved by: nine_patch_geometry_test (neighboring edges equal bit for bit, at a position and
// a size of fractions of a unit).
// Proved by: nine_patch_tiles_test (nine_patch_tiles_c10_calibrated_junctions: on a rounded and
// a repeat axis, neighboring tile edges equal bit for bit, and the ends are the box).
// Proved by: draw2d_texture_parity_test (NP5: a fractional rectangle of nine parts, every pixel
// wholly inside it painted; no crack).
//
// THE BATCH TRANSFORM moves the finished frame. The parts are laid out in world units first; the
// transform of the batch (begin_batch(), renderer_2d.hpp) then moves, turns or scales every
// vertex, the corners included, as it does for fill_rect().
// Proved by: renderer_2d_impl_test (each vertex of a frame under a turning transform is the
// transform of its world position).
//
// MIRRORING (`region.mirror`). The frame is drawn as it would be without the mirror, then
// reflected inside the rectangle. The cuts and the widths keep describing the region as it is
// stored: with flip_left_right, the left cut and the left width end up on the right.
// Proved by: renderer_2d_impl_test (for each mirror, the vertices of the frame without it,
// reflected).
// Proved by: draw2d_texture_parity_test (NP6: the nine parts under each of the four mirrors, 36
// counted, the middle by its two stripes).
//
// SAMPLING AT THE CUTS. Along an axis whose mode is `repeat`, `rounded` or `space`, the parts
// that follow that mode (the top and bottom edges and the middle for repeat_horizontal, the left
// and right edges and the middle for repeat_vertical) read every tile as if the part were a
// texture of its own with held edges: along that axis, each sample stays at least half a texel
// inside the part (at its middle, when the part is less than one texel long). A tile never
// blends its end texels with anything outside its part, neither the corner beside it nor the
// tile next to it. Everywhere else (the corners, the edges across their thickness, and every
// part along a `stretch` axis), the frame reads the source as one image: near a cut, a sample
// may read the texels on the other side, as draw_texture() would if the region were never cut,
// so a stretched edge flows into its corner. At the outer edges of the region, the frame reads
// what draw_texture() reads at the edges of its region. All of this holds at the full-size level
// of the texture, the one read when the frame is drawn at its size or larger, or smaller without
// reduced levels (texture_2d_desc.hpp). Drawn smaller with reduced levels, a reduced texel can
// already mix the two sides of a cut, and a faint line can show there.
// Proved by: renderer_2d_impl_test (the limits each tile sends to the card: its part, less half
// a texel at each end, along a tiled axis, and the whole texture along a stretch axis).
// Proved by: draw2d_texture_parity_test (NP7: the pixels on each side of an inner tile boundary of
// a linear, magnified edge have the colour of their own tile; NP9: pixel_art at 2.5).
//
// A VALUE OUTSIDE AN ENUMERATION (a consumer's static_cast) refuses the whole call, counted as
// `unknown_option` in the frame report (draw_nine_patch(), renderer_2d.hpp). It never falls
// back to a default silently.
// Proved by: nine_patch_check_test (the mirror and each repeat mode, one past their last value).

namespace glintfx {

// How a part fills its box along one axis (CSS border-image-repeat). Append-only: a value is
// never renumbered and never reused.
// Proved by: nine_patch_tiles_test (each mode on each axis, with no room left over, with part of
// a tile left over and in a box shorter than one tile, against the rules of CSS Backgrounds 3,
// section 5.6, quoted in the test).
enum class gltfx_nine_patch_repeat : std::uint8_t {
    // One tile, scaled to the length of the box.
    stretch = 0,
    // Tiles at their own length, one of them centered in the box; the tiles at the two ends are
    // cut short where the box ends, never squeezed.
    repeat = 1,
    // Tiles scaled so that a whole number of them fill the box: the length of the box divided by
    // the length of a tile, rounded to the nearest whole number (a half rounds up) and never less
    // than 1, gives the number of tiles. CSS calls this mode `round`; that name is a macro of the
    // C library (<tgmath.h>), so here it is `rounded`. It does not round any corner.
    rounded = 2,
    // As many whole tiles as fit, at their own length; what is left over is shared equally by
    // the gaps before, between and after them, which stay empty. A box shorter than one tile
    // stays empty.
    space = 3,
};

// The four cuts, in texels, each one a distance inward from its own edge of the source region
// (CSS border-image-slice, in the order CSS writes them). A cut may fall between two texels.
struct gltfx_nine_patch_slices {
    double top = 0.0;
    double right = 0.0;
    double bottom = 0.0;
    double left = 0.0;
};

// The four widths of the frame in the destination rectangle, in world units, each one a distance
// inward from its own edge (CSS border-image-width, in the same order).
struct gltfx_nine_patch_border_widths {
    double top = 0.0;
    double right = 0.0;
    double bottom = 0.0;
    double left = 0.0;
};

// How the region is cut and laid out. Left at its defaults (no cut, no width, both modes
// stretch, no middle), a frame is drawn and covers no pixel: with no cut and no width, the
// middle is the whole frame, and it is not drawn. With fill_center set and the rest left at its
// defaults, a frame paints the pixels draw_texture() paints with the same texture, region,
// tint, rectangle and layer, for a region that has a width and a height, at the full-size level
// of the texture (SAMPLING AT THE CUTS).
// Proved by: renderer_2d_impl_test (a frame left at its defaults, counted once as drawn and
// sending nothing; with fill_center set, checked over a fake GL against draw_texture()).
// Proved by: draw2d_texture_parity_test (NP10: a frame at its defaults paints the pixels of
// draw_texture(), byte for byte).
struct gltfx_nine_patch {
    gltfx_nine_patch_slices slices{};
    gltfx_nine_patch_border_widths border_widths{};
    gltfx_nine_patch_repeat repeat_horizontal = gltfx_nine_patch_repeat::stretch;
    gltfx_nine_patch_repeat repeat_vertical = gltfx_nine_patch_repeat::stretch;
    // Whether the middle is drawn (the `fill` keyword of CSS border-image-slice). Not drawn by
    // default, as in CSS, where only `fill` draws it.
    bool fill_center = false;
};

// What draw_nine_patch() (renderer_2d.hpp) paints with, grouped (D-W8-354): the region of the
// texture with its mirror, the frame, and the tint, which multiplies the frame as
// texture_region.hpp says. The tint you do not choose is opaque white (D-W8-464).
// A trivially copyable value of 128 bytes.
// Proved by: nine_patch_layout_test (the size, the offset of each member, trivial copy and
// standard layout).
struct gltfx_nine_patch_paint {
    gltfx_texture_region region{};
    gltfx_nine_patch patch{};
    gltfx_rgba tint{1.0F, 1.0F, 1.0F, 1.0F};
};

} // namespace glintfx
