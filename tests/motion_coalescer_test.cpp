// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <optional>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_fact.hpp"
#include "platform/input/motion_coalescer.hpp"

// motion_coalescer_test.cpp - atom 8 of INPUT-SEQUENCE-CORE (promise I8). Contract under test:
// absorb() of a move with an open chain replaces the pending move and answers true; break_chain()
// closes the chain (the step calls it for every other event and at the end of the step);
// take_pending() hands the pending move out and clears it.

using glintfx::input_fact;
using glintfx::input_fact_kind;
using glintfx::motion_coalescer;

namespace {

input_fact move_to(float x, float y) {
    input_fact fact{};
    fact.kind = input_fact_kind::mouse_moved;
    fact.pixel_position = {x, y};
    return fact;
}

// Takes the pending move and checks that there is one before reading it.
float taken_x(motion_coalescer &coalescer) {
    const std::optional<input_fact> pending = coalescer.take_pending();
    GLINTFX_CHECK(pending.has_value());
    return pending.has_value() ? pending->pixel_position.x : -1.0F;
}

} // namespace

GLINTFX_TEST(two_moves_with_no_event_between_become_one_with_the_last_position) {
    motion_coalescer coalescer;
    GLINTFX_CHECK(!coalescer.absorb(move_to(10, 10)));
    GLINTFX_CHECK(coalescer.absorb(move_to(20, 30)));
    const std::optional<input_fact> pending = coalescer.take_pending();
    GLINTFX_CHECK(pending.has_value());
    GLINTFX_CHECK(pending.has_value() && pending->pixel_position.x == 20.0F);
    GLINTFX_CHECK(pending.has_value() && pending->pixel_position.y == 30.0F);
}

GLINTFX_TEST(motion_never_merges_across_pointer_entered_or_pointer_left) {
    motion_coalescer coalescer;
    GLINTFX_CHECK(!coalescer.absorb(move_to(1, 1)));
    coalescer.break_chain(); // the pointer entered or left between the two moves
    GLINTFX_CHECK(taken_x(coalescer) == 1.0F);
    GLINTFX_CHECK(!coalescer.absorb(move_to(2, 2)));
    GLINTFX_CHECK(taken_x(coalescer) == 2.0F);
}

GLINTFX_TEST(motion_never_merges_across_a_key_a_wheel_or_a_button_event) {
    motion_coalescer coalescer;
    GLINTFX_CHECK(!coalescer.absorb(move_to(5, 5)));
    coalescer.break_chain(); // a key, a wheel step or a button came between the moves
    GLINTFX_CHECK(taken_x(coalescer) == 5.0F);
    GLINTFX_CHECK(!coalescer.absorb(move_to(6, 6)));
    GLINTFX_CHECK(taken_x(coalescer) == 6.0F);
}

GLINTFX_TEST(motion_never_merges_across_a_step_boundary) {
    motion_coalescer coalescer;
    GLINTFX_CHECK(!coalescer.absorb(move_to(7, 7)));
    coalescer.break_chain(); // the step closed
    GLINTFX_CHECK(taken_x(coalescer) == 7.0F);
    GLINTFX_CHECK(!coalescer.absorb(move_to(8, 8)));
    GLINTFX_CHECK(taken_x(coalescer) == 8.0F);
}
