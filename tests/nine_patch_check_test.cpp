// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>

#include <glintfx/core/color.hpp>
#include <glintfx/core/rect.hpp>
#include <glintfx/draw2d/frame_2d_report.hpp>
#include <glintfx/draw2d/nine_patch.hpp>
#include <glintfx/draw2d/texture_region.hpp>

#include "draw2d/nine_patch_check.hpp"
#include "draw2d/texture_extent.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// nine_patch_check_test.cpp - N4 of the nine-patch frame (R2D-NINEPATCH,
// docs/auditoria-api-nine-patch.md, section 6 and P-14, P-19). The pure call check:
// one reason per call, the first of the nine in the fixed order of the approved text.
// The oracle of every cell is the reason the order's table gives; each value is written
// as a literal next to its cell. The cells are the 102 of the table (1 base, 20 NaN, 40
// infinities, 12 negative sizes, 12 minus zeros, 4 enum, 9 crossed pairs, 4 cap cases)
// plus the one corner cell of C3; the count is printed by the test as a constant.
//
// The fields walked are one enum of 20 values, and the reasons one switch with no default
// over the whole refusal enum, so a new value is an error, not a silent case.

namespace {

using glintfx::gltfx_draw_2d_refusal;
using glintfx::gltfx_nine_patch_repeat;
using glintfx::gltfx_texture_mirror;
using glintfx::draw2d::nine_patch_call;
using glintfx::draw2d::refusal_of_nine_patch_call;
using glintfx::draw2d::texture_extent;
using refusal = gltfx_draw_2d_refusal;

// Out-of-range values, read at run time: a constant cast would be rejected by the compiler.
volatile std::uint8_t k_raw_four = 4;
volatile std::uint8_t k_raw_255 = 255;

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic error "-Wswitch"
#elif defined(_MSC_VER)
#pragma warning(error : 4062)
#endif

// Every numeric field of a call, in the order of the reasons: rectangle, source region,
// tint, the four cuts and the four widths. Twenty in all; twelve of them are sizes.
enum class field : std::uint8_t {
    rect_x,
    rect_y,
    rect_w,
    rect_h,
    region_x,
    region_y,
    region_w,
    region_h,
    tint_r,
    tint_g,
    tint_b,
    tint_a,
    cut_top,
    cut_right,
    cut_bottom,
    cut_left,
    width_top,
    width_right,
    width_bottom,
    width_left,
};

constexpr std::array<field, 20> k_fields = {
    field::rect_x,   field::rect_y,    field::rect_w,      field::rect_h,       field::region_x,
    field::region_y, field::region_w,  field::region_h,    field::tint_r,       field::tint_g,
    field::tint_b,   field::tint_a,    field::cut_top,     field::cut_right,    field::cut_bottom,
    field::cut_left, field::width_top, field::width_right, field::width_bottom, field::width_left,
};

// The sizes: a negative one is refused (negative_size). The corner of the rectangle is not.
constexpr bool is_size(field f) noexcept {
    switch (f) {
    case field::rect_w:
    case field::rect_h:
    case field::region_w:
    case field::region_h:
    case field::cut_top:
    case field::cut_right:
    case field::cut_bottom:
    case field::cut_left:
    case field::width_top:
    case field::width_right:
    case field::width_bottom:
    case field::width_left:
        return true;
    case field::rect_x:
    case field::rect_y:
    case field::region_x:
    case field::region_y:
    case field::tint_r:
    case field::tint_g:
    case field::tint_b:
    case field::tint_a:
        return false;
    }
    return false;
}

void set_field(nine_patch_call &call, field f, double value) noexcept {
    switch (f) {
    case field::rect_x:
        call.rect.corner.x = value;
        return;
    case field::rect_y:
        call.rect.corner.y = value;
        return;
    case field::rect_w:
        call.rect.size.x = value;
        return;
    case field::rect_h:
        call.rect.size.y = value;
        return;
    case field::region_x:
        call.paint.region.source.corner.x = value;
        return;
    case field::region_y:
        call.paint.region.source.corner.y = value;
        return;
    case field::region_w:
        call.paint.region.source.size.x = value;
        return;
    case field::region_h:
        call.paint.region.source.size.y = value;
        return;
    case field::tint_r:
        call.paint.tint.red = static_cast<float>(value);
        return;
    case field::tint_g:
        call.paint.tint.green = static_cast<float>(value);
        return;
    case field::tint_b:
        call.paint.tint.blue = static_cast<float>(value);
        return;
    case field::tint_a:
        call.paint.tint.alpha = static_cast<float>(value);
        return;
    case field::cut_top:
        call.paint.patch.slices.top = value;
        return;
    case field::cut_right:
        call.paint.patch.slices.right = value;
        return;
    case field::cut_bottom:
        call.paint.patch.slices.bottom = value;
        return;
    case field::cut_left:
        call.paint.patch.slices.left = value;
        return;
    case field::width_top:
        call.paint.patch.border_widths.top = value;
        return;
    case field::width_right:
        call.paint.patch.border_widths.right = value;
        return;
    case field::width_bottom:
        call.paint.patch.border_widths.bottom = value;
        return;
    case field::width_left:
        call.paint.patch.border_widths.left = value;
        return;
    }
}

// The reason's slot: which of the nine reasons of the frame it is (the table's rows), or
// `unused` for the reasons the frame does not give. A switch over every enumerator, no default.
constexpr std::size_t reason_slot(refusal reason) noexcept {
    switch (reason) {
    case refusal::none:
        return 0;
    case refusal::not_a_number:
        return 1;
    case refusal::infinite:
        return 2;
    case refusal::negative_size:
        return 3;
    case refusal::unknown_option:
        return 4;
    case refusal::texture_not_open:
        return 5;
    case refusal::texture_other_renderer:
        return 6;
    case refusal::region_out_of_range:
        return 7;
    case refusal::too_many_vertices:
        return 8;
    case refusal::index_out_of_range:
    case refusal::count_not_multiple_of_three:
    case refusal::pixel_position_out_of_range:
    case refusal::degenerate_quad:
    case refusal::stencil_unavailable:
    case refusal::stale_region:
    case refusal::region_other_atlas:
    case refusal::invalid_contour_ends:
    case refusal::too_many_crossings:
        return 9;
    }
    return 9;
}

// The base call: a 64 x 48 rectangle at the origin, the region 20 x 24 of a 20 x 24 texture,
// the cuts 1, 2, 3, 4 and the widths 2, 4, 6, 8 (top, right, bottom, left), the middle drawn,
// white tint, no owner. Its reason is none, and its frame has 15 tiles.
nine_patch_call base_call() {
    nine_patch_call call;
    call.rect = glintfx::gltfx_rect_world{glintfx::gltfx_vec2_world{0.0, 0.0},
                                          glintfx::gltfx_vec2_world{64.0, 48.0}};
    call.paint.region.source = glintfx::gltfx_rect_texel{glintfx::gltfx_vec2_texel{0.0, 0.0},
                                                         glintfx::gltfx_vec2_texel{20.0, 24.0}};
    call.paint.patch.slices = {1.0, 2.0, 3.0, 4.0};
    call.paint.patch.border_widths = {2.0, 4.0, 6.0, 8.0};
    call.paint.patch.fill_center = true;
    call.owner = refusal::none;
    call.extent = texture_extent{20, 24};
    return call;
}

nine_patch_call with_field(field f, double value) noexcept {
    nine_patch_call call = base_call();
    set_field(call, f, value);
    return call;
}

// One cell: the reason of the call must be the expected one. Counts itself.
std::size_t expect_cell(const nine_patch_call &call, refusal want) {
    GLINTFX_CHECK_EQ(refusal_of_nine_patch_call(call), want);
    return 1;
}

// The 20 fields x (NaN, +inf, -inf): 20 + 20 + 20 cells, of which the NaN is 20 and the
// infinities 40, as the table counts them.
std::size_t cells_non_finite(std::size_t &nan_cells, std::size_t &inf_cells) {
    const double quiet = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    for (const field f : k_fields) {
        nan_cells += expect_cell(with_field(f, quiet), refusal::not_a_number);
        inf_cells += expect_cell(with_field(f, inf), refusal::infinite);
        inf_cells += expect_cell(with_field(f, -inf), refusal::infinite);
    }
    return nan_cells + inf_cells;
}

// The twelve sizes, with a negative value (negative_size) and with minus zero (none).
std::size_t cells_sizes(std::size_t &negative_cells, std::size_t &zero_cells) {
    for (const field f : k_fields) {
        if (is_size(f)) {
            negative_cells += expect_cell(with_field(f, -1.0), refusal::negative_size);
            zero_cells += expect_cell(with_field(f, -0.0), refusal::none);
        }
    }
    return negative_cells + zero_cells;
}

// The mirror and the two repeat modes outside their enumerations (4 and 255).
std::size_t cells_enum() {
    std::size_t cells = 0;
    nine_patch_call mirror = base_call();
    mirror.paint.region.mirror = static_cast<gltfx_texture_mirror>(k_raw_four);
    cells += expect_cell(mirror, refusal::unknown_option);
    nine_patch_call rh = base_call();
    rh.paint.patch.repeat_horizontal = static_cast<gltfx_nine_patch_repeat>(k_raw_four);
    cells += expect_cell(rh, refusal::unknown_option);
    nine_patch_call rv = base_call();
    rv.paint.patch.repeat_vertical = static_cast<gltfx_nine_patch_repeat>(k_raw_four);
    cells += expect_cell(rv, refusal::unknown_option);
    nine_patch_call rv255 = base_call();
    rv255.paint.patch.repeat_vertical = static_cast<gltfx_nine_patch_repeat>(k_raw_255);
    cells += expect_cell(rv255, refusal::unknown_option);
    return cells;
}

// The crossed pairs (C6 to C10): the earlier reason wins over a later field, and the
// owner's reason and the region's reason keep their places.
std::size_t cells_crossed() {
    const double quiet = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    std::size_t cells = 0;
    // x12: +inf in the first rectangle field, NaN in the last width.
    nine_patch_call x12 = with_field(field::rect_x, inf);
    set_field(x12, field::width_left, quiet);
    cells += expect_cell(x12, refusal::not_a_number);
    // x12b: the reverse.
    nine_patch_call x12b = with_field(field::rect_x, quiet);
    set_field(x12b, field::width_left, inf);
    cells += expect_cell(x12b, refusal::not_a_number);
    // x23: a negative rectangle size, and +inf in the last width: infinite first.
    nine_patch_call x23 = with_field(field::rect_w, -1.0);
    set_field(x23, field::width_left, inf);
    cells += expect_cell(x23, refusal::infinite);
    // x34: a negative width and mirror 4: negative_size first.
    nine_patch_call x34 = with_field(field::width_left, -1.0);
    x34.paint.region.mirror = static_cast<gltfx_texture_mirror>(k_raw_four);
    cells += expect_cell(x34, refusal::negative_size);
    // x45: vertical mode 4 and a texture not open: the bad option wins over the owner.
    nine_patch_call x45 = base_call();
    x45.paint.patch.repeat_vertical = static_cast<gltfx_nine_patch_repeat>(k_raw_four);
    x45.owner = refusal::texture_not_open;
    cells += expect_cell(x45, refusal::unknown_option);
    // x56: the owner's reason is given as it is.
    nine_patch_call x56 = base_call();
    x56.owner = refusal::texture_other_renderer;
    cells += expect_cell(x56, refusal::texture_other_renderer);
    // x5: a texture not open.
    nine_patch_call x5 = base_call();
    x5.owner = refusal::texture_not_open;
    cells += expect_cell(x5, refusal::texture_not_open);
    // x67: another renderer's texture, 10 x 10, where the region does not fit: the owner first.
    nine_patch_call x67 = base_call();
    x67.owner = refusal::texture_other_renderer;
    x67.extent = texture_extent{10, 10};
    cells += expect_cell(x67, refusal::texture_other_renderer);
    // x78: 65537 tiles (a 1 x 65537 rectangle of space), a 1 x 1 region at (5, 5) of a 1 x 1
    // texture: the region is refused before the count.
    nine_patch_call x78 = base_call();
    x78.rect = glintfx::gltfx_rect_world{glintfx::gltfx_vec2_world{0.0, 0.0},
                                         glintfx::gltfx_vec2_world{1.0, 65537.0}};
    x78.paint.region.source = glintfx::gltfx_rect_texel{glintfx::gltfx_vec2_texel{5.0, 5.0},
                                                        glintfx::gltfx_vec2_texel{1.0, 1.0}};
    x78.paint.patch.slices = {0.0, 0.0, 0.0, 0.0};
    x78.paint.patch.border_widths = {0.0, 0.0, 0.0, 0.0};
    x78.paint.patch.repeat_horizontal = gltfx_nine_patch_repeat::space;
    x78.paint.patch.repeat_vertical = gltfx_nine_patch_repeat::space;
    x78.extent = texture_extent{1, 1};
    cells += expect_cell(x78, refusal::region_out_of_range);
    return cells;
}

// A single-tile 1 x 1 frame, the case of C11: a 1 x 1 region of a 1 x 1 texture, no cuts and
// no widths, space on both axes, the middle drawn. Its tiles are one unit each, so the frame
// has as many tiles as the rectangle has units.
nine_patch_call unit_frame(double width, double height, bool fill) {
    nine_patch_call call;
    call.rect = glintfx::gltfx_rect_world{glintfx::gltfx_vec2_world{0.0, 0.0},
                                          glintfx::gltfx_vec2_world{width, height}};
    call.paint.region.source = glintfx::gltfx_rect_texel{glintfx::gltfx_vec2_texel{0.0, 0.0},
                                                         glintfx::gltfx_vec2_texel{1.0, 1.0}};
    call.paint.patch.repeat_horizontal = gltfx_nine_patch_repeat::space;
    call.paint.patch.repeat_vertical = gltfx_nine_patch_repeat::space;
    call.paint.patch.fill_center = fill;
    call.owner = refusal::none;
    call.extent = texture_extent{1, 1};
    return call;
}

// The cap (C11), on the real geometry of the frame, not on a number given. The corner of the
// rectangle, at -5, is not refused (C3): it is drawn and it is none.
std::size_t cells_cap() {
    std::size_t cells = 0;
    cells += expect_cell(unit_frame(1.0, 65536.0, true), refusal::none);              // (a)
    cells += expect_cell(unit_frame(1.0, 65537.0, true), refusal::too_many_vertices); // (b)
    cells += expect_cell(unit_frame(256.0, 257.0, true), refusal::too_many_vertices); // (c)
    cells += expect_cell(unit_frame(1.0, 65537.0, false), refusal::none);             // (d)
    return cells;
}

std::size_t cell_corner() {
    nine_patch_call corner = base_call();
    corner.rect.corner.x = -5.0;
    corner.rect.corner.y = -5.0;
    return expect_cell(corner, refusal::none);
}

// The grid of the table: base, the non-finite values, the sizes, the enumeration, the crossed
// pairs and the cap. Counted, and compared with the constant of the table.
void cell_table_102() {
    std::size_t nan_cells = 0;
    std::size_t inf_cells = 0;
    std::size_t negative_cells = 0;
    std::size_t zero_cells = 0;
    std::size_t cells = 0;
    cells += expect_cell(base_call(), refusal::none);
    cells_non_finite(nan_cells, inf_cells);
    cells_sizes(negative_cells, zero_cells);
    cells += nan_cells + inf_cells + negative_cells + zero_cells;
    cells += cells_enum();
    cells += cells_crossed();
    cells += cells_cap();
    GLINTFX_CHECK_EQ(nan_cells, std::size_t{20});
    GLINTFX_CHECK_EQ(inf_cells, std::size_t{40});
    GLINTFX_CHECK_EQ(negative_cells, std::size_t{12});
    GLINTFX_CHECK_EQ(zero_cells, std::size_t{12});
    GLINTFX_CHECK_EQ(cells, std::size_t{102});
    // The corner of C3 is the one cell outside the table's grid.
    GLINTFX_CHECK_EQ(cell_corner(), std::size_t{1});
}

// The reasons of the frame, walked by the switch over every enumerator: each reason of the
// table lands in its own slot, and no reason of the table is left in the `unused` slot.
void cell_reasons_switch() {
    GLINTFX_CHECK_EQ(reason_slot(refusal::none), std::size_t{0});
    GLINTFX_CHECK_EQ(reason_slot(refusal::not_a_number), std::size_t{1});
    GLINTFX_CHECK_EQ(reason_slot(refusal::infinite), std::size_t{2});
    GLINTFX_CHECK_EQ(reason_slot(refusal::negative_size), std::size_t{3});
    GLINTFX_CHECK_EQ(reason_slot(refusal::unknown_option), std::size_t{4});
    GLINTFX_CHECK_EQ(reason_slot(refusal::texture_not_open), std::size_t{5});
    GLINTFX_CHECK_EQ(reason_slot(refusal::texture_other_renderer), std::size_t{6});
    GLINTFX_CHECK_EQ(reason_slot(refusal::region_out_of_range), std::size_t{7});
    GLINTFX_CHECK_EQ(reason_slot(refusal::too_many_vertices), std::size_t{8});
}

// C1: a NaN in any of the twenty fields is not_a_number, and the widths are read too.
void cell_nan() {
    const double quiet = std::numeric_limits<double>::quiet_NaN();
    std::size_t nan_cells = 0;
    std::size_t inf_cells = 0;
    cells_non_finite(nan_cells, inf_cells);
    GLINTFX_CHECK_EQ(nan_cells, std::size_t{20});
    GLINTFX_CHECK_EQ(refusal_of_nine_patch_call(with_field(field::width_left, quiet)),
                     refusal::not_a_number);
}

// C2: +inf and -inf in any field are infinite.
void cell_infinite() {
    std::size_t nan_cells = 0;
    std::size_t inf_cells = 0;
    cells_non_finite(nan_cells, inf_cells);
    GLINTFX_CHECK_EQ(inf_cells, std::size_t{40});
}

// C3: a negative size, of the rectangle, of the region, of a cut or of a width, is negative_size.
void cell_negative() {
    std::size_t negative_cells = 0;
    std::size_t zero_cells = 0;
    cells_sizes(negative_cells, zero_cells);
    GLINTFX_CHECK_EQ(negative_cells, std::size_t{12});
    GLINTFX_CHECK_EQ(cell_corner(), std::size_t{1});
}

// C4: minus zero is zero, not below it: none on each of the twelve sizes.
void cell_minus_zero() {
    std::size_t negative_cells = 0;
    std::size_t zero_cells = 0;
    cells_sizes(negative_cells, zero_cells);
    GLINTFX_CHECK_EQ(zero_cells, std::size_t{12});
}

// C5: the mirror and the two repeat modes outside the enumeration.
void cell_unknown_option() { GLINTFX_CHECK_EQ(cells_enum(), std::size_t{4}); }

// C6 to C10: the order of the reasons, across the fields and the owner.
void cell_order() { GLINTFX_CHECK_EQ(cells_crossed(), std::size_t{9}); }

// C11: the cap on the real geometry.
void cell_cap() { GLINTFX_CHECK_EQ(cells_cap(), std::size_t{4}); }

} // namespace

GLINTFX_TEST(nine_patch_check_c1_nan) { cell_nan(); }
GLINTFX_TEST(nine_patch_check_c2_infinite) { cell_infinite(); }
GLINTFX_TEST(nine_patch_check_c3_negative_size) { cell_negative(); }
GLINTFX_TEST(nine_patch_check_c4_minus_zero) { cell_minus_zero(); }
GLINTFX_TEST(nine_patch_check_c5_unknown_option) { cell_unknown_option(); }
GLINTFX_TEST(nine_patch_check_c6_to_c10_order) { cell_order(); }
GLINTFX_TEST(nine_patch_check_c11_cap) { cell_cap(); }
GLINTFX_TEST(nine_patch_check_table_102) { cell_table_102(); }
GLINTFX_TEST(nine_patch_check_reasons_switch) { cell_reasons_switch(); }
