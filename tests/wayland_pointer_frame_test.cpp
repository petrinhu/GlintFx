// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_fact.hpp"
#include "platform/wayland/pointer_frame.hpp"

// wayland_pointer_frame_test.cpp - WL-POINTER atom 8 (ordem-wl-entrada.md section 2.2):
// the facts of one wl_pointer group, in arrival order, until its frame event. Sixteen
// fixed places; a full frame refuses the next fact and keeps what it has.

namespace {

glintfx::input_fact fact_of(glintfx::input_fact_kind kind) {
    glintfx::input_fact fact{};
    fact.kind = kind;
    return fact;
}

} // namespace

GLINTFX_TEST(a_button_and_a_move_leave_together_and_in_order) {
    glintfx::platform::pointer_frame frame;

    GLINTFX_CHECK(frame.add(fact_of(glintfx::input_fact_kind::mouse_button_pressed)));
    GLINTFX_CHECK(frame.add(fact_of(glintfx::input_fact_kind::mouse_moved)));

    const auto facts = frame.facts();
    GLINTFX_CHECK(facts.size() == 2);
    GLINTFX_CHECK(facts[0].kind == glintfx::input_fact_kind::mouse_button_pressed);
    GLINTFX_CHECK(facts[1].kind == glintfx::input_fact_kind::mouse_moved);
}

GLINTFX_TEST(a_full_frame_loses_nothing_and_refuses_the_next_fact) {
    glintfx::platform::pointer_frame frame;
    for (std::size_t i = 0; i < glintfx::platform::pointer_frame::k_capacity; ++i) {
        GLINTFX_CHECK(frame.add(fact_of(glintfx::input_fact_kind::mouse_moved)));
    }

    GLINTFX_CHECK(!frame.add(fact_of(glintfx::input_fact_kind::wheel_scrolled)));
    GLINTFX_CHECK(frame.facts().size() == glintfx::platform::pointer_frame::k_capacity);
    GLINTFX_CHECK(frame.facts().back().kind == glintfx::input_fact_kind::mouse_moved);
}

GLINTFX_TEST(clear_empties_the_frame) {
    glintfx::platform::pointer_frame frame;
    GLINTFX_CHECK(frame.add(fact_of(glintfx::input_fact_kind::mouse_entered)));

    frame.clear();

    GLINTFX_CHECK(frame.facts().empty());
}
