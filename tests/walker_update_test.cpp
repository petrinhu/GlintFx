// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// Unit test of walk_example::walker::update (examples/walk/walker.hpp). The input is a real
// gltfx_input built from a real input_step, so the keys are the library's own key facts.

#include <cmath>
#include <cstdint>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

#include "glintfx/platform/input/input.hpp"
#include "platform/input/input_impl.hpp"
#include "platform/input/input_step.hpp"

#include "../examples/walk/walker.hpp"

namespace {

using glintfx::gltfx_input;
using glintfx::gltfx_physical_key;
using glintfx::gltfx_time_point;
using glintfx::input_fact;
using glintfx::input_fact_kind;
using glintfx::input_impl;
using glintfx::input_internal_access;
using glintfx::input_step;

// 50 ms: exact in nanoseconds. One second of speed moves the square 120 pixels.
constexpr glintfx::gltfx_duration k_fifty_ms{50'000'000};
constexpr glintfx::gltfx_duration k_one_second{1'000'000'000};

// Whether two coordinates are the same, to a value far below one pixel.
bool same(double actual, double expected) noexcept { return std::fabs(actual - expected) < 1e-9; }

void key_down(input_step &step, gltfx_physical_key key) {
    input_fact fact;
    fact.kind = input_fact_kind::key_pressed;
    fact.key = key;
    step.apply(fact);
}

void key_up(input_step &step, gltfx_physical_key key) {
    input_fact fact;
    fact.kind = input_fact_kind::key_released;
    fact.key = key;
    step.apply(fact);
}

} // namespace

GLINTFX_TEST(walker_without_a_key_stays_in_the_centre) {
    input_step step;
    step.close(gltfx_time_point{0});
    input_impl impl{&step};
    const gltfx_input input = input_internal_access::make(&impl);
    walk_example::walker walker;
    walker.update(input, k_fifty_ms);
    GLINTFX_CHECK(same(walker.x, 320.0));
    GLINTFX_CHECK(same(walker.y, 240.0));
}

GLINTFX_TEST(a_short_tap_inside_one_step_counts) {
    input_step step;
    key_down(step, gltfx_physical_key::letter_d);
    key_up(step, gltfx_physical_key::letter_d);
    step.close(gltfx_time_point{0});
    input_impl impl{&step};
    const gltfx_input input = input_internal_access::make(&impl);
    walk_example::walker walker;
    walker.update(input, k_fifty_ms);
    GLINTFX_CHECK(same(walker.x, 326.0)); // 120 px/s * 0.05 s
}

GLINTFX_TEST(a_held_key_moves_the_same_with_wasd_and_with_arrows) {
    input_step wasd;
    key_down(wasd, gltfx_physical_key::letter_a);
    wasd.close(gltfx_time_point{0});
    input_impl wasd_impl{&wasd};
    walk_example::walker by_letter;
    by_letter.update(input_internal_access::make(&wasd_impl), k_one_second);
    GLINTFX_CHECK(same(by_letter.x, 200.0));

    input_step arrows;
    key_down(arrows, gltfx_physical_key::arrow_up);
    arrows.close(gltfx_time_point{0});
    input_impl arrows_impl{&arrows};
    walk_example::walker by_arrow;
    by_arrow.update(input_internal_access::make(&arrows_impl), k_one_second);
    GLINTFX_CHECK(same(by_arrow.y, 120.0));
}

GLINTFX_TEST(two_directions_at_once_are_not_faster_than_one) {
    input_step step;
    key_down(step, gltfx_physical_key::letter_d);
    key_down(step, gltfx_physical_key::letter_s);
    step.close(gltfx_time_point{0});
    input_impl impl{&step};
    walk_example::walker walker;
    walker.update(input_internal_access::make(&impl), k_one_second);
    GLINTFX_CHECK(same(std::hypot(walker.x - 320.0, walker.y - 240.0), 120.0));
}

GLINTFX_TEST(opposite_keys_do_not_move) {
    input_step step;
    key_down(step, gltfx_physical_key::letter_d);
    key_down(step, gltfx_physical_key::letter_a);
    step.close(gltfx_time_point{0});
    input_impl impl{&step};
    walk_example::walker walker;
    walker.update(input_internal_access::make(&impl), k_one_second);
    GLINTFX_CHECK(same(walker.x, 320.0));
    GLINTFX_CHECK(same(walker.y, 240.0));
}

GLINTFX_TEST(a_held_key_pressed_again_in_the_same_step_counts_once) {
    input_step step;
    key_down(step, gltfx_physical_key::letter_d);
    key_down(step, gltfx_physical_key::letter_d); // the press again: a key already down
    step.close(gltfx_time_point{0});
    input_impl impl{&step};
    walk_example::walker walker;
    walker.update(input_internal_access::make(&impl), k_fifty_ms);
    GLINTFX_CHECK(same(walker.x, 326.0)); // one step of 50 ms, not two
}
