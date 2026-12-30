// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

#include "draw2d/clip_shape.hpp"
#include "draw2d/clip_shape_buffer.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// clip_shape_buffer_test.cpp - R2D-CLIP-SHAPE, slice F3a: the CPU side of the uniform block. Every
// expected value is a literal, or a hand computation written next to it from the geometry of the
// shape, never from the packing code (GL-20). Surface used: 100 x 60 pixels.

namespace {

using glintfx::draw2d::clip_block;
using glintfx::draw2d::clip_block_fill;
using glintfx::draw2d::clip_block_shape;
using glintfx::draw2d::clip_shape;
using glintfx::draw2d::clip_shape_corners;
using glintfx::draw2d::clip_shape_edge;
using glintfx::draw2d::clip_shape_radius;

constexpr double k_tolerance = 1e-5;
constexpr double k_surface_w = 100.0;
constexpr double k_surface_h = 60.0;

bool near(double a, double b) { return std::fabs(a - b) <= k_tolerance; }

clip_shape plain_rect(double x, double y, double w, double h, clip_shape_edge edge) {
    clip_shape s{};
    s.x = x;
    s.y = y;
    s.w = w;
    s.h = h;
    s.edge = edge;
    return s;
}

// --- Layout: the offsets are fixed by the std140 order of the four vec4 of each shape. ---

void layout_offsets_are_the_std140_order() {
    GLINTFX_CHECK(sizeof(clip_block) == 4112);
    GLINTFX_CHECK(sizeof(clip_block_shape) == 64);
    GLINTFX_CHECK(offsetof(clip_block, shapes) == 16);
    GLINTFX_CHECK(offsetof(clip_block_shape, centre_x) == 0);
    GLINTFX_CHECK(offsetof(clip_block_shape, hard) == 24);
    GLINTFX_CHECK(offsetof(clip_block_shape, top_left_rx) == 32);
    GLINTFX_CHECK(offsetof(clip_block_shape, bottom_right_rx) == 48);
    GLINTFX_CHECK(offsetof(clip_block_shape, bottom_left_ry) == 60);
}

// --- An empty chain packs to a count of zero and is accepted. ---

void empty_chain_packs_to_zero() {
    clip_block block{};
    block.count = 7;
    GLINTFX_CHECK(clip_block_fill(std::span<const clip_shape>{}, k_surface_w, k_surface_h, block));
    GLINTFX_CHECK(block.count == 0);
}

// --- A hard rectangle at (10, 20) of 100 x 60, no turn, square corners: centre (10 + 50, 20 + 30),
//     half size (50, 30), cos 1, sin 0, hard 1, every radius 0. ---

void hard_rect_packs_centre_and_half_size() {
    const clip_shape s = plain_rect(10.0, 20.0, 100.0, 60.0, clip_shape_edge::hard);
    std::vector<clip_shape> chain{s};
    clip_block block{};
    GLINTFX_CHECK(clip_block_fill(chain, 1000.0, 1000.0, block));
    GLINTFX_CHECK(block.count == 1);
    const clip_block_shape &p = block.shapes[0];
    GLINTFX_CHECK(near(p.centre_x, 60.0));
    GLINTFX_CHECK(near(p.centre_y, 50.0));
    GLINTFX_CHECK(near(p.half_w, 50.0));
    GLINTFX_CHECK(near(p.half_h, 30.0));
    GLINTFX_CHECK(near(p.cos_turn, 1.0));
    GLINTFX_CHECK(near(p.sin_turn, 0.0));
    GLINTFX_CHECK(near(p.hard, 1.0));
    GLINTFX_CHECK(near(p.top_left_rx, 0.0));
    GLINTFX_CHECK(near(p.bottom_left_ry, 0.0));
}

// --- A smooth edge packs hard = 0: a value-initialised shape is smooth (§0 of the plan). ---

void smooth_edge_packs_hard_zero() {
    std::vector<clip_shape> chain{plain_rect(0.0, 0.0, 10.0, 10.0, clip_shape_edge::smooth)};
    clip_block block{};
    GLINTFX_CHECK(clip_block_fill(chain, k_surface_w, k_surface_h, block));
    GLINTFX_CHECK(near(block.shapes[0].hard, 0.0));
}

// --- A turn of 90 degrees about the centre (50, 30): cos 0, sin 1; the centre does not move. ---

void ninety_degree_turn_packs_cos_and_sin() {
    clip_shape s = plain_rect(0.0, 0.0, 100.0, 60.0, clip_shape_edge::hard);
    s.turn_radians = 1.57079632679489661923;
    std::vector<clip_shape> chain{s};
    clip_block block{};
    GLINTFX_CHECK(clip_block_fill(chain, k_surface_w, k_surface_h, block));
    GLINTFX_CHECK(near(block.shapes[0].centre_x, 50.0));
    GLINTFX_CHECK(near(block.shapes[0].centre_y, 30.0));
    GLINTFX_CHECK(near(block.shapes[0].cos_turn, 0.0));
    GLINTFX_CHECK(near(block.shapes[0].sin_turn, 1.0));
}

// --- A top left corner of radius (10, 20) on a 100 x 60 rectangle: the CSS sums are 10 <= 100 and
//     20 <= 60, so nothing is scaled and the radii are written as given. ---

void corner_radii_are_written_without_scaling() {
    clip_shape s = plain_rect(0.0, 0.0, 100.0, 60.0, clip_shape_edge::hard);
    s.corners = clip_shape_corners{clip_shape_radius{.rx = 10.0, .ry = 20.0}, {}, {}, {}};
    std::vector<clip_shape> chain{s};
    clip_block block{};
    GLINTFX_CHECK(clip_block_fill(chain, k_surface_w, k_surface_h, block));
    GLINTFX_CHECK(near(block.shapes[0].top_left_rx, 10.0));
    GLINTFX_CHECK(near(block.shapes[0].top_left_ry, 20.0));
    GLINTFX_CHECK(near(block.shapes[0].top_right_rx, 0.0));
    GLINTFX_CHECK(near(block.shapes[0].bottom_left_ry, 0.0));
}

// --- Order is the push order: the first shape of the chain is shapes[0]. ---

void chain_keeps_push_order() {
    std::vector<clip_shape> chain{
        plain_rect(0.0, 0.0, 10.0, 10.0, clip_shape_edge::smooth), // centre (5, 5)
        plain_rect(20.0, 0.0, 10.0, 10.0, clip_shape_edge::hard),  // centre (25, 5)
    };
    clip_block block{};
    GLINTFX_CHECK(clip_block_fill(chain, k_surface_w, k_surface_h, block));
    GLINTFX_CHECK(block.count == 2);
    GLINTFX_CHECK(near(block.shapes[0].centre_x, 5.0));
    GLINTFX_CHECK(near(block.shapes[0].hard, 0.0));
    GLINTFX_CHECK(near(block.shapes[1].centre_x, 25.0));
    GLINTFX_CHECK(near(block.shapes[1].hard, 1.0));
}

// --- Refusals: 65 shapes (past the 64 of the block), a NaN shape, and a shape beyond the limit of
//     the reduction (centre at 3e6 px, above 2^21 px) each refuse the whole chain with count 0. ---

void refuses_more_than_sixty_four_shapes() {
    std::vector<clip_shape> chain(65, plain_rect(0.0, 0.0, 10.0, 10.0, clip_shape_edge::hard));
    clip_block block{};
    block.count = 9;
    GLINTFX_CHECK(!clip_block_fill(chain, k_surface_w, k_surface_h, block));
    GLINTFX_CHECK(block.count == 0);
}

void refuses_an_invalid_shape() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    std::vector<clip_shape> chain{plain_rect(nan, 0.0, 10.0, 10.0, clip_shape_edge::hard)};
    clip_block block{};
    GLINTFX_CHECK(!clip_block_fill(chain, k_surface_w, k_surface_h, block));
    GLINTFX_CHECK(block.count == 0);
}

void refuses_a_shape_the_reduction_cannot_bring_home() {
    clip_shape s = plain_rect(3.0e6, 0.0, 10.0, 10.0, clip_shape_edge::hard);
    s.turn_radians = 0.5;
    std::vector<clip_shape> chain{s};
    clip_block block{};
    GLINTFX_CHECK(!clip_block_fill(chain, k_surface_w, k_surface_h, block));
    GLINTFX_CHECK(block.count == 0);
}

} // namespace

GLINTFX_TEST(clip_shape_buffer_layout_offsets) { layout_offsets_are_the_std140_order(); }
GLINTFX_TEST(clip_shape_buffer_empty_chain) { empty_chain_packs_to_zero(); }
GLINTFX_TEST(clip_shape_buffer_hard_rect) { hard_rect_packs_centre_and_half_size(); }
GLINTFX_TEST(clip_shape_buffer_smooth_edge) { smooth_edge_packs_hard_zero(); }
GLINTFX_TEST(clip_shape_buffer_quarter_turn) { ninety_degree_turn_packs_cos_and_sin(); }
GLINTFX_TEST(clip_shape_buffer_corner_radii) { corner_radii_are_written_without_scaling(); }
GLINTFX_TEST(clip_shape_buffer_push_order) { chain_keeps_push_order(); }
GLINTFX_TEST(clip_shape_buffer_refuses_sixty_five) { refuses_more_than_sixty_four_shapes(); }
GLINTFX_TEST(clip_shape_buffer_refuses_invalid) { refuses_an_invalid_shape(); }
GLINTFX_TEST(clip_shape_buffer_refuses_unreducible) {
    refuses_a_shape_the_reduction_cannot_bring_home();
}
