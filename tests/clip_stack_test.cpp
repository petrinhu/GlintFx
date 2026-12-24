// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cstddef>
#include <cstdint>
#include <limits>

#include <glintfx/core/rect.hpp>
#include <glintfx/draw2d/frame_2d_report.hpp>

#include "draw2d/clip_rect.hpp"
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
    GLINTFX_CHECK_EQ(stack.misuse().table_full, 0u);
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
    GLINTFX_CHECK_EQ(stack.misuse().table_full, 0u);
}

// Table full: 1024 entries, one of them the reserved empty clip, so 1023 free. Each of the 1100
// iterations is a DISTINCT clip (x = i % 100, height = 1 + i / 100), so none is found in the
// table; the 77 beyond the 1023 free ones (1100 - 1023) are refused as the empty clip (index 1).
void table_full_is_counted_and_fails_closed() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    std::uint32_t last_index = 0;
    for (std::uint32_t i = 0; i < 1100; ++i) {
        const std::uint32_t column = i % 100;
        const std::uint32_t band = i / 100;
        const float height = static_cast<float>(1 + band);
        stack.push(rect(static_cast<float>(column), 0.0f, 1.0f, height));
        last_index = stack.current_index();
        stack.pop();
    }
    GLINTFX_CHECK_EQ(stack.misuse().table_full, 77u);
    GLINTFX_CHECK_EQ(last_index, 1u);
}

} // namespace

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
GLINTFX_TEST(clip_stack_table_full_is_counted_and_fails_closed) {
    table_full_is_counted_and_fails_closed();
}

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

void a_full_table_is_counted_per_clip_without_a_slot() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    // 1023 usable slots (index 1 is the empty clip); 1100 distinct clips, one at a time: 77 find no
    // slot, and each is counted once.
    for (std::uint32_t i = 0; i < 1100; ++i) {
        const float w = 1.0f + static_cast<float>(i % 97);
        const auto row = static_cast<std::uint32_t>(i / 97U);
        const float h = 1.0f + static_cast<float>(row);
        stack.push(rect(0.0f, 0.0f, w, h));
        (void)stack.current_index();
        stack.pop();
    }
    GLINTFX_CHECK_EQ(stack.misuse().table_full, std::uint32_t{77});
    GLINTFX_CHECK_EQ(stack.refusals_in_frame(), std::uint32_t{77});
    GLINTFX_CHECK(stack.first_refusal() == glintfx::gltfx_clip_refusal::table_full);
}

// Fills the segment's table with 1023 distinct clips (width 1, distinct height and column), one
// push and one pop each: afterwards the table is full and no clip of it counts as a refusal.
void fill_table_to_capacity(clip_stack &stack) {
    for (std::uint32_t i = 0; i < 1023; ++i) {
        const std::uint32_t column = i % 100;
        const std::uint32_t band = i / 100;
        stack.push(rect(static_cast<float>(column), 0.0f, 1.0f, static_cast<float>(1 + band)));
        (void)stack.current_index();
        stack.pop();
    }
}

// The contract of table_full: one count per PUSH, not per lookup. A and B are new clips, so each
// finds no slot and counts once; a pop back to A and a flush do not count them again.
void table_full_counts_once_per_push() {
    clip_stack stack;
    stack.reset_frame(k_width, k_height);
    fill_table_to_capacity(stack);
    GLINTFX_CHECK_EQ(stack.misuse().table_full, 0u);

    stack.push(rect(0.0f, 0.0f, 7.0f, 7.0f)); // A
    GLINTFX_CHECK_EQ(stack.current_index(), 1u);
    stack.push(rect(0.0f, 0.0f, 8.0f, 8.0f)); // B
    GLINTFX_CHECK_EQ(stack.current_index(), 1u);
    stack.pop(); // back to A
    GLINTFX_CHECK_EQ(stack.current_index(), 1u);
    GLINTFX_CHECK_EQ(stack.misuse().table_full, 2u);
    GLINTFX_CHECK_EQ(stack.refusals_in_frame(), 2u); // A is still open: it is not left_open again

    stack.begin_segment(); // a flush between two draws under the same push
    GLINTFX_CHECK_EQ(stack.current_index(), 1u);
    GLINTFX_CHECK_EQ(stack.misuse().table_full, 2u);
    GLINTFX_CHECK_EQ(stack.refusals_in_frame(), 2u);
    GLINTFX_CHECK(stack.first_refusal() == glintfx::gltfx_clip_refusal::table_full);
}

} // namespace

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
GLINTFX_TEST(clip_stack_a_full_table_is_counted_per_clip) {
    a_full_table_is_counted_per_clip_without_a_slot();
}
GLINTFX_TEST(clip_stack_table_full_counts_once_per_push) { table_full_counts_once_per_push(); }
