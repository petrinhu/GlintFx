// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <memory>
#include <optional>
#include <thread>
#include <vector>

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
//   long_stop_with_keys  (P7b): the pump loop runs in on_stop. The window must be active AND
//   focused
//                                 before the taps; then real taps of A and D must reach on_event as
//                                 the four expected key events, in order, while the run is still on
//                                 its steps; a tap of S is sent in the same step as the quit, so
//                                 the on_stop loop pumps with a key still in flight.
// Linux: only inside the Wayland container (GL-09), the keys come from its compositor through
// input_driver; Windows: through SendInput. Both systems must pass both cases.
//
// Every pump call must return ok, and the loop must last at least k_window of gltfx_now() time,
// with at least k_min_calls calls. The floor is derived, never typed in: a loop that waits k_gap
// between calls makes window / k_gap calls, and the floor asks for 80% of that (4/5), so a loop
// that sleeps much longer than k_gap per call fails. The derivation multiplies before it divides,
// because integer division of 3000 / 16 first gives 187 and 187 * 4 / 5 gives 149. A case that
// never gets the active bit and the focus together is reproved within k_max_steps frame steps,
// naming the bit still missing, never with a fixed sleep; a case whose four key events never
// arrive is reproved the same way, with keys_timed_out. The stop case prints MEASURED lines for
// the step and the steady_clock milliseconds at which each bit came true, and the step at which
// the keys arrived.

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
constexpr int k_keys_timeout_code = 98;  // the exit code given when the four keys never arrive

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
        const glintfx::gltfx_rslt<void> reply = app.pump_events();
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
    (void)std::fprintf(stderr, "app_pump_window_test: %s: %zu calls, %zu not ok, %.3f s\n", which,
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

// One key event that reached on_event while the run was still on its steps.
struct key_seen {
    glintfx::gltfx_input_event_kind kind;
    glintfx::gltfx_physical_key key;
};

// The four key events the two taps must produce, in order: a press and a release of A, then D.
constexpr std::size_t k_expected_keys = 4;
constexpr key_seen k_expected_sequence[k_expected_keys] = {
    {glintfx::gltfx_input_event_kind::key_pressed, glintfx::gltfx_physical_key::letter_a},
    {glintfx::gltfx_input_event_kind::key_released, glintfx::gltfx_physical_key::letter_a},
    {glintfx::gltfx_input_event_kind::key_pressed, glintfx::gltfx_physical_key::letter_d},
    {glintfx::gltfx_input_event_kind::key_released, glintfx::gltfx_physical_key::letter_d},
};

// True when the keys seen before the stop are exactly the expected four, in order.
bool keys_are_expected(const std::vector<key_seen> &keys) {
    if (keys.size() != k_expected_keys) {
        return false;
    }
    for (std::size_t i = 0; i < k_expected_keys; ++i) {
        if (keys[i].kind != k_expected_sequence[i].kind ||
            keys[i].key != k_expected_sequence[i].key) {
            return false;
        }
    }
    return true;
}

// The stop case works in three phases on the frame steps: wait for the window to be active and
// focused (both bits, measured on each step); send A and D; wait for the four key events, then send
// S and ask for the quit in the same step, so the on_stop loop pumps with a key still in flight.
// NOLINTNEXTLINE(clang-analyzer-optin.performance.Padding) reason: fields grouped by use
struct stop_probe {
    std::unique_ptr<glintfx::parity::input_driver> driver;
    bool injected = false;
    bool stopping = false;
    std::size_t steps = 0;        // frame steps while waiting for both bits
    bool focus_timed_out = false; // both bits never came together within k_max_steps
    bool active_seen = false;
    bool focus_seen = false;
    std::size_t active_step = 0;
    std::size_t focus_step = 0;
    std::chrono::milliseconds active_ms{0};
    std::chrono::milliseconds focus_ms{0};
    bool send_failed = false;    // a tap of A or D raised case_check_failed
    std::size_t key_steps = 0;   // frame steps after the send, while waiting for the keys
    bool keys_timed_out = false; // the four keys did not arrive within k_max_steps
    std::size_t keys_step = 0;   // the step at which the four keys had arrived
    std::size_t events_after_stop = 0;
    std::vector<key_seen> keys_before_stop;
    pump_loop loop;
    bool stop_ran = false;
    std::chrono::steady_clock::time_point started{};
};

void stop_on_frame(void *context, glintfx::gltfx_app &app,
                   const glintfx::gltfx_frame_tick &) noexcept {
    auto &p = *static_cast<stop_probe *>(context);
    if (p.injected) {
        if (p.keys_before_stop.size() >= k_expected_keys || p.send_failed) {
            p.keys_step = p.key_steps;
            if (!p.send_failed) {
                p.driver->tap(glintfx::gltfx_physical_key::letter_s);
            }
            (void)std::fprintf(stdout, "MEASURED app_pump_window.keys_step=%zu\n", p.keys_step);
            app.quit(p.send_failed ? k_keys_timeout_code : k_stop_code);
            return;
        }
        ++p.key_steps;
        if (p.key_steps >= k_max_steps) {
            p.keys_timed_out = true;
            p.keys_step = p.key_steps;
            (void)std::fprintf(stdout, "MEASURED app_pump_window.keys_step=%zu\n", p.keys_step);
            (void)std::fprintf(
                stderr,
                "app_pump_window_test: only %zu of %zu key events arrived in %zu steps "
                "after the send\n",
                p.keys_before_stop.size(), k_expected_keys, k_max_steps);
            app.quit(k_keys_timeout_code);
        }
        return;
    }
    ++p.steps;
    const auto now = std::chrono::steady_clock::now();
    const bool active = app.window().state(glintfx::gltfx_window_state_bit::active);
    const bool focus = app.window().input().has_focus();
    if (active && !p.active_seen) {
        p.active_seen = true;
        p.active_step = p.steps;
        p.active_ms = std::chrono::duration_cast<std::chrono::milliseconds>(now - p.started);
    }
    if (focus && !p.focus_seen) {
        p.focus_seen = true;
        p.focus_step = p.steps;
        p.focus_ms = std::chrono::duration_cast<std::chrono::milliseconds>(now - p.started);
    }
    if (!(active && focus)) {
        if (p.steps >= k_max_steps) {
            p.focus_timed_out = true;
            // Diagnosis only: the steady_clock span since the run started, the steps given, and
            // which of the two bits is still missing. The public API has no query for "the seat
            // has a keyboard", so that is not printed.
            const double elapsed_ms = std::chrono::duration<double, std::milli>(
                                          std::chrono::steady_clock::now() - p.started)
                                          .count();
            (void)std::fprintf(stderr,
                               "app_pump_window_test: focus timeout: %.1f ms steady, %zu steps, "
                               "missing: %s%s, window active bit: %s, window has focus: %s\n",
                               elapsed_ms, p.steps, active ? "" : "active ", focus ? "" : "focus",
                               active ? "yes" : "no", focus ? "yes" : "no");
            app.quit(k_no_focus_code);
        }
        return;
    }
    p.driver->newest_window_is(k_title);
    try {
        p.driver->tap(glintfx::gltfx_physical_key::letter_a);
        p.driver->tap(glintfx::gltfx_physical_key::letter_d);
    } catch (const glintfx::test::case_check_failed &) {
        p.send_failed = true;
    }
    p.injected = true;
    (void)std::fprintf(stdout,
                       "MEASURED app_pump_window.active_step=%zu active_ms=%lld focus_step=%zu "
                       "focus_ms=%lld\n",
                       p.active_step, static_cast<long long>(p.active_ms.count()), p.focus_step,
                       static_cast<long long>(p.focus_ms.count()));
}

void stop_on_render(void *, glintfx::gltfx_app &, const glintfx::gltfx_frame_tick &) noexcept {}

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
void stop_on_event(void *context, glintfx::gltfx_app &,
                   const glintfx::gltfx_input_event &event) noexcept {
    auto &p = *static_cast<stop_probe *>(context);
    if (p.stopping) {
        ++p.events_after_stop;
        return;
    }
    if (event.kind == glintfx::gltfx_input_event_kind::key_pressed ||
        event.kind == glintfx::gltfx_input_event_kind::key_released) {
        p.keys_before_stop.push_back({event.kind, event.physical_key});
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

// P7b: with the window active and focused, real taps of A and D from on_frame deliver the four
// expected key events before the stop; then a tap of S and the quit in the same step. The pump loop
// of on_stop lasts the window, every call is ok, no on_event runs after on_stop starts, and the run
// returns 0.
GLINTFX_TEST(long_stop_with_keys) {
    stop_probe p;
    p.driver = glintfx::parity::make_platform_driver();
    GLINTFX_CHECK(p.driver != nullptr);
    if (p.driver == nullptr) {
        (void)std::fputs(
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
        (void)std::fprintf(stderr,
                           "app_pump_window_test: the window never had both the active bit and the "
                           "focus in %zu steps; the keys were not sent\n",
                           k_max_steps);
    }
    GLINTFX_CHECK(!p.focus_timed_out);
    GLINTFX_CHECK(p.injected);
    GLINTFX_CHECK(!p.send_failed);
    GLINTFX_CHECK(!p.keys_timed_out);
    GLINTFX_CHECK(p.stop_ran);
    report_loop("long_stop_with_keys", p.loop);
    GLINTFX_CHECK(reply.has_value());
    if (reply.has_value()) {
        GLINTFX_CHECK(reply.value() == k_stop_code);
    }
    GLINTFX_CHECK(keys_are_expected(p.keys_before_stop));
    GLINTFX_CHECK(p.events_after_stop == 0);
    GLINTFX_CHECK(p.loop.calls >= k_min_calls);
    GLINTFX_CHECK(p.loop.failed == 0);
    GLINTFX_CHECK(p.loop.seconds >= k_window_seconds);
}
