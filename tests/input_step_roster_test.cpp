// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>

#include "glintfx/core/time.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_open_loop.hpp"
#include "platform/input/input_step_roster.hpp"

// The roster is an object owned by the display: two rosters share no state, and each test
// builds its own.

using glintfx::gltfx_time_point;
using glintfx::input_open_loop;
using glintfx::input_step_member;
using glintfx::input_step_roster;

namespace {

constexpr gltfx_time_point k_now{0};

struct fake_window {
    int closed = 0;
    input_step_member member{};
    // When set, closing this window also leaves the roster, as a real window does.
    input_step_roster *leave_on_close = nullptr;
};

void count_close(void *context, gltfx_time_point) noexcept {
    auto *window = static_cast<fake_window *>(context);
    window->closed += 1;
    if (window->leave_on_close != nullptr) {
        window->leave_on_close->leave(window->member);
    }
}

void attach(input_step_roster &roster, fake_window &window) noexcept {
    window.member.context = &window;
    window.member.close = &count_close;
    roster.join(window.member);
}

} // namespace

GLINTFX_TEST(only_the_window_that_stepped_closes_among_windows_with_loops) {
    input_step_roster roster;
    fake_window a;
    fake_window b;
    fake_window c;
    attach(roster, a);
    attach(roster, b);
    attach(roster, c);
    a.member.open_loops = 1;
    c.member.open_loops = 1;

    roster.close_after_step_of(a.member, k_now);

    GLINTFX_CHECK(a.closed == 1);
    GLINTFX_CHECK(b.closed == 1);
    GLINTFX_CHECK(c.closed == 0);
}

GLINTFX_TEST(a_window_without_a_loop_closes_with_every_foreign_step) {
    input_step_roster roster;
    fake_window a;
    fake_window b;
    attach(roster, a);
    attach(roster, b);
    a.member.open_loops = 1;

    roster.close_after_step_of(a.member, k_now);
    roster.close_after_step_of(a.member, k_now);

    GLINTFX_CHECK(b.closed == 2);
}

GLINTFX_TEST(a_pump_closes_only_windows_without_loops) {
    input_step_roster roster;
    fake_window a;
    fake_window b;
    attach(roster, a);
    attach(roster, b);
    a.member.open_loops = 1;

    roster.close_after_pump(k_now);

    GLINTFX_CHECK(a.closed == 0);
    GLINTFX_CHECK(b.closed == 1);
}

GLINTFX_TEST(closing_the_last_loop_gives_the_window_back) {
    input_step_roster roster;
    fake_window a;
    attach(roster, a);
    {
        input_open_loop loop;
        loop.mark(a.member);
        // Inside the scope the loop holds the window: the pump must not close it.
        roster.close_after_pump(k_now);
        GLINTFX_CHECK(a.closed == 0);
    }
    roster.close_after_pump(k_now);
    GLINTFX_CHECK(a.closed == 1);
}

// Joining inserts at the front, so the list is c, b, a. Leaving the middle one and then the
// first one must relink the rest, and a later leave of the last one must find it there.
GLINTFX_TEST(a_window_leaving_from_anywhere_keeps_the_others) {
    input_step_roster roster;
    fake_window a;
    fake_window b;
    fake_window c;
    attach(roster, a);
    attach(roster, b);
    attach(roster, c);

    roster.leave(b.member);
    roster.leave(c.member);

    roster.close_after_pump(k_now);
    GLINTFX_CHECK(a.closed == 1);
    GLINTFX_CHECK(b.closed == 0);
    GLINTFX_CHECK(c.closed == 0);
    GLINTFX_CHECK(roster.find(a.member.id) == &a.member);
    GLINTFX_CHECK(roster.find(b.member.id) == nullptr);
    GLINTFX_CHECK(roster.find(c.member.id) == nullptr);

    roster.leave(a.member);
    GLINTFX_CHECK(roster.find(a.member.id) == nullptr);
}

// Without leave() taking effect, the window that left is still closed by the pump.
GLINTFX_TEST(a_window_that_left_is_never_closed) {
    input_step_roster roster;
    fake_window a;
    fake_window b;
    attach(roster, a);
    attach(roster, b);

    roster.leave(a.member);
    roster.close_after_pump(k_now);
    roster.close_after_step_of(b.member, k_now);

    GLINTFX_CHECK(a.closed == 0);
}

// The stepping window is closed once per call, even when it has no loop: it is reached both
// as the own window and as a window without a loop.
GLINTFX_TEST(a_window_closes_once_per_call) {
    input_step_roster roster;
    fake_window a;
    attach(roster, a);

    roster.close_after_step_of(a.member, k_now);

    GLINTFX_CHECK(a.closed == 1);
}

GLINTFX_TEST(join_gives_distinct_nonzero_ids) {
    input_step_roster roster;
    fake_window a;
    fake_window b;
    fake_window c;
    attach(roster, a);
    attach(roster, b);
    attach(roster, c);

    GLINTFX_CHECK(a.member.id != 0);
    GLINTFX_CHECK(b.member.id != 0);
    GLINTFX_CHECK(c.member.id != 0);
    GLINTFX_CHECK(a.member.id != b.member.id);
    GLINTFX_CHECK(b.member.id != c.member.id);
    GLINTFX_CHECK(a.member.id != c.member.id);
}

// find() is the lookup by id: it returns the member while it is in the roster, and null for a
// window that left or for an id nobody holds.
GLINTFX_TEST(find_returns_null_for_unknown_or_left_windows) {
    input_step_roster roster;
    fake_window a;
    attach(roster, a);
    const std::uint32_t id = a.member.id;

    GLINTFX_CHECK(roster.find(id) == &a.member);
    roster.leave(a.member);
    GLINTFX_CHECK(roster.find(id) == nullptr);
    GLINTFX_CHECK(roster.find(0xFFFFFFFFU) == nullptr);
}

// A close that leaves the roster must not stop the walk: the member after it is still closed.
GLINTFX_TEST(a_window_that_leaves_while_closing_does_not_stop_the_others) {
    input_step_roster roster;
    fake_window a;
    fake_window b;
    fake_window c;
    attach(roster, a);
    attach(roster, b);
    attach(roster, c);
    b.leave_on_close = &roster;

    roster.close_after_pump(k_now);

    GLINTFX_CHECK(a.closed == 1);
    GLINTFX_CHECK(b.closed == 1);
    GLINTFX_CHECK(c.closed == 1);
}

namespace {

void add_one_loop(void *, input_step_member &member) noexcept { member.open_loops += 1; }

} // namespace

// for_each visits every member once, in list order, and never a member that left: here it is
// checked through the one thing the visitor changes.
GLINTFX_TEST(for_each_visits_every_member_once_and_skips_those_that_left) {
    input_step_roster roster;
    fake_window a;
    fake_window b;
    fake_window c;
    attach(roster, a);
    attach(roster, b);
    attach(roster, c);
    roster.leave(c.member);

    roster.for_each(&add_one_loop, nullptr);

    GLINTFX_CHECK(a.member.open_loops == 1);
    GLINTFX_CHECK(b.member.open_loops == 1);
    GLINTFX_CHECK(c.member.open_loops == 0);
}
