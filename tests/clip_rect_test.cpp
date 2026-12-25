// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>

#include <glintfx/core/rect.hpp>

#include "draw2d/clip_rect.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// clip_rect_test.cpp - R2D-CLIP-RECT, slice C1: the pixel atoms of a rectangular clip. Every
// expected value is a literal written next to its arithmetic, never a call into the code under
// test. Surface used throughout: 100 x 60 pixels.

namespace {

using glintfx::gltfx_rect_screen;
using glintfx::gltfx_vec2_screen;
using glintfx::draw2d::clip_box;
using glintfx::draw2d::clip_refusal;
using glintfx::draw2d::clip_scissor;
using glintfx::draw2d::clip_snap;

constexpr std::int32_t k_width = 100;
constexpr std::int32_t k_height = 60;

gltfx_rect_screen rect(float x, float y, float w, float h) {
    return gltfx_rect_screen{gltfx_vec2_screen{x, y}, gltfx_vec2_screen{w, h}};
}

bool same_box(const clip_box &a, const clip_box &b) {
    return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h;
}

clip_snap snap(float x, float y, float w, float h) {
    return glintfx::draw2d::snap_rect_to_pixels(rect(x, y, w, h), k_width, k_height);
}

// Half-pixel edges: a pixel is inside when its centre is inside. Left edge 2.49 starts at column 2
// (its centre 2.5 is >= 2.49); 2.5 also starts at column 2 (2.5 >= 2.5); 2.51 starts at column 3
// (column 2's centre 2.5 is < 2.51).
void left_edge_half_pixel() {
    GLINTFX_CHECK_EQ(snap(2.49f, 0.0f, 3.0f, 1.0f).box.x, 2);
    GLINTFX_CHECK_EQ(snap(2.5f, 0.0f, 3.0f, 1.0f).box.x, 2);
    GLINTFX_CHECK_EQ(snap(2.51f, 0.0f, 3.0f, 1.0f).box.x, 3);
}

// Right edge: width 2.5 ends before column 2 (its centre 2.5 is not < 2.5); width 2.51 covers it.
void right_edge_half_pixel() {
    GLINTFX_CHECK_EQ(snap(0.0f, 0.0f, 2.5f, 1.0f).box.w, 2);
    GLINTFX_CHECK_EQ(snap(0.0f, 0.0f, 2.51f, 1.0f).box.w, 3);
}

// Two clips sharing the edge at 3.5 tile the 7-pixel row 0..6 with no gap and no overlap:
// A covers columns 0,1,2 (3 pixels); B covers columns 3,4,5,6 (4 pixels); 3 + 4 = 7.
void adjacent_clips_tile_exactly() {
    const clip_box a = snap(0.0f, 0.0f, 3.5f, 1.0f).box;
    const clip_box b = snap(3.5f, 0.0f, 3.5f, 1.0f).box;
    GLINTFX_CHECK_EQ(a.x, 0);
    GLINTFX_CHECK_EQ(a.w, 3);
    GLINTFX_CHECK_EQ(b.x, 3);
    GLINTFX_CHECK_EQ(b.w, 4);
    GLINTFX_CHECK_EQ(a.x + a.w, b.x);
    // The count is measured by sweeping the 7 columns, not read from the literals above.
    int in_a = 0;
    int in_b = 0;
    int in_both = 0;
    int in_none = 0;
    for (std::int32_t col = 0; col < 7; ++col) {
        const bool covered_a = col >= a.x && col < a.x + a.w;
        const bool covered_b = col >= b.x && col < b.x + b.w;
        in_a += covered_a ? 1 : 0;
        in_b += covered_b ? 1 : 0;
        in_both += (covered_a && covered_b) ? 1 : 0;
        in_none += (!covered_a && !covered_b) ? 1 : 0;
    }
    std::printf("[COUNT] tiling 7 px: a=%d b=%d both=%d none=%d\n", in_a, in_b, in_both, in_none);
    GLINTFX_CHECK_EQ(in_both, 0);
    GLINTFX_CHECK_EQ(in_none, 0);
    GLINTFX_CHECK_EQ(in_a + in_b, 7);
}

// A rectangle larger than the surface is clamped to it: {0,0,100,60}.
void larger_than_surface_is_clamped() {
    const clip_box box = snap(-50.0f, -20.0f, 300.0f, 200.0f).box;
    GLINTFX_CHECK(same_box(box, clip_box{0, 0, 100, 60}));
}

// A rectangle entirely off the surface is empty, with no refusal.
void fully_off_surface_is_empty() {
    const clip_snap result = snap(120.0f, 5.0f, 10.0f, 10.0f);
    GLINTFX_CHECK(glintfx::draw2d::is_empty_clip(result.box));
    GLINTFX_CHECK(result.refusal == clip_refusal::none);
}

// Zero width, zero height and negative zero size are empty, not refused.
void zero_and_minus_zero_size_are_empty() {
    GLINTFX_CHECK(glintfx::draw2d::is_empty_clip(snap(10.0f, 10.0f, 0.0f, 5.0f).box));
    GLINTFX_CHECK(glintfx::draw2d::is_empty_clip(snap(10.0f, 10.0f, 5.0f, 0.0f).box));
    const clip_snap minus_zero = snap(10.0f, 10.0f, -0.0f, 5.0f);
    GLINTFX_CHECK(glintfx::draw2d::is_empty_clip(minus_zero.box));
    GLINTFX_CHECK(minus_zero.refusal == clip_refusal::none);
}

// The GL box flips y: on a 100 x 60 surface, {10,5,20,7} has its bottom at 5 + 7 = 12 from the
// top, so from the bottom it starts at 60 - 12 = 48. Expected {10,48,20,7}.
void scissor_flips_y_on_asymmetric_rect() {
    const clip_box box{10, 5, 20, 7};
    const clip_scissor gl = glintfx::draw2d::to_gl_scissor(box, k_height);
    GLINTFX_CHECK_EQ(gl.x, 10);
    GLINTFX_CHECK_EQ(gl.y, 48);
    GLINTFX_CHECK_EQ(gl.w, 20);
    GLINTFX_CHECK_EQ(gl.h, 7);
}

void empty_box_becomes_empty_scissor() {
    const clip_scissor gl = glintfx::draw2d::to_gl_scissor(clip_box{0, 0, 0, 0}, k_height);
    GLINTFX_CHECK(gl.w == 0 && gl.h == 0);
}

// Refusals: each returns the empty box and names its reason.
void nan_is_refused() {
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const clip_snap result = snap(nan, 0.0f, 5.0f, 5.0f);
    GLINTFX_CHECK(result.refusal == clip_refusal::not_a_number);
    GLINTFX_CHECK(glintfx::draw2d::is_empty_clip(result.box));
}

void infinite_is_refused() {
    const float inf = std::numeric_limits<float>::infinity();
    const clip_snap result = snap(0.0f, 0.0f, inf, 5.0f);
    GLINTFX_CHECK(result.refusal == clip_refusal::infinite);
    GLINTFX_CHECK(glintfx::draw2d::is_empty_clip(result.box));
}

void negative_size_is_refused() {
    const clip_snap result = snap(0.0f, 0.0f, -1.0f, 5.0f);
    GLINTFX_CHECK(result.refusal == clip_refusal::negative_size);
    GLINTFX_CHECK(glintfx::draw2d::is_empty_clip(result.box));
}

// Order of the checks: NaN first. A NaN in x together with an infinity in w is not_a_number.
void nan_wins_over_infinity() {
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();
    GLINTFX_CHECK(snap(nan, 0.0f, inf, 5.0f).refusal == clip_refusal::not_a_number);
}

// Float sum overflow: 3.0e38 + 3.0e38 is infinite in float but 6.0e38 in double. Its far edge
// is clamped, the rectangle starts past the surface, so the result is empty with NO refusal.
void float_overflow_sum_stays_finite() {
    const clip_snap result = snap(3.0e38f, 0.0f, 3.0e38f, 1.0f);
    GLINTFX_CHECK(result.refusal == clip_refusal::none);
    GLINTFX_CHECK(glintfx::draw2d::is_empty_clip(result.box));
}

// A huge finite negative corner is clamped before any int cast: -3.0e38 + 3.4e38 = 4.0e37 far
// edge, clamped to the surface width 100, from the left edge clamped to 0. Expected x 0, w 100.
void huge_finite_is_clamped_without_overflow() {
    const clip_box box = snap(-3.0e38f, 0.0f, 3.4e38f, 1.0f).box;
    GLINTFX_CHECK_EQ(box.x, 0);
    GLINTFX_CHECK_EQ(box.w, 100);
}

// Intersection in integer space: {0,0,10,10} and {5,5,10,10} overlap in {5,5,5,5}.
void intersect_overlap() {
    const clip_box box =
        glintfx::draw2d::intersect_clip(clip_box{0, 0, 10, 10}, clip_box{5, 5, 10, 10});
    GLINTFX_CHECK(same_box(box, clip_box{5, 5, 5, 5}));
}

// Disjoint boxes do not meet: the result is the canonical empty box.
void intersect_disjoint_is_empty() {
    const clip_box box =
        glintfx::draw2d::intersect_clip(clip_box{0, 0, 10, 10}, clip_box{20, 20, 5, 5});
    GLINTFX_CHECK(glintfx::draw2d::is_empty_clip(box));
    GLINTFX_CHECK(same_box(box, clip_box{0, 0, 0, 0}));
}

void surface_box_is_whole_surface() {
    GLINTFX_CHECK(same_box(glintfx::draw2d::surface_clip_box(100, 60), clip_box{0, 0, 100, 60}));
}

} // namespace

GLINTFX_TEST(clip_rect_left_edge_half_pixel) { left_edge_half_pixel(); }
GLINTFX_TEST(clip_rect_right_edge_half_pixel) { right_edge_half_pixel(); }
GLINTFX_TEST(clip_rect_adjacent_clips_tile_exactly) { adjacent_clips_tile_exactly(); }
GLINTFX_TEST(clip_rect_larger_than_surface_is_clamped) { larger_than_surface_is_clamped(); }
GLINTFX_TEST(clip_rect_fully_off_surface_is_empty) { fully_off_surface_is_empty(); }
GLINTFX_TEST(clip_rect_zero_and_minus_zero_size_are_empty) { zero_and_minus_zero_size_are_empty(); }
GLINTFX_TEST(clip_rect_scissor_flips_y_on_asymmetric_rect) { scissor_flips_y_on_asymmetric_rect(); }
GLINTFX_TEST(clip_rect_empty_box_becomes_empty_scissor) { empty_box_becomes_empty_scissor(); }
GLINTFX_TEST(clip_rect_nan_is_refused) { nan_is_refused(); }
GLINTFX_TEST(clip_rect_infinite_is_refused) { infinite_is_refused(); }
GLINTFX_TEST(clip_rect_negative_size_is_refused) { negative_size_is_refused(); }
GLINTFX_TEST(clip_rect_nan_wins_over_infinity) { nan_wins_over_infinity(); }
GLINTFX_TEST(clip_rect_float_overflow_sum_stays_finite) { float_overflow_sum_stays_finite(); }
GLINTFX_TEST(clip_rect_huge_finite_is_clamped_without_overflow) {
    huge_finite_is_clamped_without_overflow();
}
GLINTFX_TEST(clip_rect_intersect_overlap) { intersect_overlap(); }
GLINTFX_TEST(clip_rect_intersect_disjoint_is_empty) { intersect_disjoint_is_empty(); }
GLINTFX_TEST(clip_rect_surface_box_is_whole_surface) { surface_box_is_whole_surface(); }
