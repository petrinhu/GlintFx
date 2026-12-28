// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>

#include <glintfx/core/err.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_step_roster.hpp"
#include "platform/window/window_input_link.hpp"

// A stand-in for the system: the surface the input is attached to, and the roster the attach
// joins. The ends record whether the surface was alive when they were asked to detach.
namespace {

struct fake_system {
    bool surface_alive = true;
    bool attach_answer = true;
    int attached = 0;
    int detached = 0;
    int joined = 0;
    bool surface_alive_at_detach = false;
};

// Joins the roster, then refuses when the system has no memory: a refusal leaves nothing joined.
bool fake_attach(void *context) noexcept {
    auto *system = static_cast<fake_system *>(context);
    system->attached += 1;
    system->joined += 1;
    if (!system->attach_answer) {
        system->joined -= 1;
        return false;
    }
    return true;
}

void fake_detach(void *context) noexcept {
    auto *system = static_cast<fake_system *>(context);
    system->detached += 1;
    system->joined -= 1;
    system->surface_alive_at_detach = system->surface_alive;
}

glintfx::window_input_ends ends_of(fake_system &system) noexcept {
    glintfx::window_input_ends ends;
    ends.context = &system;
    ends.attach = &fake_attach;
    ends.detach = &fake_detach;
    return ends;
}

// A stand-in for the system's own attach, for join_roster_then_attach(): the roster and the member
// are real. When it is called, it records whether the roster already holds the member under the id
// the join gave, and it answers as a seat with or without memory for one more window.
struct fake_seat {
    glintfx::input_step_roster *roster = nullptr;
    const glintfx::input_step_member *member = nullptr;
    bool has_memory = true;
    int calls = 0;
    bool in_roster_when_called = false;
};

bool fake_seat_attach(void *context) noexcept {
    auto *seat = static_cast<fake_seat *>(context);
    seat->calls += 1;
    seat->in_roster_when_called =
        seat->member->id != 0 && seat->roster->find(seat->member->id) == seat->member;
    return seat->has_memory;
}

void count_member(void *context, glintfx::input_step_member & /*member*/) noexcept {
    *static_cast<int *>(context) += 1;
}

int members_of(glintfx::input_step_roster &roster) noexcept {
    int count = 0;
    roster.for_each(&count_member, &count);
    return count;
}

} // namespace

// The window leaves the input before its surface is destroyed: the link goes first.
GLINTFX_TEST(the_window_leaves_the_input_before_its_surface_dies) {
    fake_system system;
    {
        glintfx::window_input_link link;
        GLINTFX_CHECK(link.link(ends_of(system)).has_value());
        GLINTFX_CHECK(system.detached == 0);
    }
    GLINTFX_CHECK(system.detached == 1);
    GLINTFX_CHECK(system.surface_alive_at_detach);
    GLINTFX_CHECK(system.joined == 0);
}

// No memory for the input: the link answers out_of_memory, detaches nothing, and leaves nothing
// joined. The joined count is the fake's own bookkeeping. The real attach end undoes its join the
// same way before it refuses, on a real roster, as the case below proves:
// a_window_refused_for_memory_is_not_left_in_the_roster.
GLINTFX_TEST(a_window_whose_input_has_no_memory_refuses_with_out_of_memory) {
    fake_system system;
    system.attach_answer = false;
    {
        glintfx::window_input_link link;
        const glintfx::gltfx_rslt<void> result = link.link(ends_of(system));
        GLINTFX_CHECK(!result.has_value());
        GLINTFX_CHECK(result.err().code() == glintfx::gltfx_err_code::out_of_memory);
    }
    GLINTFX_CHECK(system.attached == 1);
    GLINTFX_CHECK(system.detached == 0);
    GLINTFX_CHECK(system.joined == 0);
}

// The two cases below test the attach end that the window facade gives the link: the join and the
// leave run on a real roster, and only the system's answer is faked. They test that seam, not
// gltfx_window::open() from end to end: the facade's own call to it is proved here only by the
// library linking, and in use by the window tests in the container and on Windows.

// No memory for one more window: the window had joined the roster when the system was asked, and
// it leaves the roster before the refusal is answered. A later pump finds nothing to step.
GLINTFX_TEST(a_window_refused_for_memory_is_not_left_in_the_roster) {
    glintfx::input_step_roster roster;
    glintfx::input_step_member member;
    fake_seat seat{.roster = &roster, .member = &member, .has_memory = false};

    GLINTFX_CHECK(!glintfx::join_roster_then_attach(roster, member, &fake_seat_attach, &seat));
    GLINTFX_CHECK(seat.calls == 1);
    GLINTFX_CHECK(seat.in_roster_when_called);
    GLINTFX_CHECK(roster.find(member.id) == nullptr);
    GLINTFX_CHECK(members_of(roster) == 0);
}

// The system takes the window: it stays in the roster, under the id the system was given.
GLINTFX_TEST(a_window_the_system_takes_stays_in_the_roster_under_its_id) {
    glintfx::input_step_roster roster;
    glintfx::input_step_member member;
    fake_seat seat{.roster = &roster, .member = &member, .has_memory = true};

    GLINTFX_CHECK(glintfx::join_roster_then_attach(roster, member, &fake_seat_attach, &seat));
    GLINTFX_CHECK(seat.calls == 1);
    GLINTFX_CHECK(seat.in_roster_when_called);
    GLINTFX_CHECK(roster.find(member.id) == &member);
    GLINTFX_CHECK(members_of(roster) == 1);
    roster.leave(member);
}
