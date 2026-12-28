// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// tests/parity/input_events_test.cpp - the event list and the callbacks both systems keep: the
// events of a step reach on_event before on_frame of that same step (I2), and the queries of the
// window tell the same story as its event list over every step until the key is released (I3).

#include <chrono>
#include <cstdint>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

#include <glintfx/platform/loop/loop_bind.hpp>

#include "input_common.hpp"

namespace {

using glintfx::gltfx_input_event_kind;
using glintfx::gltfx_physical_key;
using glintfx::parity::driver_for_case;
using glintfx::parity::driver_release;
using glintfx::parity::in_a_window;
using glintfx::parity::k_deadline;
using glintfx::parity::step_until;

// The callbacks of one case. on_frame stops the run as soon as the window's step carries a press,
// and it checks that on_event already delivered that many presses before the frame of the same
// step. It has a deadline, so a missing key fails the case instead of hanging.
struct order_recorder {
    const glintfx::gltfx_input &input;
    glintfx::gltfx_gl_context &context;
    std::chrono::steady_clock::time_point stop = std::chrono::steady_clock::now() + k_deadline;
    std::uint32_t events_seen = 0;
    std::uint32_t presses_seen = 0;
    bool order_ok = false;
    bool done = false;
    bool timed_out = false;
    bool render_failed = false;

    bool on_frame(const glintfx::gltfx_frame_tick &) noexcept {
        if (std::chrono::steady_clock::now() >= stop) {
            timed_out = true;
            return false;
        }
        presses_seen += input.key_presses_this_step(gltfx_physical_key::letter_d);
        if (presses_seen > 0) {
            order_ok = events_seen == presses_seen;
            done = true;
            return false;
        }
        return true;
    }
    void on_render(const glintfx::gltfx_frame_tick &) noexcept {
        if (context.swap_buffers().has_error()) {
            render_failed = true;
        }
    }
    void on_event(const glintfx::gltfx_input_event &event) noexcept {
        if (event.kind == gltfx_input_event_kind::key_pressed &&
            event.physical_key == gltfx_physical_key::letter_d) {
            ++events_seen;
        }
    }
};

} // namespace

// Sabotage (red): on_event runs after on_frame of the same step, so the frame sees no event yet.
GLINTFX_TEST(run_delivers_the_events_of_the_step_before_on_frame) {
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
        *driver, *display, "GlintFx parity: order",
        [&](auto &loop, auto &context, const auto &input) {
            driver->key(gltfx_physical_key::letter_d, true);
            driver->key(gltfx_physical_key::letter_d, false);
            order_recorder recorder{input, context};
            const auto ran =
                loop.run(glintfx::gltfx_bind_loop_callbacks<&order_recorder::on_frame,
                                                            &order_recorder::on_render,
                                                            &order_recorder::on_event>(recorder));
            GLINTFX_CHECK(!ran.has_error());
            GLINTFX_CHECK(!recorder.timed_out);
            GLINTFX_CHECK(!recorder.render_failed);
            GLINTFX_CHECK(recorder.done);
            GLINTFX_CHECK(recorder.order_ok);
        }));
}

// Sabotage (red): the event list lacks one press the queries counted, so the totals disagree.
GLINTFX_TEST(queries_and_events_tell_the_same_story) {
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
        *driver, *display, "GlintFx parity: same story",
        [&](auto &loop, auto &context, const auto &input) {
            driver->key(gltfx_physical_key::letter_d, true);
            driver->key(gltfx_physical_key::letter_d, false);
            std::uint32_t presses = 0;
            std::uint32_t releases = 0;
            std::uint32_t listed_presses = 0;
            std::uint32_t listed_releases = 0;
            GLINTFX_CHECK(step_until(
                loop, context, [&] { return releases > 0; },
                [&] {
                    presses += input.key_presses_this_step(gltfx_physical_key::letter_d);
                    releases += input.key_releases_this_step(gltfx_physical_key::letter_d);
                    for (const auto &event : input.events()) {
                        if (event.physical_key != gltfx_physical_key::letter_d) {
                            continue;
                        }
                        if (event.kind == gltfx_input_event_kind::key_pressed) {
                            ++listed_presses;
                        } else if (event.kind == gltfx_input_event_kind::key_released) {
                            ++listed_releases;
                        }
                    }
                }));
            GLINTFX_CHECK(presses == 1);
            GLINTFX_CHECK(presses == listed_presses);
            GLINTFX_CHECK(releases == listed_releases);
        }));
}
