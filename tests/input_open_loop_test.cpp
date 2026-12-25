// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <type_traits>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_open_loop.hpp"
#include "platform/input/input_step_roster.hpp"

// A loop marks its window while it lives: mark() keeps the window and adds one, and the
// destructor takes that same one away.

using glintfx::input_open_loop;
using glintfx::input_step_member;

static_assert(!std::is_copy_constructible_v<input_open_loop>, "a loop cannot be copied");
static_assert(!std::is_copy_assignable_v<input_open_loop>, "a loop cannot be copied");

GLINTFX_TEST(a_loop_marks_its_window_while_it_lives) {
    input_step_member member{};
    {
        input_open_loop loop;
        loop.mark(member);
        GLINTFX_CHECK(member.open_loops == 1);
    }
    GLINTFX_CHECK(member.open_loops == 0);
}

GLINTFX_TEST(two_loops_on_one_window_count_two) {
    input_step_member member{};
    {
        input_open_loop first;
        first.mark(member);
        {
            input_open_loop second;
            second.mark(member);
            GLINTFX_CHECK(member.open_loops == 2);
        }
        GLINTFX_CHECK(member.open_loops == 1);
    }
    GLINTFX_CHECK(member.open_loops == 0);
}

// A loop destroyed without mark() touches nothing: gltfx_loop::open can fail before the mark.
// Without the null test in the destructor this case dereferences a null pointer and the
// process dies by SIGSEGV, which is the red recorded for this case.
GLINTFX_TEST(an_unmarked_loop_touches_nothing) {
    input_step_member member{};
    {
        input_open_loop loop;
    }
    GLINTFX_CHECK(member.open_loops == 0);
}
