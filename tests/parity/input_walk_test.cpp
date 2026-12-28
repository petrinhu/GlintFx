// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// tests/parity/input_walk_test.cpp - the walk example's walker, driven by real keys of the system:
// both keys held move the square down and right, and a diagonal is never faster than a straight
// line. The walker is the lesson's own header (examples/walk/walker.hpp), not a copy of it.

#include <cmath>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

#include <glintfx/core/time.hpp>

#include "input_common.hpp"
#include "walk/walker.hpp"

namespace {

using glintfx::gltfx_physical_key;
using glintfx::parity::driver_for_case;
using glintfx::parity::driver_release;
using glintfx::parity::in_a_window;
using glintfx::parity::k_deadline;

// Steps the loop, letting the walker read the keys of each step, until `done` holds on the walker
// or the deadline passes. Returns the total real time the steps took, in seconds.
template <class Done>
double walk_until(glintfx::gltfx_loop &loop, glintfx::gltfx_gl_context &context,
                  const glintfx::gltfx_input &input, walk_example::walker &walker, Done &&done) {
    const auto stop = std::chrono::steady_clock::now() + k_deadline;
    double total = 0.0;
    while (std::chrono::steady_clock::now() < stop && !done(walker)) {
        auto tick = loop.step();
        if (tick.has_error()) {
            glintfx::parity::report_error("walk step", tick.err());
            return total;
        }
        if (tick.value().should_render) {
            const auto presented = context.swap_buffers();
            if (presented.has_error()) {
                glintfx::parity::report_error("present", presented.err());
                return total;
            }
        }
        walker.update(input, tick.value().elapsed);
        total += glintfx::gltfx_duration_to_seconds(tick.value().elapsed);
    }
    return total;
}

} // namespace

// Sabotage (red): the walker ignores the second key, so it does not go down.
GLINTFX_TEST(the_walker_goes_right_and_down_with_both_keys_held) {
    auto driver = driver_for_case();
    if (driver == nullptr) {
        return;
    }
    driver_release release{*driver};
    const auto display = glintfx::parity::open_display_for_case();
    if (display == nullptr) {
        return;
    }
    GLINTFX_CHECK(in_a_window(*driver, *display, "GlintFx parity: walk",
                              [&](auto &loop, auto &context, const auto &input) {
                                  driver->key(gltfx_physical_key::letter_d, true);
                                  driver->key(gltfx_physical_key::letter_s, true);
                                  walk_example::walker walker;
                                  walk_until(loop, context, input, walker,
                                             [](const walk_example::walker &w) {
                                                 return w.x > 320.0 && w.y > 240.0;
                                             });
                                  GLINTFX_CHECK(walker.x > 320.0);
                                  GLINTFX_CHECK(walker.y > 240.0);
                              }));
}

// Sabotage (red): the diagonal is not normalised, so it runs at 120 * sqrt(2) pixels a second.
// The diagonal covers no more ground than a straight run for the same real time: the two directions
// are normalised, so the speed is the same as one direction.
GLINTFX_TEST(a_diagonal_is_not_faster_than_a_straight_line) {
    auto driver = driver_for_case();
    if (driver == nullptr) {
        return;
    }
    driver_release release{*driver};
    const auto display = glintfx::parity::open_display_for_case();
    if (display == nullptr) {
        return;
    }
    GLINTFX_CHECK(in_a_window(
        *driver, *display, "GlintFx parity: diagonal",
        [&](auto &loop, auto &context, const auto &input) {
            driver->key(gltfx_physical_key::letter_d, true);
            driver->key(gltfx_physical_key::letter_s, true);
            walk_example::walker walker;
            const double seconds =
                walk_until(loop, context, input, walker,
                           [](const walk_example::walker &w) { return w.x > 400.0; });
            const double distance = std::hypot(walker.x - 320.0, walker.y - 240.0);
            GLINTFX_CHECK(distance <= walk_example::k_pixels_per_second * seconds + 1e-6);
        }));
}
