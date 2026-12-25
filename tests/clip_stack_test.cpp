// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdint>
#include <limits>

#include <glintfx/core/rect.hpp>
#include <glintfx/draw2d/frame_2d_report.hpp>

#include "core/heap_c.hpp"
#include "draw2d/clip_rect.hpp"
#include "draw2d/clip_shape.hpp"
#include "draw2d/clip_stack.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// clip_stack_test.cpp - R2D-CLIP-RECT, slice C2: the stack of nested clips, the counted misuse and
// the index table of a segment. Every expected value is a literal written next to its arithmetic.
// Surface used throughout: 100 x 60 pixels.

namespace {

using glintfx::gltfx_rect_screen;
using glintfx::gltfx_vec2_screen;
using glintfx::draw2d::clip_box;
using glintfx::draw2d::clip_refusal;
using glintfx::draw2d::clip_stack;
using glintfx::draw2d::clip_stack_depth_ceiling;

constexpr std::int32_t k_width = 100;
constexpr std::int32_t k_height = 60;

gltfx_rect_screen rect(float x, float y, float w, float h) {
    return gltfx_rect_screen{gltfx_vec2_screen{x, y}, gltfx_vec2_screen{w, h}};
}

bool same_box(const clip_box &a, const clip_box &b) {
    return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h;
}

// Nested intersection: {10,5,20,7} then {0,0,15,60} gives x 10..14 (w 5) and y 5..11 (h 7).
void nested_intersection() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    stack.push(rect(10.0f, 5.0f, 20.0f, 7.0f));
    GLINTFX_CHECK(same_box(stack.current(), clip_box{10, 5, 20, 7}));
    stack.push(rect(0.0f, 0.0f, 15.0f, 60.0f));
    GLINTFX_CHECK(same_box(stack.current(), clip_box{10, 5, 5, 7}));
}

// A disjoint child is empty: x 50..59 does not meet x 10..14.
void disjoint_child_is_empty() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    stack.push(rect(10.0f, 5.0f, 5.0f, 7.0f));
    stack.push(rect(50.0f, 0.0f, 10.0f, 10.0f));
    GLINTFX_CHECK(glintfx::draw2d::is_empty_clip(stack.current()));
    GLINTFX_CHECK_EQ(stack.unbalanced(), 2u);
}

// Pop returns to each parent in turn, and the last pop returns to the whole surface.
void pop_restores_each_parent() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    stack.push(rect(10.0f, 5.0f, 20.0f, 7.0f));
    stack.push(rect(0.0f, 0.0f, 15.0f, 60.0f));
    stack.push(rect(50.0f, 0.0f, 10.0f, 10.0f));
    stack.pop();
    GLINTFX_CHECK(same_box(stack.current(), clip_box{10, 5, 5, 7}));
    stack.pop();
    GLINTFX_CHECK(same_box(stack.current(), clip_box{10, 5, 20, 7}));
    stack.pop();
    GLINTFX_CHECK(same_box(stack.current(), clip_box{0, 0, 100, 60}));
    GLINTFX_CHECK_EQ(stack.unbalanced(), 0u);
}

// Pop on an empty stack is a no-op that is counted.
void pop_on_empty_is_counted() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    stack.pop();
    GLINTFX_CHECK_EQ(stack.misuse().pop_on_empty, 1u);
    GLINTFX_CHECK(same_box(stack.current(), clip_box{0, 0, 100, 60}));
}

// Ceiling: 64 nested pushes with widths 99, 98, ..., 36 reach depth 64, whose clip is width 36.
// The 65th push (width 35) is held back and counted; while it is open everything is clipped; its
// pop restores the 64th clip (width 36), not the 63rd (width 37).
void depth_ceiling_is_counted_and_balanced() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    for (std::uint32_t level = 1; level <= clip_stack_depth_ceiling; ++level) {
        stack.push(rect(0.0f, 0.0f, static_cast<float>(100 - level), 60.0f));
    }
    GLINTFX_CHECK_EQ(stack.current().w, 36);
    stack.push(rect(0.0f, 0.0f, 35.0f, 60.0f));
    GLINTFX_CHECK_EQ(stack.misuse().depth_ceiling, 1u);
    GLINTFX_CHECK(glintfx::draw2d::is_empty_clip(stack.current()));
    GLINTFX_CHECK_EQ(stack.unbalanced(), 65u);
    stack.pop();
    GLINTFX_CHECK_EQ(stack.current().w, 36);
    GLINTFX_CHECK_EQ(stack.unbalanced(), 64u);
}

// An invalid push pushes the empty clip, is counted with its reason, and its pop restores the
// parent, so the stack stays balanced.
void invalid_push_is_empty_and_balanced() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    const float nan = std::numeric_limits<float>::quiet_NaN();
    stack.push(rect(nan, 0.0f, 5.0f, 5.0f));
    GLINTFX_CHECK_EQ(stack.misuse().invalid[static_cast<std::size_t>(clip_refusal::not_a_number)],
                     1u);
    GLINTFX_CHECK(glintfx::draw2d::is_empty_clip(stack.current()));
    stack.pop();
    GLINTFX_CHECK(same_box(stack.current(), clip_box{0, 0, 100, 60}));
    GLINTFX_CHECK_EQ(stack.unbalanced(), 0u);
}

// The negative size is counted under its own reason.
void negative_size_is_counted_by_reason() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    stack.push(rect(0.0f, 0.0f, -1.0f, 5.0f));
    GLINTFX_CHECK_EQ(stack.misuse().invalid[static_cast<std::size_t>(clip_refusal::negative_size)],
                     1u);
    GLINTFX_CHECK_EQ(stack.misuse().invalid[static_cast<std::size_t>(clip_refusal::infinite)], 0u);
}

// reset_frame empties the stack and the table, and clears the misuse of the frame before it.
void reset_frame_clears_everything() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    stack.push(rect(0.0f, 0.0f, 10.0f, 10.0f));
    stack.pop();
    stack.pop();
    stack.reset_frame(k_width, k_height);
    GLINTFX_CHECK_EQ(stack.misuse().pop_on_empty, 0u);
    GLINTFX_CHECK_EQ(stack.unbalanced(), 0u);
    GLINTFX_CHECK(same_box(stack.current(), clip_box{0, 0, 100, 60}));
}

// A segment boundary keeps the stack: the clip carries across a flush.
void segment_keeps_the_stack() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    stack.push(rect(10.0f, 5.0f, 20.0f, 7.0f));
    stack.begin_segment();
    GLINTFX_CHECK(same_box(stack.current(), clip_box{10, 5, 20, 7}));
    GLINTFX_CHECK_EQ(stack.unbalanced(), 1u);
}

// Index 0 is no clip; the first clip of a segment gets index 2, because index 1 is the reserved
// empty clip. The same unchanged clip gives the same index.
void index_is_stable_within_a_segment() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    GLINTFX_CHECK_EQ(stack.current_index(), 0u);
    stack.push(rect(10.0f, 5.0f, 20.0f, 7.0f));
    const std::uint32_t first = stack.current_index();
    GLINTFX_CHECK_EQ(first, 2u);
    GLINTFX_CHECK_EQ(stack.current_index(), first);
    stack.push(rect(0.0f, 0.0f, 15.0f, 60.0f));
    GLINTFX_CHECK(stack.current_index() != first);
}

// The empty clip, however it arises, is the reserved index 1.
void empty_clip_has_reserved_index() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    stack.push(rect(50.0f, 0.0f, 10.0f, 10.0f));
    stack.push(rect(10.0f, 0.0f, 5.0f, 5.0f));
    GLINTFX_CHECK_EQ(stack.current_index(), 1u);
}

// begin_segment voids the old indices: the table starts again, so the clip in force is index 2.
void begin_segment_restarts_the_table() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    stack.push(rect(10.0f, 5.0f, 20.0f, 7.0f));
    GLINTFX_CHECK_EQ(stack.current_index(), 2u);
    stack.push(rect(0.0f, 0.0f, 15.0f, 60.0f));
    GLINTFX_CHECK_EQ(stack.current_index(), 3u);
    stack.begin_segment();
    // The current clip is the first entry of the new table: index 2, not the old 3.
    GLINTFX_CHECK_EQ(stack.current_index(), 2u);
}

// The index of a clip is found again after a clip pushed later and popped: P, R, pop gives P's
// index back, not a new entry for P (the table is searched, not only its last entry).
void index_found_again_after_pop() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    stack.push(rect(10.0f, 5.0f, 20.0f, 7.0f));
    const std::uint32_t index_p = stack.current_index();
    GLINTFX_CHECK_EQ(index_p, 2u);
    stack.push(rect(0.0f, 0.0f, 15.0f, 60.0f));
    GLINTFX_CHECK_EQ(stack.current_index(), 3u);
    stack.pop();
    GLINTFX_CHECK_EQ(stack.current_index(), index_p);
}

// Alternating A and B a thousand times in a nested frame never fills the table: each clip keeps
// its index, and no new entry is spent on a clip already in the table.
void alternation_reuses_indices() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    stack.push(rect(0.0f, 0.0f, 50.0f, 50.0f));
    for (std::uint32_t round = 0; round < 1000; ++round) {
        stack.push(rect(10.0f, 5.0f, 20.0f, 7.0f));
        GLINTFX_CHECK_EQ(stack.current_index(), 2u);
        stack.pop();
        stack.push(rect(12.0f, 6.0f, 4.0f, 4.0f));
        GLINTFX_CHECK_EQ(stack.current_index(), 3u);
        stack.pop();
    }
}

// No limit on the distinct clips of a segment (R2D-CLIP-RECT D1): a 50 x 40 grid of 1 x 1 pixel
// clips, 2000 of them, one push and one pop each. Clip number i is the box at column i % 50 and row
// i / 50, and it is the (i + 2)-th clip of the segment: index 2 is the first one interned, index 1
// the reserved empty clip. Every expected box is a literal of the grid, not a value of the code.
// Then the first clip is pushed again after the table has grown: it is found, index 2, no new one.
void two_thousand_distinct_clips_keep_their_own_index() {
    constexpr std::uint32_t k_count = 2000;
    constexpr std::uint32_t k_columns = 50;
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    for (std::uint32_t i = 0; i < k_count; ++i) {
        const std::uint32_t column = i % k_columns;
        const std::uint32_t row = i / k_columns;
        stack.push(rect(static_cast<float>(column), static_cast<float>(row), 1.0f, 1.0f));
        GLINTFX_CHECK_EQ(stack.current_index(), i + 2u);
        GLINTFX_CHECK(
            same_box(stack.box_of(i + 2u), clip_box{static_cast<std::int32_t>(column),
                                                    static_cast<std::int32_t>(row), 1, 1}));
        stack.pop();
    }
    GLINTFX_CHECK_EQ(stack.refused_calls(), 0u);
    GLINTFX_CHECK_EQ(stack.refusals_in_frame(), 0u);
    stack.push(rect(0.0f, 0.0f, 1.0f, 1.0f));
    GLINTFX_CHECK_EQ(stack.current_index(), 2u);
    stack.pop();
}

// The allocator refuses the first block a segment asks for: the index is clip_index_unavailable,
// the misuse does not move (memory is not a refusal of the clip), and nothing is cached, so the
// same clip gets its index once the allocator answers again.
std::uint32_t g_fresh_blocks_allowed = 0;

void *refusing_reallocate(void *block, std::size_t bytes) noexcept {
    if (block == nullptr) {
        if (g_fresh_blocks_allowed == 0) {
            return nullptr;
        }
        --g_fresh_blocks_allowed;
    }
    return glintfx::heap_c::reallocate(block, bytes);
}

void release_block(void *block) noexcept { glintfx::heap_c::release(block); }

void refused_growth_is_unavailable_and_retried() {
    g_fresh_blocks_allowed = 0;
    clip_stack stack(glintfx::draw2d::batch_allocator{&refusing_reallocate, &release_block});
    stack.reset_frame(k_width, k_height);
    stack.push(rect(10.0f, 5.0f, 20.0f, 7.0f));
    GLINTFX_CHECK_EQ(stack.current_index(), glintfx::draw2d::clip_index_unavailable);
    GLINTFX_CHECK_EQ(stack.refused_calls(), 0u); // the push is valid: it is no refused call
    g_fresh_blocks_allowed = 2;                  // the entries block, then the lookup index
    GLINTFX_CHECK_EQ(stack.current_index(), 2u);
    GLINTFX_CHECK(same_box(stack.box_of(2u), clip_box{10, 5, 20, 7}));
    stack.pop();
}

} // namespace

GLINTFX_TEST(clip_stack_two_thousand_distinct_clips_keep_their_own_index) {
    two_thousand_distinct_clips_keep_their_own_index();
}
GLINTFX_TEST(clip_stack_refused_growth_is_unavailable_and_retried) {
    refused_growth_is_unavailable_and_retried();
}
GLINTFX_TEST(clip_stack_nested_intersection) { nested_intersection(); }
GLINTFX_TEST(clip_stack_disjoint_child_is_empty) { disjoint_child_is_empty(); }
GLINTFX_TEST(clip_stack_pop_restores_each_parent) { pop_restores_each_parent(); }
GLINTFX_TEST(clip_stack_pop_on_empty_is_counted) { pop_on_empty_is_counted(); }
GLINTFX_TEST(clip_stack_depth_ceiling_is_counted_and_balanced) {
    depth_ceiling_is_counted_and_balanced();
}
GLINTFX_TEST(clip_stack_invalid_push_is_empty_and_balanced) {
    invalid_push_is_empty_and_balanced();
}
GLINTFX_TEST(clip_stack_negative_size_is_counted_by_reason) {
    negative_size_is_counted_by_reason();
}
GLINTFX_TEST(clip_stack_reset_frame_clears_everything) { reset_frame_clears_everything(); }
GLINTFX_TEST(clip_stack_segment_keeps_the_stack) { segment_keeps_the_stack(); }
GLINTFX_TEST(clip_stack_index_is_stable_within_a_segment) { index_is_stable_within_a_segment(); }
GLINTFX_TEST(clip_stack_empty_clip_has_reserved_index) { empty_clip_has_reserved_index(); }
GLINTFX_TEST(clip_stack_begin_segment_restarts_the_table) { begin_segment_restarts_the_table(); }
GLINTFX_TEST(clip_stack_index_found_again_after_pop) { index_found_again_after_pop(); }
GLINTFX_TEST(clip_stack_alternation_reuses_indices) { alternation_reuses_indices(); }

// ---- R2D-CLIP-RECT C3a: the box behind an index, and the refused calls -----------------------
namespace {

// box_of() gives back the box an index names: 0 the whole surface, 1 the empty clip, 2 and up the
// interned boxes of the segment. Index 3 here is the LAST interned box (slot 2 = entry_count), so
// it must answer; an index past it is the empty clip (fail closed).
void box_of_gives_back_the_interned_box() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    stack.push(rect(10.0f, 5.0f, 20.0f, 7.0f));
    const std::uint32_t first = stack.current_index();
    stack.push(rect(0.0f, 0.0f, 15.0f, 60.0f));
    const std::uint32_t second = stack.current_index();
    GLINTFX_CHECK_EQ(first, std::uint32_t{2});
    GLINTFX_CHECK_EQ(second, std::uint32_t{3});
    GLINTFX_CHECK(same_box(stack.box_of(first), clip_box{10, 5, 20, 7}));
    GLINTFX_CHECK(same_box(stack.box_of(second), clip_box{10, 5, 5, 7}));
    GLINTFX_CHECK(same_box(stack.box_of(0), clip_box{0, 0, k_width, k_height}));
    GLINTFX_CHECK(same_box(stack.box_of(1), clip_box{}));
    GLINTFX_CHECK(same_box(stack.box_of(4), clip_box{}));
}

// The indices of the previous segment are void after begin_segment(): an old index is the empty
// clip, never a box of the new table.
void box_of_past_the_segment_is_empty() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    stack.push(rect(10.0f, 5.0f, 20.0f, 7.0f));
    const std::uint32_t old_index = stack.current_index();
    stack.begin_segment();
    GLINTFX_CHECK(same_box(stack.box_of(old_index), clip_box{}));
}

// Each refused CALL counts once: an invalid push, a push beyond the ceiling, a pop on an empty
// stack. An invalid push beyond the ceiling is ONE call, not two (C2 counts it twice in misuse).
void refused_calls_count_each_call_once() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    stack.push(rect(0.0f, 0.0f, -1.0f, 5.0f));
    GLINTFX_CHECK_EQ(stack.refused_calls(), std::uint32_t{1});
    stack.pop();
    GLINTFX_CHECK_EQ(stack.refused_calls(), std::uint32_t{1});
    stack.pop();
    GLINTFX_CHECK_EQ(stack.refused_calls(), std::uint32_t{2});
    for (std::uint32_t i = 0; i < clip_stack_depth_ceiling; ++i) {
        stack.push(rect(0.0f, 0.0f, 50.0f, 50.0f));
    }
    GLINTFX_CHECK_EQ(stack.refused_calls(), std::uint32_t{2});
    stack.push(rect(0.0f, 0.0f, -1.0f, 5.0f));
    GLINTFX_CHECK_EQ(stack.refused_calls(), std::uint32_t{3});
    stack.push(rect(0.0f, 0.0f, 50.0f, 50.0f));
    GLINTFX_CHECK_EQ(stack.refused_calls(), std::uint32_t{4});
    stack.reset_frame(k_width, k_height);
    GLINTFX_CHECK_EQ(stack.refused_calls(), std::uint32_t{0});
}

// R2D-CLIP-RECT C3b (L3 a; L2 A): the calls of a frame that the report counts, one per call. A
// push refused (invalid, or beyond the depth) is counted once, at the call. A push still open at
// the close counts only when it was accepted: its call was not refused, so it is not counted twice.
void invalid_push_then_pop_counts_one_and_names_the_value() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    stack.push(rect(0.0f, 0.0f, -1.0f, 5.0f));
    GLINTFX_CHECK_EQ(stack.refusals_in_frame(), std::uint32_t{1});
    GLINTFX_CHECK(stack.first_refusal() == glintfx::gltfx_clip_refusal::invalid_value);
    stack.pop();
    GLINTFX_CHECK_EQ(stack.refusals_in_frame(), std::uint32_t{1});
    GLINTFX_CHECK(stack.first_refusal() == glintfx::gltfx_clip_refusal::invalid_value);
}

void valid_push_left_open_counts_one_at_close() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    stack.push(rect(0.0f, 0.0f, 50.0f, 50.0f));
    stack.push(rect(0.0f, 0.0f, 20.0f, 20.0f));
    GLINTFX_CHECK_EQ(stack.refusals_in_frame(), std::uint32_t{2});
    GLINTFX_CHECK(stack.first_refusal() == glintfx::gltfx_clip_refusal::left_open);
}

void pop_on_empty_names_pop_on_empty() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    stack.pop();
    GLINTFX_CHECK_EQ(stack.refusals_in_frame(), std::uint32_t{1});
    GLINTFX_CHECK(stack.first_refusal() == glintfx::gltfx_clip_refusal::pop_on_empty);
}

void invalid_push_beyond_the_ceiling_counts_once_and_names_the_value() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    for (std::uint32_t i = 0; i < clip_stack_depth_ceiling; ++i) {
        stack.push(rect(0.0f, 0.0f, 50.0f, 50.0f));
    }
    GLINTFX_CHECK_EQ(stack.refusals_in_frame(), std::uint32_t{64});
    GLINTFX_CHECK(stack.first_refusal() == glintfx::gltfx_clip_refusal::left_open);
    stack.push(rect(0.0f, 0.0f, -1.0f, 5.0f));
    // 64 valid pushes still open (each counted once, at the close) + the one refused call, which is
    // counted once even though it is invalid AND beyond the ceiling.
    GLINTFX_CHECK_EQ(stack.refusals_in_frame(), std::uint32_t{65});
    stack.reset_frame(k_width, k_height);
    GLINTFX_CHECK_EQ(stack.refusals_in_frame(), std::uint32_t{0});
    GLINTFX_CHECK(stack.first_refusal() == glintfx::gltfx_clip_refusal::none);
}

// R2D-CLIP-SHAPE F2. A hard shape with one radius on every corner; its bounds are passed by the
// test as literals (the caller of push_shape takes them from clip_shape.cpp in production).
using glintfx::draw2d::clip_shape;
using glintfx::draw2d::clip_shape_corners;
using glintfx::draw2d::clip_shape_edge;
using glintfx::draw2d::clip_shape_extent;
using glintfx::draw2d::clip_shape_radius;

clip_shape rounded_hard(double x, double y, double w, double h, double radius) {
    clip_shape shape;
    shape.x = x;
    shape.y = y;
    shape.w = w;
    shape.h = h;
    const clip_shape_radius r{radius, radius};
    shape.corners = clip_shape_corners{r, r, r, r};
    shape.edge = clip_shape_edge::hard;
    return shape;
}

// The same rectangle with no radius and no turn: a plain hard rectangle.
clip_shape plain_hard(double x, double y, double w, double h) {
    return rounded_hard(x, y, w, h, 0.0);
}

// Shape then rect: one shape in the chain, and the table carries it by index.
void shape_then_rect_is_a_chain_of_one() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    stack.push_shape(rounded_hard(10.0, 10.0, 40.0, 30.0, 5.0),
                     clip_shape_extent{10.0, 10.0, 50.0, 40.0}, clip_refusal::none);
    stack.push(rect(0.0f, 0.0f, 50.0f, 50.0f));
    GLINTFX_CHECK_EQ(stack.chain_length(), std::uint32_t{1});
    const std::uint32_t index = stack.current_index();
    GLINTFX_CHECK(same_box(stack.box_of(index), clip_box{10, 10, 40, 30}));
    GLINTFX_CHECK_EQ(stack.chain_of(index).size(), std::size_t{1});
    GLINTFX_CHECK_EQ(stack.chain_of(index)[0].w, 40.0);
}

// Two shapes and a pop: the chain is the one shape left, and its index names that shape.
void two_shapes_and_a_pop_leave_a_chain_of_one() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    stack.push_shape(rounded_hard(10.0, 10.0, 40.0, 30.0, 5.0),
                     clip_shape_extent{10.0, 10.0, 50.0, 40.0}, clip_refusal::none);
    stack.push_shape(rounded_hard(20.0, 15.0, 30.0, 20.0, 3.0),
                     clip_shape_extent{20.0, 15.0, 50.0, 35.0}, clip_refusal::none);
    GLINTFX_CHECK_EQ(stack.chain_length(), std::uint32_t{2});
    stack.pop();
    GLINTFX_CHECK_EQ(stack.chain_length(), std::uint32_t{1});
    const std::uint32_t index = stack.current_index();
    GLINTFX_CHECK_EQ(stack.chain_of(index).size(), std::size_t{1});
    GLINTFX_CHECK_EQ(stack.chain_of(index)[0].x, 10.0);
}

// A shape whose box misses its parent's box is the empty clip, index 1.
void shape_missing_its_parent_is_the_empty_clip() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    stack.push(rect(0.0f, 0.0f, 10.0f, 10.0f));
    stack.push_shape(rounded_hard(50.0, 0.0, 10.0, 10.0, 2.0),
                     clip_shape_extent{50.0, 0.0, 60.0, 10.0}, clip_refusal::none);
    GLINTFX_CHECK_EQ(stack.current_index(), std::uint32_t{1});
}

// Same box, different chains: two indices. The unchanged clip keeps its one index.
void same_box_other_chain_gets_its_own_index() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    stack.push_shape(rounded_hard(10.0, 10.0, 40.0, 30.0, 5.0),
                     clip_shape_extent{10.0, 10.0, 50.0, 40.0}, clip_refusal::none);
    const std::uint32_t first = stack.current_index();
    GLINTFX_CHECK_EQ(first, std::uint32_t{2});
    GLINTFX_CHECK_EQ(stack.current_index(), first);
    stack.pop();
    stack.push_shape(rounded_hard(10.0, 10.0, 40.0, 30.0, 10.0),
                     clip_shape_extent{10.0, 10.0, 50.0, 40.0}, clip_refusal::none);
    const std::uint32_t second = stack.current_index();
    GLINTFX_CHECK_EQ(second, std::uint32_t{3});
    GLINTFX_CHECK(same_box(stack.box_of(first), clip_box{10, 10, 40, 30}));
    GLINTFX_CHECK(same_box(stack.box_of(second), clip_box{10, 10, 40, 30}));
}

// A hard shape with no turn and no radius takes the index of the equivalent rectangle.
void plain_hard_shape_has_the_index_of_its_rect() {
    clip_stack by_rect;
    by_rect.reset_frame(k_width, k_height);
    by_rect.push(rect(10.0f, 10.0f, 40.0f, 30.0f));
    clip_stack by_shape;
    by_shape.reset_frame(k_width, k_height);
    by_shape.push_shape(plain_hard(10.0, 10.0, 40.0, 30.0),
                        clip_shape_extent{10.0, 10.0, 50.0, 40.0}, clip_refusal::none);
    GLINTFX_CHECK_EQ(by_rect.current_index(), std::uint32_t{2});
    GLINTFX_CHECK_EQ(by_shape.current_index(), std::uint32_t{2});
    GLINTFX_CHECK_EQ(by_shape.chain_length(), std::uint32_t{0});
}

} // namespace

GLINTFX_TEST(clip_stack_shape_then_rect_is_a_chain_of_one) { shape_then_rect_is_a_chain_of_one(); }
GLINTFX_TEST(clip_stack_two_shapes_and_a_pop_leave_a_chain_of_one) {
    two_shapes_and_a_pop_leave_a_chain_of_one();
}
GLINTFX_TEST(clip_stack_shape_missing_its_parent_is_the_empty_clip) {
    shape_missing_its_parent_is_the_empty_clip();
}
GLINTFX_TEST(clip_stack_same_box_other_chain_gets_its_own_index) {
    same_box_other_chain_gets_its_own_index();
}
GLINTFX_TEST(clip_stack_plain_hard_shape_has_the_index_of_its_rect) {
    plain_hard_shape_has_the_index_of_its_rect();
}

GLINTFX_TEST(clip_stack_box_of_gives_back_the_interned_box) {
    box_of_gives_back_the_interned_box();
}
GLINTFX_TEST(clip_stack_box_of_past_the_segment_is_empty) { box_of_past_the_segment_is_empty(); }
GLINTFX_TEST(clip_stack_refused_calls_count_each_call_once) {
    refused_calls_count_each_call_once();
}

GLINTFX_TEST(clip_stack_invalid_push_then_pop_counts_one) {
    invalid_push_then_pop_counts_one_and_names_the_value();
}
GLINTFX_TEST(clip_stack_valid_push_left_open_counts_one_at_close) {
    valid_push_left_open_counts_one_at_close();
}
GLINTFX_TEST(clip_stack_pop_on_empty_names_it) { pop_on_empty_names_pop_on_empty(); }
GLINTFX_TEST(clip_stack_invalid_push_beyond_the_ceiling_counts_once) {
    invalid_push_beyond_the_ceiling_counts_once_and_names_the_value();
}
