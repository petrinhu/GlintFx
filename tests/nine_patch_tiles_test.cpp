// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <initializer_list>

#include <glintfx/core/rect.hpp>
#include <glintfx/draw2d/nine_patch.hpp>

#include "draw2d/nine_patch_geometry.hpp"
#include "draw2d/nine_patch_tiles.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// nine_patch_tiles_test.cpp - N3 of the nine-patch frame (R2D-NINEPATCH,
// docs/auditoria-api-nine-patch.md, P-03 and P-15). The tile of one axis for
// the four modes, and the tile count of the frame. The oracle of every cell is
// the text of nine_patch.hpp (THE LENGTH OF A TILE, NO CRACK BETWEEN PARTS and
// the comment of each mode) and the CSS Backgrounds 3 rules it follows:
//   CSS 5.6 step 3: "If the first keyword is repeat, the top, middle, and bottom
//     images are centered horizontally in their respective regions."
//   CSS 5.6 step 4: "In the case of space, any partial tiles are discarded and
//     the extra space distributed before, after, and between the tiles."
//   CSS 5.6 step 2 (round): "the rounded width X' = W / round(W / X) where
//     round() is a function that returns the nearest natural number (integer
//     greater than zero)."
// The rounding of a half and the minimum of one tile are the approved text
// (rounded: "a half rounds up"; "never less than 1"), not the CSS wording.
//
// Each cell is a literal written from the rule above, next to the arithmetic
// in a comment. Where a rounding enters (the calibrated cells) the oracle is a
// relation of the text: the junctions are shared bit for bit, the first and the
// last edge are the box, bit for bit, and no tile is inverted.
//
// The enumeration is the closed set of four modes times three leftovers times
// two axes. The modes and the leftovers are walked by arrays, and the
// expected values by switches with no default, so a new mode is an error.

namespace {

using glintfx::gltfx_nine_patch;
using glintfx::gltfx_nine_patch_repeat;
using glintfx::gltfx_rect_texel;
using glintfx::gltfx_rect_world;
using glintfx::gltfx_vec2_texel;
using glintfx::gltfx_vec2_world;
using glintfx::draw2d::nine_patch_axis;
using glintfx::draw2d::nine_patch_axis_tile;
using glintfx::draw2d::nine_patch_axis_tile_count;
using glintfx::draw2d::nine_patch_frame_tile_count;
using glintfx::draw2d::nine_patch_part;
using glintfx::draw2d::nine_patch_part_tiles;
using glintfx::draw2d::nine_patch_piece;
using glintfx::draw2d::nine_patch_tile;
using glintfx::draw2d::nine_patch_tile_lengths;
using glintfx::draw2d::split_nine_patch;

using repeat_mode = gltfx_nine_patch_repeat;
using parts_array = std::array<nine_patch_piece, 9>;

constexpr std::array<repeat_mode, 4> k_modes = {
    repeat_mode::stretch,
    repeat_mode::repeat,
    repeat_mode::rounded,
    repeat_mode::space,
};

// The three leftovers of the table: none, a partial tile, a box shorter than one tile.
enum class leftover : std::uint8_t { zero, partial, shorter };

constexpr std::array<leftover, 3> k_leftovers = {leftover::zero, leftover::partial,
                                                 leftover::shorter};

static_assert(k_modes.size() * k_leftovers.size() * 2 == 24, "the enumeration is 4 x 3 x 2");

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic error "-Wswitch"
#elif defined(_MSC_VER)
#pragma warning(error : 4062)
#endif

constexpr std::size_t idx(nine_patch_part part) { return static_cast<std::size_t>(part); }

std::uint64_t bits(double value) { return std::bit_cast<std::uint64_t>(value); }

constexpr nine_patch_tile tile(double dmin, double dmax, double smin, double smax) {
    return nine_patch_tile{dmin, dmax, smin, smax};
}

// The axis of the enumeration: the box starts at 0, the source runs 0 to 8
// texels and a tile is 4 world units long (0.5 unit per texel).
nine_patch_axis make_axis(double dest_min, double dest_max, repeat_mode mode) {
    nine_patch_axis axis;
    axis.dest_min = dest_min;
    axis.dest_max = dest_max;
    axis.src_min = 0.0;
    axis.src_max = 8.0;
    axis.tile_length = 4.0;
    axis.mode = mode;
    return axis;
}

// The box length of each leftover. The rounded partial is 9, not 11: 9 / 4 =
// 2.25 rounds to 2, and it is the row of the table that fixes it.
double box_length(repeat_mode mode, leftover left) {
    switch (left) {
    case leftover::zero:
        return 12.0;
    case leftover::partial:
        return mode == repeat_mode::rounded ? 9.0 : 11.0;
    case leftover::shorter:
        return 1.5;
    }
    return 0.0;
}

struct expected_axis {
    std::uint64_t count = 0;
    std::array<nine_patch_tile, 3> tiles{};
};

expected_axis make_expected(std::uint64_t count, std::initializer_list<nine_patch_tile> tiles) {
    expected_axis want;
    want.count = count;
    std::size_t i = 0;
    for (const nine_patch_tile &one : tiles) {
        want.tiles[i] = one;
        ++i;
    }
    return want;
}

// CSS 5.6 step 2 read through the approved text: the length over the tile,
// rounded to the nearest whole number, a half rounds up, never less than 1.
expected_axis expected_rounded(leftover left) {
    switch (left) {
    case leftover::zero: // 12 / 4 = 3 tiles, [0,4] [4,8] [8,12]
        return make_expected(3, {tile(0, 4, 0, 8), tile(4, 8, 0, 8), tile(8, 12, 0, 8)});
    case leftover::partial: // 9 / 4 = 2.25 rounds to 2: two tiles of 4.5
        return make_expected(2, {tile(0, 4.5, 0, 8), tile(4.5, 9, 0, 8)});
    case leftover::shorter: // 1.5 / 4 = 0.375 rounds to 0, never less than 1
        return make_expected(1, {tile(0, 1.5, 0, 8)});
    }
    return {};
}

// CSS 5.6 step 3: the first tile is centred. Tiles at their own length; the
// ends are cut where the box ends, and the cut takes its source from the
// tile, scaled by 0.5 (never squeezed).
expected_axis expected_repeat(leftover left) {
    switch (left) {
    case leftover::zero: // 12: three whole tiles, the middle one centred on [4, 8]
        return make_expected(3, {tile(0, 4, 0, 8), tile(4, 8, 0, 8), tile(8, 12, 0, 8)});
    case leftover::partial: // 11: first tile starts at -0.5 and is cut to [0, 3.5]
        return make_expected(3, {tile(0, 3.5, 1, 8), tile(3.5, 7.5, 0, 8), tile(7.5, 11, 0, 7)});
    case leftover::shorter: // 1.5 < 4: one tile, centred, cut to [0, 1.5] from source 2.5
        return make_expected(1, {tile(0, 1.5, 2.5, 5.5)});
    }
    return {};
}

// CSS 5.6 step 4: whole tiles, the leftover shared by the gaps, no partial tile.
expected_axis expected_space(leftover left) {
    switch (left) {
    case leftover::zero: // 12 / 4 = 3, gap 0
        return make_expected(3, {tile(0, 4, 0, 8), tile(4, 8, 0, 8), tile(8, 12, 0, 8)});
    case leftover::partial: // 11 / 4 = 2, leftover 3 shared by 3 gaps: 1 each
        return make_expected(2, {tile(1, 5, 0, 8), tile(6, 10, 0, 8)});
    case leftover::shorter: // 1.5 < 4: the box stays empty
        return make_expected(0, {});
    }
    return {};
}

// The stretched mode: one tile over the whole box.
expected_axis expected_stretch(leftover left) {
    switch (left) {
    case leftover::zero: // 12
        return make_expected(1, {tile(0, 12, 0, 8)});
    case leftover::partial: // 11
        return make_expected(1, {tile(0, 11, 0, 8)});
    case leftover::shorter: // 1.5
        return make_expected(1, {tile(0, 1.5, 0, 8)});
    }
    return {};
}

expected_axis expected_for(repeat_mode mode, leftover left) {
    switch (mode) {
    case repeat_mode::stretch:
        return expected_stretch(left);
    case repeat_mode::repeat:
        return expected_repeat(left);
    case repeat_mode::rounded:
        return expected_rounded(left);
    case repeat_mode::space:
        return expected_space(left);
    }
    return {};
}

// Every cell of one mode: the three leftovers on both axes. Returns how many
// cells it ran. The repeat tiles are also checked for the constant scale of
// R-2: the destination length is 0.5 times the source length, in every tile.
std::size_t check_mode(repeat_mode mode) {
    std::size_t cells = 0;
    for (const leftover left : k_leftovers) {
        for (std::size_t axis_index = 0; axis_index < 2; ++axis_index) {
            const nine_patch_axis axis = make_axis(0.0, box_length(mode, left), mode);
            const expected_axis want = expected_for(mode, left);
            GLINTFX_CHECK_EQ(nine_patch_axis_tile_count(axis), want.count);
            for (std::uint64_t k = 0; k < want.count; ++k) {
                const nine_patch_tile got = nine_patch_axis_tile(axis, k);
                const nine_patch_tile &exp = want.tiles[k];
                GLINTFX_CHECK_EQ(got.dest_min, exp.dest_min);
                GLINTFX_CHECK_EQ(got.dest_max, exp.dest_max);
                GLINTFX_CHECK_EQ(got.src_min, exp.src_min);
                GLINTFX_CHECK_EQ(got.src_max, exp.src_max);
                if (mode == repeat_mode::repeat) {
                    GLINTFX_CHECK_EQ(got.dest_max - got.dest_min,
                                     0.5 * (got.src_max - got.src_min));
                }
            }
            ++cells;
        }
    }
    return cells;
}

// The relations of the approved text, never the numbers: the first edge is the
// box minimum and the last is the maximum, bit for bit; each junction is the
// same value on both sides, bit for bit; and no tile is inverted.
void check_junctions(const nine_patch_axis &axis, std::uint64_t count) {
    if (count == 0) {
        return;
    }
    GLINTFX_CHECK_EQ(bits(nine_patch_axis_tile(axis, 0).dest_min), bits(axis.dest_min));
    GLINTFX_CHECK_EQ(bits(nine_patch_axis_tile(axis, count - 1).dest_max), bits(axis.dest_max));
    for (std::uint64_t k = 0; k < count; ++k) {
        const nine_patch_tile here = nine_patch_axis_tile(axis, k);
        GLINTFX_CHECK(here.dest_min <= here.dest_max);
        if (k + 1 < count) {
            const nine_patch_tile next = nine_patch_axis_tile(axis, k + 1);
            GLINTFX_CHECK_EQ(bits(here.dest_max), bits(next.dest_min));
            GLINTFX_CHECK(here.dest_max <= next.dest_max);
        }
    }
}

// C1: stretch, three leftovers, two axes. One tile over the whole box.
void cell_stretch() { GLINTFX_CHECK_EQ(check_mode(repeat_mode::stretch), std::size_t{6}); }

// C2: repeat centred, with the even case of I-1 (box 8 holds two whole tiles
// and the middle one is centred: three tiles, the ends cut).
void cell_repeat_centered() {
    GLINTFX_CHECK_EQ(check_mode(repeat_mode::repeat), std::size_t{6});
    const nine_patch_axis even = make_axis(0.0, 8.0, repeat_mode::repeat);
    GLINTFX_CHECK_EQ(nine_patch_axis_tile_count(even), std::uint64_t{3});
    const nine_patch_tile first = nine_patch_axis_tile(even, 0);
    GLINTFX_CHECK_EQ(first.dest_min, 0.0);
    GLINTFX_CHECK_EQ(first.dest_max, 2.0);
    GLINTFX_CHECK_EQ(first.src_min, 4.0);
    GLINTFX_CHECK_EQ(first.src_max, 8.0);
    const nine_patch_tile last = nine_patch_axis_tile(even, 2);
    GLINTFX_CHECK_EQ(last.dest_min, 6.0);
    GLINTFX_CHECK_EQ(last.dest_max, 8.0);
    GLINTFX_CHECK_EQ(last.src_min, 0.0);
    GLINTFX_CHECK_EQ(last.src_max, 4.0);
}

// C3: the cut takes its source from the tile and never deforms it. The scale of
// check_mode covers every tile of the repeat cells; this cell pins the partial
// one by hand: dest [0, 3.5] from source [1, 8], a constant 0.5 unit per texel.
void cell_repeat_never_squeezed() {
    const nine_patch_axis partial = make_axis(0.0, 11.0, repeat_mode::repeat);
    const nine_patch_tile first = nine_patch_axis_tile(partial, 0);
    GLINTFX_CHECK_EQ(first.dest_max - first.dest_min, 3.5);
    GLINTFX_CHECK_EQ(first.src_max - first.src_min, 7.0);
    GLINTFX_CHECK_EQ(first.dest_max - first.dest_min, 0.5 * (first.src_max - first.src_min));
}

// C4: rounded, the nearest whole number of tiles, cells of the table plus the
// half of the even case in C5.
void cell_rounded_nearest() { GLINTFX_CHECK_EQ(check_mode(repeat_mode::rounded), std::size_t{6}); }

// C5: a half rounds up. 10 / 4 = 2.5 gives 3 tiles, not 2. The length of each
// tile is 10 / 3, which is not exact, so the oracle is the count and the
// relations.
void cell_rounded_half_up() {
    const nine_patch_axis half = make_axis(0.0, 10.0, repeat_mode::rounded);
    GLINTFX_CHECK_EQ(nine_patch_axis_tile_count(half), std::uint64_t{3});
    check_junctions(half, 3);
}

// C6: rounded never gives less than one tile: 1.5 / 4 = 0.375 rounds to 0, and
// the minimum of 1 keeps the box drawn.
void cell_rounded_minimum_one() {
    const nine_patch_axis shorter = make_axis(0.0, 1.5, repeat_mode::rounded);
    GLINTFX_CHECK_EQ(nine_patch_axis_tile_count(shorter), std::uint64_t{1});
    const nine_patch_tile only = nine_patch_axis_tile(shorter, 0);
    GLINTFX_CHECK_EQ(only.dest_min, 0.0);
    GLINTFX_CHECK_EQ(only.dest_max, 1.5);
}

// C7: space has no partial tile: 11 / 4 gives two whole tiles, not three.
void cell_space_no_partial() {
    GLINTFX_CHECK_EQ(check_mode(repeat_mode::space), std::size_t{6});
    GLINTFX_CHECK_EQ(nine_patch_axis_tile_count(make_axis(0.0, 11.0, repeat_mode::space)),
                     std::uint64_t{2});
}

// C8: the leftover is shared before, between and after the tiles: the gap is 1
// on each side of the two tiles of 4 in a box of 11.
void cell_space_gaps() {
    const nine_patch_axis partial = make_axis(0.0, 11.0, repeat_mode::space);
    const nine_patch_tile first = nine_patch_axis_tile(partial, 0);
    const nine_patch_tile second = nine_patch_axis_tile(partial, 1);
    GLINTFX_CHECK_EQ(first.dest_min, 1.0);
    GLINTFX_CHECK_EQ(first.dest_max, 5.0);
    GLINTFX_CHECK_EQ(second.dest_min, 6.0);
    GLINTFX_CHECK_EQ(second.dest_max, 10.0);
}

// C9: a box shorter than one tile stays empty: no tile, not even a drawn one.
void cell_space_shorter_empty() {
    GLINTFX_CHECK_EQ(nine_patch_axis_tile_count(make_axis(0.0, 1.5, repeat_mode::space)),
                     std::uint64_t{0});
    // Control: the same axis with room for three tiles gives three, so an axis
    // that always returns zero cannot pass the empty case by accident.
    GLINTFX_CHECK_EQ(nine_patch_axis_tile_count(make_axis(0.0, 12.0, repeat_mode::space)),
                     std::uint64_t{3});
}

// The shared-edge calibration of C10, with the values of the order. The rounded
// box is 0.1 to 13.0 (12 tiles). The naive end 0.1 + 12 * (L / 12) is not 13.0,
// so the calibration bites: the case proves it before it relies on it.
void cell_calibrated_junctions() {
    nine_patch_axis rounded = make_axis(0.1, 13.0, repeat_mode::rounded);
    rounded.tile_length = 1.1;
    GLINTFX_CHECK_EQ(nine_patch_axis_tile_count(rounded), std::uint64_t{12});
    check_junctions(rounded, 12);
    const double length = 13.0 - 0.1;
    GLINTFX_CHECK(0.1 + 12.0 * (length / 12.0) != 13.0);

    // The repeat box is 0.1 to 0.1 + 10.3, 11 tiles of 1.1. The naive junction
    // start + k * X + X differs from start + (k + 1) * X in at least one place.
    const double repeat_end = 0.1 + 10.3;
    nine_patch_axis repeat = make_axis(0.1, repeat_end, repeat_mode::repeat);
    repeat.tile_length = 1.1;
    GLINTFX_CHECK_EQ(nine_patch_axis_tile_count(repeat), std::uint64_t{11});
    check_junctions(repeat, 11);
    const double span = repeat_end - 0.1;
    const double centre = 0.1 + span / 2.0;
    const double start = centre - 1.1 / 2.0 - 5.0 * 1.1;
    bool bites = false;
    for (int k = 0; k < 10; ++k) {
        bites = bites || (start + k * 1.1) + 1.1 != start + (k + 1) * 1.1;
    }
    GLINTFX_CHECK(bites);
}

// Source region 20 x 24 at the origin; the rectangle 64 x 48 at the origin.
gltfx_rect_texel c11_source() {
    return gltfx_rect_texel{gltfx_vec2_texel{0.0, 0.0}, gltfx_vec2_texel{20.0, 24.0}};
}

gltfx_rect_world c11_dest() {
    return gltfx_rect_world{gltfx_vec2_world{0.0, 0.0}, gltfx_vec2_world{64.0, 48.0}};
}

struct sides {
    double top;
    double right;
    double bottom;
    double left;
};

gltfx_nine_patch make_patch(const sides &cuts, const sides &widths, repeat_mode horizontal,
                            repeat_mode vertical) {
    gltfx_nine_patch patch{};
    patch.slices.top = cuts.top;
    patch.slices.right = cuts.right;
    patch.slices.bottom = cuts.bottom;
    patch.slices.left = cuts.left;
    patch.border_widths.top = widths.top;
    patch.border_widths.right = widths.right;
    patch.border_widths.bottom = widths.bottom;
    patch.border_widths.left = widths.left;
    patch.repeat_horizontal = horizontal;
    patch.repeat_vertical = vertical;
    patch.fill_center = true;
    return patch;
}

// The tile lengths of the frame of C11, from the pieces of the N2 split.
std::array<nine_patch_part_tiles, 9> c11_lengths(const sides &cuts, const sides &widths) {
    const gltfx_nine_patch patch =
        make_patch(cuts, widths, repeat_mode::repeat, repeat_mode::repeat);
    const parts_array parts = split_nine_patch(c11_source(), patch, c11_dest());
    return nine_patch_tile_lengths(parts);
}

// C11: the length of each edge and of the middle, with each degree of the
// staircase. Factors: top 2, right 4, bottom 3, left 0.5 (width over cut).
void cell_tile_lengths() {
    const sides base_cuts{1.0, 2.0, 3.0, 4.0};
    const sides base_widths{2.0, 8.0, 9.0, 2.0};
    const auto base = c11_lengths(base_cuts, base_widths);
    GLINTFX_CHECK_EQ(base[idx(nine_patch_part::top)].x, 28.0);    // 14 x 2
    GLINTFX_CHECK_EQ(base[idx(nine_patch_part::bottom)].x, 42.0); // 14 x 3
    GLINTFX_CHECK_EQ(base[idx(nine_patch_part::left)].y, 10.0);   // 20 x 0.5
    GLINTFX_CHECK_EQ(base[idx(nine_patch_part::right)].y, 80.0);  // 20 x 4
    GLINTFX_CHECK_EQ(base[idx(nine_patch_part::middle)].x, 28.0); // 14 x 2 (top)
    GLINTFX_CHECK_EQ(base[idx(nine_patch_part::middle)].y, 10.0); // 20 x 0.5 (left)

    // (a) top cut 0: the top has no factor, the middle takes the bottom's 3.
    const auto no_top = c11_lengths({0.0, 2.0, 3.0, 4.0}, base_widths);
    GLINTFX_CHECK_EQ(no_top[idx(nine_patch_part::middle)].x, 42.0);
    // (b) top width 0 with cut 1: the top has no factor, the bottom's 3 again.
    const auto zero_top = c11_lengths(base_cuts, {0.0, 8.0, 9.0, 2.0});
    GLINTFX_CHECK_EQ(zero_top[idx(nine_patch_part::middle)].x, 42.0);
    // (c) top and bottom without factor: one unit per texel, 14 x 1.
    const auto neither = c11_lengths({0.0, 2.0, 0.0, 4.0}, base_widths);
    GLINTFX_CHECK_EQ(neither[idx(nine_patch_part::middle)].x, 14.0);
    // (d) left cut 0: the middle's vertical factor comes from the right, 20 x 4.
    const auto no_left = c11_lengths({1.0, 2.0, 3.0, 0.0}, base_widths);
    GLINTFX_CHECK_EQ(no_left[idx(nine_patch_part::middle)].y, 80.0);
    // (e) left width 0: the same, from the right, 20 x 4.
    const auto zero_left = c11_lengths(base_cuts, {2.0, 8.0, 9.0, 0.0});
    GLINTFX_CHECK_EQ(zero_left[idx(nine_patch_part::middle)].y, 80.0);
    // (f) left and right without factor: one unit per texel, 20 x 1.
    const auto both_sides = c11_lengths({1.0, 0.0, 3.0, 0.0}, base_widths);
    GLINTFX_CHECK_EQ(both_sides[idx(nine_patch_part::middle)].y, 20.0);
}

// C12: each part follows the mode of its axis, and the frame counts its tiles.
// Cuts 1 / 2 / 3 / 4, widths 2 / 4 / 6 / 8, rectangle 64 x 48, repeat across and
// stretch down: the top, middle and bottom have 3 tiles each (box 52, tile 28),
// the sides and the four corners one each, so 3 + 3 + 3 + 1 + 1 + 4 = 15. Without
// fill_center the middle draws nothing: 12.
void cell_frame_count() {
    const gltfx_rect_texel source{gltfx_vec2_texel{8.0, 16.0}, gltfx_vec2_texel{20.0, 24.0}};
    const gltfx_rect_world dest{gltfx_vec2_world{100.0, 200.0}, gltfx_vec2_world{64.0, 48.0}};
    gltfx_nine_patch patch = make_patch({1.0, 2.0, 3.0, 4.0}, {2.0, 4.0, 6.0, 8.0},
                                        repeat_mode::repeat, repeat_mode::stretch);
    const parts_array parts = split_nine_patch(source, patch, dest);
    GLINTFX_CHECK_EQ(nine_patch_frame_tile_count(parts, patch), std::uint64_t{15});
    patch.fill_center = false;
    const parts_array no_center = split_nine_patch(source, patch, dest);
    GLINTFX_CHECK_EQ(nine_patch_frame_tile_count(no_center, patch), std::uint64_t{12});
}

// C13: the count saturates at 65537 (one more than the cap that N4 refuses),
// and a conversion never overflows. The cases are in the order's table; the
// last two are a frame of 300 x 300 tiles and a product that stays below the
// cap, so the saturation is shown to be exact at both sides.
void cell_saturation() {
    GLINTFX_CHECK_EQ(nine_patch_axis_tile_count(make_axis(0.0, 65536.0 * 4.0, repeat_mode::space)),
                     std::uint64_t{65536});
    GLINTFX_CHECK_EQ(nine_patch_axis_tile_count(make_axis(0.0, 65537.0 * 4.0, repeat_mode::space)),
                     std::uint64_t{65537});
    nine_patch_axis tiny = make_axis(0.0, 10.0, repeat_mode::space);
    tiny.tile_length = 1e-300;
    GLINTFX_CHECK_EQ(nine_patch_axis_tile_count(tiny), std::uint64_t{65537});
    nine_patch_axis subnormal = make_axis(0.0, 10.0, repeat_mode::rounded);
    subnormal.tile_length = 5e-324;
    GLINTFX_CHECK_EQ(nine_patch_axis_tile_count(subnormal), std::uint64_t{65537});

    parts_array parts{};
    nine_patch_piece &middle = parts[idx(nine_patch_part::middle)];
    middle.dest_x_min = 0.0;
    middle.dest_x_max = 300.0;
    middle.dest_y_min = 0.0;
    middle.dest_y_max = 300.0;
    middle.src_u_min = 0.0;
    middle.src_u_max = 1.0;
    middle.src_v_min = 0.0;
    middle.src_v_max = 1.0;
    middle.draws = true;
    gltfx_nine_patch patch{};
    patch.repeat_horizontal = repeat_mode::space;
    patch.repeat_vertical = repeat_mode::space;
    patch.fill_center = true;
    GLINTFX_CHECK_EQ(nine_patch_frame_tile_count(parts, patch), std::uint64_t{65537});

    middle.dest_x_max = 255.0;
    middle.dest_y_max = 256.0;
    GLINTFX_CHECK_EQ(nine_patch_frame_tile_count(parts, patch), std::uint64_t{65280});
}

// The enumeration as one closed walk: four modes times three leftovers times
// two axes, which is 24 cells. The count is checked against the constant, so a
// cell that is skipped is a failure, not a silent pass.
void cell_enumeration_total() {
    std::size_t cells = 0;
    for (const repeat_mode mode : k_modes) {
        cells += check_mode(mode);
    }
    GLINTFX_CHECK_EQ(cells, std::size_t{24});
}

} // namespace

GLINTFX_TEST(nine_patch_tiles_c1_stretch) { cell_stretch(); }
GLINTFX_TEST(nine_patch_tiles_c2_repeat_centered) { cell_repeat_centered(); }
GLINTFX_TEST(nine_patch_tiles_c3_repeat_never_squeezed) { cell_repeat_never_squeezed(); }
GLINTFX_TEST(nine_patch_tiles_c4_rounded_nearest) { cell_rounded_nearest(); }
GLINTFX_TEST(nine_patch_tiles_c5_rounded_half_up) { cell_rounded_half_up(); }
GLINTFX_TEST(nine_patch_tiles_c6_rounded_minimum_one) { cell_rounded_minimum_one(); }
GLINTFX_TEST(nine_patch_tiles_c7_space_no_partial) { cell_space_no_partial(); }
GLINTFX_TEST(nine_patch_tiles_c8_space_gaps) { cell_space_gaps(); }
GLINTFX_TEST(nine_patch_tiles_c9_space_shorter_empty) { cell_space_shorter_empty(); }
GLINTFX_TEST(nine_patch_tiles_c10_calibrated_junctions) { cell_calibrated_junctions(); }
GLINTFX_TEST(nine_patch_tiles_c11_tile_lengths) { cell_tile_lengths(); }
GLINTFX_TEST(nine_patch_tiles_c12_frame_count) { cell_frame_count(); }
GLINTFX_TEST(nine_patch_tiles_c13_saturation) { cell_saturation(); }
GLINTFX_TEST(nine_patch_tiles_enumeration_24) { cell_enumeration_total(); }
