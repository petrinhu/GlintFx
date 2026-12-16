// SPDX-License-Identifier: AGPL-3.0-or-later
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <memory>
#include <optional>
#include <thread>

#include <glintfx/app/app.hpp>
#include <glintfx/core/err.hpp>
#include <glintfx/core/time.hpp>
#include <glintfx/platform/input/input.hpp>
#include <glintfx/platform/input/physical_key.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "parity/input_driver.hpp"

// tests/parity/app_pump_window_test.cpp - APP-PUMP, criterion P7 of os-app-pump-v2.md: a real
// window of the application that calls gltfx_app::pump_events() for three seconds measured on
// gltfx_now().
//   long_start           (P7a): the pump loop runs in on_start, before the first frame.
//   long_stop_with_keys  (P7b): the pump loop runs in on_stop, after two real key taps that the
//                                 window received while the run was still on its steps.
// Linux: only inside the Wayland container (GL-09), the keys come from its compositor through
// input_driver; Windows: through SendInput. Both systems must pass both cases.
//
// Every pump call must return ok, and the loop must last at least k_window of gltfx_now() time,
// with at least k_min_calls calls. The floor is derived, never typed in: a loop that waits k_gap
// between calls makes window / k_gap calls, and the floor asks for 80% of that (4/5), so a loop
// that sleeps much longer than k_gap per call fails. The derivation multiplies before it divides,
// because integer division of 3000 / 16 first gives 187 and 187 * 4 / 5 gives 149. A case that
// never gets the window focus is reproved with the cause written out, never with a fixed sleep.

namespace {

constexpr const char *k_title = "app_pump_window_test";
constexpr auto k_window = std::chrono::milliseconds(3000); // the measured span of each pump loop
constexpr double k_window_seconds = std::chrono::duration<double>(k_window).count();
constexpr auto k_gap = std::chrono::milliseconds(16);
constexpr std::size_t k_min_calls =
    static_cast<std::size_t>(k_window.count() * 4 / (k_gap.count() * 5));
static_assert(k_min_calls == 150, "80% of the 187 calls a 16 ms cadence makes in 3000 ms");
constexpr std::size_t k_max_steps = 600; // the focus deadline, in ticks of the loop
constexpr int k_start_code = 7;          // the exit code quit() gives in the long_start case
constexpr int k_stop_code = 0;           // the exit code quit() gives in the long_stop case
constexpr int k_no_focus_code = 99;      // the exit code given when the window never gets focus

// What one pump loop measured: how many calls, how many did not return ok (and the first of them),
// and the span of gltfx_now() time it lasted.
struct pump_loop {
    std::size_t calls = 0;
    std::size_t failed = 0;
    std::optional<glintfx::gltfx_err> first_error;
    double seconds = 0.0;
};

// Calls pump_events() about every k_gap until k_window has passed on gltfx_now(). The wait is
// measured against absolute deadlines, begin + n * k_gap, not as a sleep of k_gap after each call:
// a relative sleep adds the overshoot of every wait to the next one, and on Windows Sleep can last
// up to two ticks, so the calls would drift apart. A deadline that has already passed is not
// waited.
pump_loop pump_for_window(glintfx::gltfx_app &app) {
    pump_loop loop;
    const glintfx::gltfx_time_point begin = glintfx::gltfx_now();
    const auto steady_begin = std::chrono::steady_clock::now();
    for (long long n = 1;; ++n) {
        glintfx::gltfx_rslt<void> reply = app.pump_events();
        ++loop.calls;
        if (reply.has_error()) {
            ++loop.failed;
            if (!loop.first_error.has_value()) {
                loop.first_error = reply.err();
            }
        }
        loop.seconds = glintfx::gltfx_duration_to_seconds(
            glintfx::gltfx_duration_between(begin, glintfx::gltfx_now()));
        if (loop.seconds >= k_window_seconds) {
            break;
        }
        const auto deadline = steady_begin + k_gap * n;
        if (deadline > std::chrono::steady_clock::now()) {
            std::this_thread::sleep_until(deadline);
        }
    }
    return loop;
}

void report_loop(const char *which, const pump_loop &loop) {
    std::fprintf(stderr, "app_pump_window_test: %s: %zu calls, %zu not ok, %.3f s\n", which,
                 loop.calls, loop.failed, loop.seconds);
}

// The pump loop of on_start, then quit(k_start_code) on the first step.
struct start_probe {
    pump_loop loop;
    bool ran = false;
};

glintfx::gltfx_rslt<void> start_on_start(void *context, glintfx::gltfx_app &app) noexcept {
    auto &p = *static_cast<start_probe *>(context);
    p.loop = pump_for_window(app);
    p.ran = true;
    return glintfx::gltfx_rslt<void>::ok();
}

void start_on_frame(void *, glintfx::gltfx_app &app, const glintfx::gltfx_frame_tick &) noexcept {
    app.quit(k_start_code);
}

void start_on_render(void *, glintfx::gltfx_app &, const glintfx::gltfx_frame_tick &) noexcept {}

void start_on_event(void *, glintfx::gltfx_app &, const glintfx::gltfx_input_event &) noexcept {}

// The keys go in once the window has the focus; then the step asks for the quit. The loop of
// on_stop runs after that, and nothing may reach on_event from there on.
struct stop_probe {
    std::unique_ptr<glintfx::parity::input_driver> driver;
    bool injected = false;
    bool stopping = false;
    std::size_t steps = 0;
    bool focus_timed_out = false;
    std::size_t events_after_stop = 0;
    pump_loop loop;
    bool stop_ran = false;
    std::chrono::steady_clock::time_point started{};
};

void stop_on_frame(void *context, glintfx::gltfx_app &app,
                   const glintfx::gltfx_frame_tick &) noexcept {
    auto &p = *static_cast<stop_probe *>(context);
    if (p.injected) {
        return;
    }
    if (!app.window().input().has_focus()) {
        ++p.steps;
        if (p.steps >= k_max_steps) {
            p.focus_timed_out = true;
            // Diagnosis only: the assert on focus_timed_out is unchanged. Public API only: the
            // steady_clock span since the run started, the steps given, and the window's active
            // bit. The public API has no query for "the seat has a keyboard", so that is not
            // printed.
            const double elapsed_ms = std::chrono::duration<double, std::milli>(
                                          std::chrono::steady_clock::now() - p.started)
                                          .count();
            std::fprintf(stderr,
                         "app_pump_window_test: focus timeout: %.1f ms steady, %zu steps, "
                         "window active bit: %s, seat keyboard: not queryable in the public API\n",
                         elapsed_ms, p.steps,
                         app.window().state(glintfx::gltfx_window_state_bit::active) ? "yes"
                                                                                     : "no");
            app.quit(k_no_focus_code);
        }
        return;
    }
    p.driver->newest_window_is(k_title);
    p.driver->tap(glintfx::gltfx_physical_key::letter_a);
    p.driver->tap(glintfx::gltfx_physical_key::letter_d);
    p.injected = true;
    app.quit(k_stop_code);
}

void stop_on_render(void *, glintfx::gltfx_app &, const glintfx::gltfx_frame_tick &) noexcept {}

void stop_on_event(void *context, glintfx::gltfx_app &,
                   const glintfx::gltfx_input_event &) noexcept {
    auto &p = *static_cast<stop_probe *>(context);
    if (p.stopping) {
        ++p.events_after_stop;
    }
}

void stop_on_stop(void *context, glintfx::gltfx_app &app) noexcept {
    auto &p = *static_cast<stop_probe *>(context);
    p.stopping = true;
    p.loop = pump_for_window(app);
    p.stop_ran = true;
}

} // namespace

// P7a: the pump loop of on_start lasts the window, every call is ok, and the first step quits
// with 7.
GLINTFX_TEST(long_start) {
    start_probe p;
    glintfx::gltfx_app_desc desc{};
    desc.window.title = k_title;
    desc.window.application_id = "glintfx.app_pump_window_test";
    desc.window.logical_size = glintfx::gltfx_window_size{.width = 64, .height = 64};
    glintfx::gltfx_app_callbacks callbacks{};
    callbacks.context = &p;
    callbacks.on_start = &start_on_start;
    callbacks.on_frame = &start_on_frame;
    callbacks.on_render = &start_on_render;
    callbacks.on_event = &start_on_event;
    const glintfx::gltfx_rslt<int> reply = glintfx::gltfx_run_app(desc, callbacks);
    GLINTFX_CHECK(p.ran);
    report_loop("long_start", p.loop);
    GLINTFX_CHECK(reply.has_value());
    if (reply.has_value()) {
        GLINTFX_CHECK(reply.value() == k_start_code);
    }
    GLINTFX_CHECK(p.loop.calls >= k_min_calls);
    GLINTFX_CHECK(p.loop.failed == 0);
    GLINTFX_CHECK(p.loop.seconds >= k_window_seconds);
}

// P7b: with two real key taps sent from on_frame, the pump loop of on_stop lasts the window, every
// call is ok, no on_event runs after on_stop starts, and the run returns 0.
GLINTFX_TEST(long_stop_with_keys) {
    stop_probe p;
    p.driver = glintfx::parity::make_platform_driver();
    GLINTFX_CHECK(p.driver != nullptr);
    if (p.driver == nullptr) {
        std::fputs(
            "app_pump_window_test: the platform driver refused (the guard or the compositor)\n",
            stderr);
        return;
    }
    glintfx::gltfx_app_desc desc{};
    desc.window.title = k_title;
    desc.window.application_id = "glintfx.app_pump_window_test";
    desc.window.logical_size = glintfx::gltfx_window_size{.width = 64, .height = 64};
    glintfx::gltfx_app_callbacks callbacks{};
    callbacks.context = &p;
    callbacks.on_frame = &stop_on_frame;
    callbacks.on_render = &stop_on_render;
    callbacks.on_event = &stop_on_event;
    callbacks.on_stop = &stop_on_stop;
    p.started = std::chrono::steady_clock::now();
    const glintfx::gltfx_rslt<int> reply = glintfx::gltfx_run_app(desc, callbacks);
    if (p.focus_timed_out) {
        std::fprintf(stderr,
                     "app_pump_window_test: the window never got the focus in %zu ticks; the keys "
                     "were not sent\n",
                     k_max_steps);
    }
    GLINTFX_CHECK(!p.focus_timed_out);
    GLINTFX_CHECK(p.injected);
    GLINTFX_CHECK(p.stop_ran);
    report_loop("long_stop_with_keys", p.loop);
    GLINTFX_CHECK(reply.has_value());
    if (reply.has_value()) {
        GLINTFX_CHECK(reply.value() == k_stop_code);
    }
    GLINTFX_CHECK(p.events_after_stop == 0);
    GLINTFX_CHECK(p.loop.calls >= k_min_calls);
    GLINTFX_CHECK(p.loop.failed == 0);
    GLINTFX_CHECK(p.loop.seconds >= k_window_seconds);
}
