// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <tuple>
#include <type_traits>

#include <glintfx/core/rect.hpp>
#include <glintfx/draw2d/nine_patch.hpp>

#include "draw2d/nine_patch_geometry.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// nine_patch_geometry_test.cpp - N2 of the nine-patch frame (R2D-NINEPATCH,
// docs/auditoria-api- nine-patch.md, section 7: P-01, P-04 and P-06;
// GODS_LAWS.md GL-20, GL-17, GL-27). The pure geometry of the nine parts: the
// shared edges, the cut past the region, cuts that meet, the scale of the
// widths that do not fit, the zero-width parts and the frame of three. Every
// expected value is a literal written from the text of the header, next to the
// arithmetic in a comment. Where rounding enters (cells 9 and 10) the oracle is
// a relation taken from the approved text, never a number copied from the
// output.
//
// The cells are declared in one enum and dispatched by a switch with no
// default: a cell declared without a body does not compile. The switch over the
// parts has no default either, so a new part is an error, not a silent zero.

namespace {

using glintfx::gltfx_nine_patch;
using glintfx::gltfx_rect_texel;
using glintfx::gltfx_rect_world;
using glintfx::gltfx_vec2_texel;
using glintfx::gltfx_vec2_world;
using glintfx::draw2d::nine_patch_part;
using glintfx::draw2d::nine_patch_piece;
using glintfx::draw2d::split_nine_patch;

using parts_array = std::array<nine_patch_piece, 9>;

// The parts in the order of the enumeration: top_left, top, top_right, left,
// middle, right, bottom_left, bottom, bottom_right.
constexpr std::array<nine_patch_part, 9> k_all_parts = {
    nine_patch_part::top_left,    nine_patch_part::top,    nine_patch_part::top_right,
    nine_patch_part::left,        nine_patch_part::middle, nine_patch_part::right,
    nine_patch_part::bottom_left, nine_patch_part::bottom, nine_patch_part::bottom_right,
};

// The contract is checked where it is written, at compile time: the result is
// an array of nine parts, and the function never throws and never allocates
// (R3).
static_assert(std::tuple_size_v<parts_array> == 9, "the nine parts are an array of nine");
static_assert(std::is_same_v<decltype(split_nine_patch(gltfx_rect_texel{}, gltfx_nine_patch{},
                                                       gltfx_rect_world{})),
                             parts_array>,
              "split_nine_patch returns std::array<nine_patch_piece, 9>");
static_assert(noexcept(split_nine_patch(gltfx_rect_texel{}, gltfx_nine_patch{},
                                        gltfx_rect_world{})),
              "split_nine_patch must be noexcept (R3)");

// The fixed data of section 3: region at (8, 16) of size (20, 24); cuts top 1,
// right 2, bottom 3, left 4; rectangle at (100, 200) of size (64, 48); widths
// top 2, right 4, bottom 6, left 8.
gltfx_rect_texel base_source() {
    return gltfx_rect_texel{gltfx_vec2_texel{8.0, 16.0}, gltfx_vec2_texel{20.0, 24.0}};
}

gltfx_rect_world base_dest() {
    return gltfx_rect_world{gltfx_vec2_world{100.0, 200.0}, gltfx_vec2_world{64.0, 48.0}};
}

gltfx_nine_patch base_patch(bool fill_center) {
    gltfx_nine_patch patch{};
    patch.slices = {1.0, 2.0, 3.0, 4.0}; // top, right, bottom, left
    patch.border_widths = {2.0, 4.0, 6.0, 8.0};
    patch.fill_center = fill_center;
    return patch;
}

struct expected_piece {
    double dest_x_min;
    double dest_x_max;
    double dest_y_min;
    double dest_y_max;
    double src_u_min;
    double src_u_max;
    double src_v_min;
    double src_v_max;
    bool draws;
};

// The expected parts of the base case with the middle drawn. Each row is
// written by hand from the arithmetic in its comment: destination columns 100,
// 108, 160, 164 and rows 200, 202, 242, 248; source columns u 8, 12, 26, 28 and
// rows v 16, 17, 37, 40. The nine
// literal rows, one per part, by design.
constexpr expected_piece expected_base(nine_patch_part part) {
    switch (part) {
    case nine_patch_part::top_left: // x 100..108 (8), y 200..202 (2); u 8..12,
                                    // v 16..17
        return {100.0, 108.0, 200.0, 202.0, 8.0, 12.0, 16.0, 17.0, true};
    case nine_patch_part::top: // x 108..160, y 200..202; u 12..26, v 16..17
        return {108.0, 160.0, 200.0, 202.0, 12.0, 26.0, 16.0, 17.0, true};
    case nine_patch_part::top_right: // x 160..164 (4), y 200..202; u 26..28,
                                     // v 16..17
        return {160.0, 164.0, 200.0, 202.0, 26.0, 28.0, 16.0, 17.0, true};
    case nine_patch_part::left: // x 100..108, y 202..242 (48 - 2 - 6); u 8..12,
                                // v 17..37
        return {100.0, 108.0, 202.0, 242.0, 8.0, 12.0, 17.0, 37.0, true};
    case nine_patch_part::middle: // x 108..160, y 202..242; u 12..26, v 17..37
        return {108.0, 160.0, 202.0, 242.0, 12.0, 26.0, 17.0, 37.0, true};
    case nine_patch_part::right: // x 160..164, y 202..242; u 26..28, v 17..37
        return {160.0, 164.0, 202.0, 242.0, 26.0, 28.0, 17.0, 37.0, true};
    case nine_patch_part::bottom_left: // x 100..108, y 242..248 (6); u 8..12,
                                       // v 37..40 (3)
        return {100.0, 108.0, 242.0, 248.0, 8.0, 12.0, 37.0, 40.0, true};
    case nine_patch_part::bottom: // x 108..160, y 242..248; u 12..26, v 37..40
        return {108.0, 160.0, 242.0, 248.0, 12.0, 26.0, 37.0, 40.0, true};
    case nine_patch_part::bottom_right: // x 160..164, y 242..248; u 26..28,
                                        // v 37..40
        return {160.0, 164.0, 242.0, 248.0, 26.0, 28.0, 37.0, 40.0, true};
    }
    return {};
}

// Column and row of each part, from the enumeration. Column 0 is left, row 0 is
// top.
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic error "-Wswitch"
#elif defined(_MSC_VER)
#pragma warning(error : 4062)
#endif

constexpr std::size_t column_of(nine_patch_part part) {
    switch (part) {
    case nine_patch_part::top_left:
    case nine_patch_part::left:
    case nine_patch_part::bottom_left:
        return 0;
    case nine_patch_part::top:
    case nine_patch_part::middle:
    case nine_patch_part::bottom:
        return 1;
    case nine_patch_part::top_right:
    case nine_patch_part::right:
    case nine_patch_part::bottom_right:
        return 2;
    }
    return 0;
}

constexpr std::size_t row_of(nine_patch_part part) {
    switch (part) {
    case nine_patch_part::top_left:
    case nine_patch_part::top:
    case nine_patch_part::top_right:
        return 0;
    case nine_patch_part::left:
    case nine_patch_part::middle:
    case nine_patch_part::right:
        return 1;
    case nine_patch_part::bottom_left:
    case nine_patch_part::bottom:
    case nine_patch_part::bottom_right:
        return 2;
    }
    return 0;
}

constexpr std::size_t index_of(nine_patch_part part) { return static_cast<std::size_t>(part); }

void check_piece(const nine_patch_piece &got, const expected_piece &want) {
    GLINTFX_CHECK_EQ(got.dest_x_min, want.dest_x_min);
    GLINTFX_CHECK_EQ(got.dest_x_max, want.dest_x_max);
    GLINTFX_CHECK_EQ(got.dest_y_min, want.dest_y_min);
    GLINTFX_CHECK_EQ(got.dest_y_max, want.dest_y_max);
    GLINTFX_CHECK_EQ(got.src_u_min, want.src_u_min);
    GLINTFX_CHECK_EQ(got.src_u_max, want.src_u_max);
    GLINTFX_CHECK_EQ(got.src_v_min, want.src_v_min);
    GLINTFX_CHECK_EQ(got.src_v_max, want.src_v_max);
    GLINTFX_CHECK_EQ(got.draws, want.draws);
}

// Each part against its expected value, with the draw flag taken from `draws`
// (indexed by the enumeration order). Returns how many parts were checked: the
// floor is exact (GL-40).
std::size_t check_geometry_with_draws(const parts_array &parts, const std::array<bool, 9> &draws) {
    std::size_t checked = 0;
    for (const nine_patch_part part : k_all_parts) {
        expected_piece want = expected_base(part);
        want.draws = draws[index_of(part)];
        check_piece(parts[index_of(part)], want);
        ++checked;
    }
    return checked;
}

// The draw flags only, for the cells whose boxes are not the base ones: the
// geometry of those cells is checked by the literal values next to each of
// them.
std::size_t check_draws(const parts_array &parts, const std::array<bool, 9> &draws) {
    std::size_t checked = 0;
    for (const nine_patch_part part : k_all_parts) {
        GLINTFX_CHECK_EQ(parts[index_of(part)].draws, draws[index_of(part)]);
        ++checked;
    }
    return checked;
}

// C1: the nine parts of a region whose four cuts all differ, with fill_center
// on.
void cell_nine_parts() {
    const parts_array parts = split_nine_patch(base_source(), base_patch(true), base_dest());
    std::size_t checked = 0;
    for (const nine_patch_part part : k_all_parts) {
        check_piece(parts[index_of(part)], expected_base(part));
        ++checked;
    }
    GLINTFX_CHECK_EQ(checked, std::size_t{9}); // partes conferidas = 9
}

// C2: without fill_center, the middle is not drawn; the eight edges and corners
// are.
void cell_no_center() {
    const parts_array parts = split_nine_patch(base_source(), base_patch(false), base_dest());
    const std::array<bool, 9> draws = {true, true, true, true, false, true, true, true, true};
    GLINTFX_CHECK_EQ(check_geometry_with_draws(parts, draws), std::size_t{9});
}

// C3: each of the four cuts past the region size, one at a time; the corner
// covers the whole axis.
void cell_cut_past_region() {
    std::size_t cases = 0;
    {
        gltfx_nine_patch patch = base_patch(true);
        patch.slices.left = 25.0; // region width 20: the left corner runs u 8..28
        const parts_array parts = split_nine_patch(base_source(), patch, base_dest());
        for (const nine_patch_part part :
             {nine_patch_part::top_left, nine_patch_part::left, nine_patch_part::bottom_left}) {
            GLINTFX_CHECK_EQ(parts[index_of(part)].src_u_min, 8.0);
            GLINTFX_CHECK_EQ(parts[index_of(part)].src_u_max, 28.0);
        }
        ++cases;
    }
    {
        gltfx_nine_patch patch = base_patch(true);
        patch.slices.right = 25.0; // the right corner runs u 8..28
        const parts_array parts = split_nine_patch(base_source(), patch, base_dest());
        for (const nine_patch_part part :
             {nine_patch_part::top_right, nine_patch_part::right, nine_patch_part::bottom_right}) {
            GLINTFX_CHECK_EQ(parts[index_of(part)].src_u_min, 8.0);
            GLINTFX_CHECK_EQ(parts[index_of(part)].src_u_max, 28.0);
        }
        ++cases;
    }
    {
        gltfx_nine_patch patch = base_patch(true);
        patch.slices.top = 30.0; // region height 24: the top corner runs v 16..40
        const parts_array parts = split_nine_patch(base_source(), patch, base_dest());
        for (const nine_patch_part part :
             {nine_patch_part::top_left, nine_patch_part::top, nine_patch_part::top_right}) {
            GLINTFX_CHECK_EQ(parts[index_of(part)].src_v_min, 16.0);
            GLINTFX_CHECK_EQ(parts[index_of(part)].src_v_max, 40.0);
        }
        ++cases;
    }
    {
        gltfx_nine_patch patch = base_patch(true);
        patch.slices.bottom = 30.0; // the bottom corner runs v 16..40
        const parts_array parts = split_nine_patch(base_source(), patch, base_dest());
        for (const nine_patch_part part : {nine_patch_part::bottom_left, nine_patch_part::bottom,
                                           nine_patch_part::bottom_right}) {
            GLINTFX_CHECK_EQ(parts[index_of(part)].src_v_min, 16.0);
            GLINTFX_CHECK_EQ(parts[index_of(part)].src_v_max, 40.0);
        }
        ++cases;
    }
    GLINTFX_CHECK_EQ(cases, std::size_t{4}); // casos conferidos = 4
}

// C4: cuts that meet on x. The top, middle and bottom columns draw nothing; the
// rest draw.
void cell_cuts_meet_x() {
    std::size_t cases = 0;
    // left + right = 12 + 8 = 20, equal to the region width.
    {
        gltfx_nine_patch patch = base_patch(true);
        patch.slices.left = 12.0;
        patch.slices.right = 8.0;
        const parts_array parts = split_nine_patch(base_source(), patch, base_dest());
        // The middle column draws nothing; the corners and the two side edges draw.
        std::array<bool, 9> want{};
        for (const nine_patch_part part : k_all_parts) {
            want[index_of(part)] = column_of(part) != 1;
        }
        GLINTFX_CHECK_EQ(check_draws(parts, want), std::size_t{9});
        ++cases;
    }
    // left + right = 15 + 9 = 24, past the region width.
    {
        gltfx_nine_patch patch = base_patch(true);
        patch.slices.left = 15.0;
        patch.slices.right = 9.0;
        const parts_array parts = split_nine_patch(base_source(), patch, base_dest());
        std::array<bool, 9> want{};
        for (const nine_patch_part part : k_all_parts) {
            want[index_of(part)] = column_of(part) != 1;
        }
        GLINTFX_CHECK_EQ(check_draws(parts, want), std::size_t{9});
        ++cases;
    }
    GLINTFX_CHECK_EQ(cases, std::size_t{2}); // casos conferidos = 2
}

// C5: the mirror of C4 on y. The left, middle and right rows draw nothing.
void cell_cuts_meet_y() {
    std::size_t cases = 0;
    // top + bottom = 12 + 12 = 24, equal to the region height.
    {
        gltfx_nine_patch patch = base_patch(true);
        patch.slices.top = 12.0;
        patch.slices.bottom = 12.0;
        const parts_array parts = split_nine_patch(base_source(), patch, base_dest());
        std::array<bool, 9> want{};
        for (const nine_patch_part part : k_all_parts) {
            want[index_of(part)] = row_of(part) != 1;
        }
        GLINTFX_CHECK_EQ(check_draws(parts, want), std::size_t{9});
        ++cases;
    }
    // top + bottom = 15 + 12 = 27, past the region height.
    {
        gltfx_nine_patch patch = base_patch(true);
        patch.slices.top = 15.0;
        patch.slices.bottom = 12.0;
        const parts_array parts = split_nine_patch(base_source(), patch, base_dest());
        std::array<bool, 9> want{};
        for (const nine_patch_part part : k_all_parts) {
            want[index_of(part)] = row_of(part) != 1;
        }
        GLINTFX_CHECK_EQ(check_draws(parts, want), std::size_t{9});
        ++cases;
    }
    GLINTFX_CHECK_EQ(cases, std::size_t{2}); // casos conferidos = 2
}

// C6: the scale f of the widths, on each axis and on both. The origin does not
// move with f.
void cell_fit_scale() {
    std::size_t cases = 0;
    // (i) only x: width 9, f = min(9 / (8 + 4), 48 / (2 + 6)) = min(0.75, 6) =
    // 0.75.
    //     widths: left 6, right 3, top 1.5, bottom 4.5.
    {
        const gltfx_rect_world dest{gltfx_vec2_world{100.0, 200.0}, gltfx_vec2_world{9.0, 48.0}};
        const parts_array parts = split_nine_patch(base_source(), base_patch(true), dest);
        const nine_patch_piece &top_left = parts[index_of(nine_patch_part::top_left)];
        const nine_patch_piece &top_right = parts[index_of(nine_patch_part::top_right)];
        const nine_patch_piece &bottom_left = parts[index_of(nine_patch_part::bottom_left)];
        GLINTFX_CHECK_EQ(top_left.dest_x_max, 106.0);  // 100 + 6
        GLINTFX_CHECK_EQ(top_left.dest_y_max, 201.5);  // 200 + 1.5
        GLINTFX_CHECK_EQ(top_right.dest_x_min, 106.0); // 109 - 3
        GLINTFX_CHECK_EQ(top_right.dest_x_max, 109.0);
        GLINTFX_CHECK_EQ(bottom_left.dest_y_min, 243.5); // 248 - 4.5
        GLINTFX_CHECK_EQ(bottom_left.dest_y_max, 248.0);
        ++cases;
    }
    // (ii) only y: height 6, f = min(64 / 12, 6 / 8) = 0.75. Widths: left 6,
    // right 3, top 1.5, bottom 4.5.
    {
        const gltfx_rect_world dest{gltfx_vec2_world{100.0, 200.0}, gltfx_vec2_world{64.0, 6.0}};
        const parts_array parts = split_nine_patch(base_source(), base_patch(true), dest);
        const nine_patch_piece &top_left = parts[index_of(nine_patch_part::top_left)];
        const nine_patch_piece &bottom_right = parts[index_of(nine_patch_part::bottom_right)];
        GLINTFX_CHECK_EQ(top_left.dest_x_max, 106.0);     // 100 + 6
        GLINTFX_CHECK_EQ(top_left.dest_y_max, 201.5);     // 200 + 1.5
        GLINTFX_CHECK_EQ(bottom_right.dest_x_min, 161.0); // 164 - 3
        GLINTFX_CHECK_EQ(bottom_right.dest_y_min, 201.5); // 206 - 4.5
        ++cases;
    }
    // (iii) both, with different f per axis: height 4 gives fy = 4 / 8 = 0.5,
    // below fx = 0.75.
    //       The smaller one applies to all four: widths left 4, right 2, top 1,
    //       bottom 3.
    {
        const gltfx_rect_world dest{gltfx_vec2_world{100.0, 200.0}, gltfx_vec2_world{9.0, 4.0}};
        const parts_array parts = split_nine_patch(base_source(), base_patch(true), dest);
        const nine_patch_piece &top_left = parts[index_of(nine_patch_part::top_left)];
        const nine_patch_piece &bottom_right = parts[index_of(nine_patch_part::bottom_right)];
        GLINTFX_CHECK_EQ(top_left.dest_x_max, 104.0);     // 100 + 4
        GLINTFX_CHECK_EQ(top_left.dest_y_max, 201.0);     // 200 + 1
        GLINTFX_CHECK_EQ(bottom_right.dest_x_min, 107.0); // 109 - 2
        GLINTFX_CHECK_EQ(bottom_right.dest_y_min, 201.0); // 204 - 3
        ++cases;
    }
    // The origin is the same in all three: u 8, 12, 26, 28 and v 16, 17, 37, 40.
    for (const gltfx_rect_world &dest :
         {gltfx_rect_world{gltfx_vec2_world{100.0, 200.0}, gltfx_vec2_world{9.0, 48.0}},
          gltfx_rect_world{gltfx_vec2_world{100.0, 200.0}, gltfx_vec2_world{64.0, 6.0}},
          gltfx_rect_world{gltfx_vec2_world{100.0, 200.0}, gltfx_vec2_world{9.0, 4.0}}}) {
        const parts_array parts = split_nine_patch(base_source(), base_patch(true), dest);
        const nine_patch_piece &top_left = parts[index_of(nine_patch_part::top_left)];
        const nine_patch_piece &bottom_right = parts[index_of(nine_patch_part::bottom_right)];
        GLINTFX_CHECK_EQ(top_left.src_u_min, 8.0);
        GLINTFX_CHECK_EQ(top_left.src_u_max, 12.0);
        GLINTFX_CHECK_EQ(top_left.src_v_min, 16.0);
        GLINTFX_CHECK_EQ(top_left.src_v_max, 17.0);
        GLINTFX_CHECK_EQ(bottom_right.src_u_min, 26.0);
        GLINTFX_CHECK_EQ(bottom_right.src_u_max, 28.0);
        GLINTFX_CHECK_EQ(bottom_right.src_v_min, 37.0);
        GLINTFX_CHECK_EQ(bottom_right.src_v_max, 40.0);
        ++cases;
    }
    GLINTFX_CHECK_EQ(cases, std::size_t{6}); // casos conferidos = 6
}

// C7: the zero pair sets no limit, and f never passes 1.
void cell_zero_sum_and_zero_width() {
    std::size_t cases = 0;
    // (i) 0/0 on x: width 0, left = right = 0. The pair of zeros sets no limit, f
    // = 1, the top and
    //     bottom widths stay 2 and 6. Every x edge is 100, and nothing draws.
    {
        gltfx_nine_patch patch = base_patch(true);
        patch.border_widths.left = 0.0;
        patch.border_widths.right = 0.0;
        const gltfx_rect_world dest{gltfx_vec2_world{100.0, 200.0}, gltfx_vec2_world{0.0, 48.0}};
        const parts_array parts = split_nine_patch(base_source(), patch, dest);
        for (const nine_patch_part part : k_all_parts) {
            GLINTFX_CHECK_EQ(parts[index_of(part)].dest_x_min, 100.0);
            GLINTFX_CHECK_EQ(parts[index_of(part)].dest_x_max, 100.0);
            GLINTFX_CHECK(!parts[index_of(part)].draws);
        }
        GLINTFX_CHECK_EQ(parts[index_of(nine_patch_part::top_left)].dest_y_max,
                         202.0); // 200 + 2
        GLINTFX_CHECK_EQ(parts[index_of(nine_patch_part::bottom_left)].dest_y_min,
                         242.0); // 248 - 6
        ++cases;
    }
    // (ii) the same on y: height 0, top = bottom = 0. Every y edge is 200, and
    // nothing draws.
    {
        gltfx_nine_patch patch = base_patch(true);
        patch.border_widths.top = 0.0;
        patch.border_widths.bottom = 0.0;
        const gltfx_rect_world dest{gltfx_vec2_world{100.0, 200.0}, gltfx_vec2_world{64.0, 0.0}};
        const parts_array parts = split_nine_patch(base_source(), patch, dest);
        for (const nine_patch_part part : k_all_parts) {
            GLINTFX_CHECK_EQ(parts[index_of(part)].dest_y_min, 200.0);
            GLINTFX_CHECK_EQ(parts[index_of(part)].dest_y_max, 200.0);
            GLINTFX_CHECK(!parts[index_of(part)].draws);
        }
        ++cases;
    }
    // (iii) width 0 with left 8 and right 4: f = 0 / 12 = 0, so all four widths
    // become 0 (literal).
    //       Nothing draws, and the origin does not move.
    {
        const gltfx_rect_world dest{gltfx_vec2_world{100.0, 200.0}, gltfx_vec2_world{0.0, 48.0}};
        const parts_array parts = split_nine_patch(base_source(), base_patch(true), dest);
        for (const nine_patch_part part : k_all_parts) {
            GLINTFX_CHECK(!parts[index_of(part)].draws);
            GLINTFX_CHECK_EQ(parts[index_of(part)].dest_x_min, 100.0);
            GLINTFX_CHECK_EQ(parts[index_of(part)].dest_x_max, 100.0);
        }
        GLINTFX_CHECK_EQ(parts[index_of(nine_patch_part::top_left)].src_u_max, 12.0);
        ++cases;
    }
    // (iv) four widths zero on a normal rectangle: f = 1, and only the middle has
    // a box.
    {
        gltfx_nine_patch patch = base_patch(true);
        patch.border_widths = {0.0, 0.0, 0.0, 0.0};
        const parts_array parts = split_nine_patch(base_source(), patch, base_dest());
        std::array<bool, 9> want{};
        want[index_of(nine_patch_part::middle)] = true;
        GLINTFX_CHECK_EQ(check_draws(parts, want), std::size_t{9});
        const nine_patch_piece &middle = parts[index_of(nine_patch_part::middle)];
        GLINTFX_CHECK_EQ(middle.dest_x_min, 100.0);
        GLINTFX_CHECK_EQ(middle.dest_x_max, 164.0);
        GLINTFX_CHECK_EQ(middle.dest_y_min, 200.0);
        GLINTFX_CHECK_EQ(middle.dest_y_max, 248.0);
        ++cases;
    }
    // (v) widths that fit with room to spare: f = 1, so the widths do not grow.
    // The frame is the
    //     one of C1, part by part.
    {
        const parts_array parts = split_nine_patch(base_source(), base_patch(true), base_dest());
        GLINTFX_CHECK_EQ(
            check_geometry_with_draws(
                parts, std::array<bool, 9>{true, true, true, true, true, true, true, true, true}),
            std::size_t{9});
        ++cases;
    }
    // (iv) the zero pair on x with a y pair that must shrink: height 4, top 2 and
    // bottom 6 give
    //      f = 4 / 8 = 0.5, so top becomes 1 and bottom 3. A zero pair that set a
    //      NaN limit would leave them at 2 and 6 and show the bug.
    {
        gltfx_nine_patch patch = base_patch(true);
        patch.border_widths.left = 0.0;
        patch.border_widths.right = 0.0;
        const gltfx_rect_world dest{gltfx_vec2_world{100.0, 200.0}, gltfx_vec2_world{0.0, 4.0}};
        const parts_array parts = split_nine_patch(base_source(), patch, dest);
        GLINTFX_CHECK_EQ(parts[index_of(nine_patch_part::top_left)].dest_y_max,
                         201.0); // 200 + 1
        GLINTFX_CHECK_EQ(parts[index_of(nine_patch_part::bottom_left)].dest_y_min,
                         201.0); // 204 - 3
        ++cases;
    }
    GLINTFX_CHECK_EQ(cases, std::size_t{6}); // casos conferidos = 6
}

// C8: the frame of three parts, lying and standing, and the parts with an empty
// origin or box.
void cell_three_parts() {
    std::size_t cases = 0;
    // (i) top and bottom cuts and widths zero, fill_center on: only the left cap,
    // the right cap and
    //     the middle draw.
    {
        gltfx_nine_patch patch = base_patch(true);
        patch.slices.top = 0.0;
        patch.slices.bottom = 0.0;
        patch.border_widths.top = 0.0;
        patch.border_widths.bottom = 0.0;
        const parts_array parts = split_nine_patch(base_source(), patch, base_dest());
        GLINTFX_CHECK_EQ(
            check_draws(parts, {false, false, false, true, true, true, false, false, false}),
            std::size_t{9});
        ++cases;
    }
    // (ii) standing: left and right cuts and widths zero. The top cap, the bottom
    // cap and the
    //      middle draw.
    {
        gltfx_nine_patch patch = base_patch(true);
        patch.slices.left = 0.0;
        patch.slices.right = 0.0;
        patch.border_widths.left = 0.0;
        patch.border_widths.right = 0.0;
        const parts_array parts = split_nine_patch(base_source(), patch, base_dest());
        GLINTFX_CHECK_EQ(
            check_draws(parts, {false, true, false, false, true, false, false, true, false}),
            std::size_t{9});
        ++cases;
    }
    // (iii) empty box, origin with width: left width 0, left cut 4. The left
    // column draws nothing.
    {
        gltfx_nine_patch patch = base_patch(true);
        patch.border_widths.left = 0.0;
        const parts_array parts = split_nine_patch(base_source(), patch, base_dest());
        GLINTFX_CHECK_EQ(
            check_draws(parts, {false, true, true, false, true, true, false, true, true}),
            std::size_t{9});
        ++cases;
    }
    // (iv) empty origin, box with width: left cut 0, left width 8. The left
    // column draws nothing.
    {
        gltfx_nine_patch patch = base_patch(true);
        patch.slices.left = 0.0;
        const parts_array parts = split_nine_patch(base_source(), patch, base_dest());
        GLINTFX_CHECK_EQ(
            check_draws(parts, {false, true, true, false, true, true, false, true, true}),
            std::size_t{9});
        ++cases;
    }
    // (v) the same as (iii) on the height: top width 0. The top row draws
    // nothing.
    {
        gltfx_nine_patch patch = base_patch(true);
        patch.border_widths.top = 0.0;
        const parts_array parts = split_nine_patch(base_source(), patch, base_dest());
        GLINTFX_CHECK_EQ(
            check_draws(parts, {false, false, false, true, true, true, true, true, true}),
            std::size_t{9});
        ++cases;
    }
    // (vi) the same as (iv) on the height: top cut 0. The top row draws nothing.
    {
        gltfx_nine_patch patch = base_patch(true);
        patch.slices.top = 0.0;
        const parts_array parts = split_nine_patch(base_source(), patch, base_dest());
        GLINTFX_CHECK_EQ(
            check_draws(parts, {false, false, false, true, true, true, true, true, true}),
            std::size_t{9});
        ++cases;
    }
    // (vii) the frame of three lying down, without fill_center: only the two caps
    // draw.
    {
        gltfx_nine_patch patch = base_patch(false);
        patch.slices.top = 0.0;
        patch.slices.bottom = 0.0;
        patch.border_widths.top = 0.0;
        patch.border_widths.bottom = 0.0;
        const parts_array parts = split_nine_patch(base_source(), patch, base_dest());
        GLINTFX_CHECK_EQ(
            check_draws(parts, {false, false, false, true, false, true, false, false, false}),
            std::size_t{9});
        ++cases;
    }
    GLINTFX_CHECK_EQ(cases, std::size_t{7}); // casos conferidos = 7
}

// The shared-edge calibration (C9): fractional origin, size, cuts and widths.
// Rounding makes the junction a + (b - a) differ from b on at least one
// junction of each axis; otherwise the case reports that these numbers do not
// show the property, and the cell has no bite.
constexpr gltfx_rect_texel calibration_source() {
    return gltfx_rect_texel{gltfx_vec2_texel{0.3, 0.7}, gltfx_vec2_texel{10.1, 7.3}};
}

constexpr gltfx_rect_world calibration_dest() {
    return gltfx_rect_world{gltfx_vec2_world{0.3, 0.7}, gltfx_vec2_world{20.7, 12.9}};
}

gltfx_nine_patch calibration_patch() {
    gltfx_nine_patch patch{};
    patch.slices = {0.9, 1.7, 1.1, 2.3};
    patch.border_widths = {0.9, 1.7, 6.3, 2.3}; // top, right, bottom, left
    patch.fill_center = true;
    return patch;
}

// The rounding gap of one junction: a + (b - a) != b, the property of section
// 0.
bool has_rounding_gap(double low, double shared) { return low + (shared - low) != shared; }

// C9: no crack between neighbouring parts, bit for bit, at fractional positions
// and sizes.
void cell_shared_edges() {
    const parts_array parts =
        split_nine_patch(calibration_source(), calibration_patch(), calibration_dest());
    bool gap_x = false;
    bool gap_y = false;
    for (const nine_patch_part part : k_all_parts) {
        const nine_patch_piece &piece = parts[index_of(part)];
        gap_x = gap_x || has_rounding_gap(piece.dest_x_min, piece.dest_x_max);
        gap_y = gap_y || has_rounding_gap(piece.dest_y_min, piece.dest_y_max);
    }
    // The numbers must show the property on each axis, or this cell proves
    // nothing.
    GLINTFX_CHECK(gap_x);
    GLINTFX_CHECK(gap_y);

    std::size_t dest_pairs = 0;
    std::size_t source_pairs = 0;
    for (std::size_t row = 0; row < 3; ++row) {
        for (std::size_t col = 0; col + 1 < 3; ++col) {
            const nine_patch_piece &left = parts[row * 3 + col];
            const nine_patch_piece &right = parts[row * 3 + col + 1];
            GLINTFX_CHECK(std::bit_cast<std::uint64_t>(left.dest_x_max) ==
                          std::bit_cast<std::uint64_t>(right.dest_x_min));
            GLINTFX_CHECK(std::bit_cast<std::uint64_t>(left.src_u_max) ==
                          std::bit_cast<std::uint64_t>(right.src_u_min));
            ++dest_pairs;
            ++source_pairs;
        }
    }
    for (std::size_t col = 0; col < 3; ++col) {
        for (std::size_t row = 0; row + 1 < 3; ++row) {
            const nine_patch_piece &top = parts[row * 3 + col];
            const nine_patch_piece &bottom = parts[(row + 1) * 3 + col];
            GLINTFX_CHECK(std::bit_cast<std::uint64_t>(top.dest_y_max) ==
                          std::bit_cast<std::uint64_t>(bottom.dest_y_min));
            GLINTFX_CHECK(std::bit_cast<std::uint64_t>(top.src_v_max) ==
                          std::bit_cast<std::uint64_t>(bottom.src_v_min));
            ++dest_pairs;
            ++source_pairs;
        }
    }
    GLINTFX_CHECK_EQ(dest_pairs, std::size_t{12});   // pares de destino conferidos = 12
    GLINTFX_CHECK_EQ(source_pairs, std::size_t{12}); // pares de origem conferidos = 12

    // (b) T junctions: the three parts of a column share their x edges, and the
    // three of a row share their y edges. The column and the row come from the
    // switch over the enumeration.
    std::size_t shared = 0;
    for (const nine_patch_part part : k_all_parts) {
        const nine_patch_piece &piece = parts[index_of(part)];
        const nine_patch_piece &column_head = parts[column_of(part)];
        const nine_patch_piece &row_head = parts[row_of(part) * 3];
        GLINTFX_CHECK(std::bit_cast<std::uint64_t>(piece.dest_x_min) ==
                      std::bit_cast<std::uint64_t>(column_head.dest_x_min));
        GLINTFX_CHECK(std::bit_cast<std::uint64_t>(piece.dest_x_max) ==
                      std::bit_cast<std::uint64_t>(column_head.dest_x_max));
        GLINTFX_CHECK(std::bit_cast<std::uint64_t>(piece.dest_y_min) ==
                      std::bit_cast<std::uint64_t>(row_head.dest_y_min));
        GLINTFX_CHECK(std::bit_cast<std::uint64_t>(piece.dest_y_max) ==
                      std::bit_cast<std::uint64_t>(row_head.dest_y_max));
        ++shared;
    }
    GLINTFX_CHECK_EQ(shared, std::size_t{9}); // partes conferidas = 9
}

// C10: no box overlaps another, even when f rounds. The naive sum of the two
// widths overlaps here.
void cell_no_overlap() {
    const gltfx_rect_texel source = base_source();
    const gltfx_rect_world dest{gltfx_vec2_world{0.0, 0.0}, gltfx_vec2_world{10.0, 48.0}};
    gltfx_nine_patch patch = base_patch(true);
    patch.border_widths.left = 7.3;
    patch.border_widths.right = 4.9;
    // Calibration: with f = 10 / (7.3 + 4.9), the naive left edge 0 + 7.3 f is
    // past the naive right edge 10 - 4.9 f, so the two boxes would overlap by one
    // ulp.
    const double f = 10.0 / (7.3 + 4.9);
    GLINTFX_CHECK(0.0 + 7.3 * f > 10.0 - 4.9 * f);

    const parts_array parts = split_nine_patch(source, patch, dest);
    // The four x edges of the top row, in order: 0, the first edge, the second
    // edge, and 10.
    const double e0 = parts[index_of(nine_patch_part::top_left)].dest_x_min;
    const double e1 = parts[index_of(nine_patch_part::top_left)].dest_x_max;
    const double e2 = parts[index_of(nine_patch_part::top_right)].dest_x_min;
    const double e3 = parts[index_of(nine_patch_part::top_right)].dest_x_max;
    GLINTFX_CHECK_EQ(e0, 0.0);
    GLINTFX_CHECK(e0 <= e1);
    GLINTFX_CHECK(e1 <= e2);
    GLINTFX_CHECK(e2 <= e3);
    GLINTFX_CHECK_EQ(e3, 10.0);
    // The same on y, left column: 0, the top width scaled by f, 48 minus the
    // bottom width scaled by f, and 48. Here f = min(10 / 12.2, 6) is applied to
    // the y widths too (R-e), so only the order and the two ends are fixed.
    const double y0 = parts[index_of(nine_patch_part::top_left)].dest_y_min;
    const double y1 = parts[index_of(nine_patch_part::top_left)].dest_y_max;
    const double y2 = parts[index_of(nine_patch_part::bottom_left)].dest_y_min;
    const double y3 = parts[index_of(nine_patch_part::bottom_left)].dest_y_max;
    GLINTFX_CHECK_EQ(y0, 0.0);
    GLINTFX_CHECK(y0 <= y1);
    GLINTFX_CHECK(y1 <= y2);
    GLINTFX_CHECK(y2 <= y3);
    GLINTFX_CHECK_EQ(y3, 48.0);
}

// C11: the default patch. Nothing draws without fill_center; with it, only the
// middle, which covers the whole rectangle and the whole region.
void cell_default_patch() {
    const parts_array plain = split_nine_patch(base_source(), gltfx_nine_patch{}, base_dest());
    GLINTFX_CHECK_EQ(check_draws(plain, std::array<bool, 9>{}), std::size_t{9});

    gltfx_nine_patch filled{};
    filled.fill_center = true;
    const parts_array parts = split_nine_patch(base_source(), filled, base_dest());
    std::array<bool, 9> want{};
    want[index_of(nine_patch_part::middle)] = true;
    GLINTFX_CHECK_EQ(check_draws(parts, want), std::size_t{9});
    const nine_patch_piece &middle = parts[index_of(nine_patch_part::middle)];
    GLINTFX_CHECK_EQ(middle.dest_x_min, 100.0);
    GLINTFX_CHECK_EQ(middle.dest_x_max, 164.0);
    GLINTFX_CHECK_EQ(middle.dest_y_min, 200.0);
    GLINTFX_CHECK_EQ(middle.dest_y_max, 248.0);
    GLINTFX_CHECK_EQ(middle.src_u_min, 8.0);
    GLINTFX_CHECK_EQ(middle.src_u_max, 28.0);
    GLINTFX_CHECK_EQ(middle.src_v_min, 16.0);
    GLINTFX_CHECK_EQ(middle.src_v_max, 40.0);
}

// The cells, declared once. Each one is dispatched to its function by a switch
// with no default.
enum class geometry_cell : std::uint8_t {
    nine_parts,
    no_center,
    cut_past_region,
    cuts_meet_x,
    cuts_meet_y,
    fit_scale,
    zero_sum_and_zero_width,
    three_parts,
    shared_edges,
    no_overlap,
    default_patch,
};

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic error "-Wswitch"
#elif defined(_MSC_VER)
#pragma warning(error : 4062)
#endif

void run_cell(geometry_cell cell) {
    switch (cell) {
    case geometry_cell::nine_parts:
        cell_nine_parts();
        return;
    case geometry_cell::no_center:
        cell_no_center();
        return;
    case geometry_cell::cut_past_region:
        cell_cut_past_region();
        return;
    case geometry_cell::cuts_meet_x:
        cell_cuts_meet_x();
        return;
    case geometry_cell::cuts_meet_y:
        cell_cuts_meet_y();
        return;
    case geometry_cell::fit_scale:
        cell_fit_scale();
        return;
    case geometry_cell::zero_sum_and_zero_width:
        cell_zero_sum_and_zero_width();
        return;
    case geometry_cell::three_parts:
        cell_three_parts();
        return;
    case geometry_cell::shared_edges:
        cell_shared_edges();
        return;
    case geometry_cell::no_overlap:
        cell_no_overlap();
        return;
    case geometry_cell::default_patch:
        cell_default_patch();
        return;
    }
}

} // namespace

GLINTFX_TEST(nine_patch_geometry_c1_nine_parts) { run_cell(geometry_cell::nine_parts); }
GLINTFX_TEST(nine_patch_geometry_c2_no_center) { run_cell(geometry_cell::no_center); }
GLINTFX_TEST(nine_patch_geometry_c3_cut_past_region) { run_cell(geometry_cell::cut_past_region); }
GLINTFX_TEST(nine_patch_geometry_c4_cuts_meet_x) { run_cell(geometry_cell::cuts_meet_x); }
GLINTFX_TEST(nine_patch_geometry_c5_cuts_meet_y) { run_cell(geometry_cell::cuts_meet_y); }
GLINTFX_TEST(nine_patch_geometry_c6_fit_scale) { run_cell(geometry_cell::fit_scale); }
GLINTFX_TEST(nine_patch_geometry_c7_zero_sum_and_zero_width) {
    run_cell(geometry_cell::zero_sum_and_zero_width);
}
GLINTFX_TEST(nine_patch_geometry_c8_three_parts) { run_cell(geometry_cell::three_parts); }
GLINTFX_TEST(nine_patch_geometry_c9_shared_edges) { run_cell(geometry_cell::shared_edges); }
GLINTFX_TEST(nine_patch_geometry_c10_no_overlap) { run_cell(geometry_cell::no_overlap); }
GLINTFX_TEST(nine_patch_geometry_c11_default_patch) { run_cell(geometry_cell::default_patch); }
