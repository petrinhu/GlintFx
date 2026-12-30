// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <utility>
#include <vector>

#include <glintfx/app/app.hpp>
#include <glintfx/platform/input/input.hpp>
#include <glintfx/platform/input/input_event.hpp>
#include <glintfx/platform/input/physical_key.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "parity/input_driver.hpp"

// tests/parity/app_input_test.cpp - APP-RUN 2b, criterion 5 of os-app-run-2.md: the events on_event
// receives are the events the window lists, each once and in order. Linux: only inside the Wayland
// container (GL-09), the keys come from its compositor through input_driver; Windows: through
// SendInput.
//
// The run never stops by itself: each step is one tick of the loop, and the case asks for a quit
// only after the expected events arrived or after kMaxSteps ticks. A case that never gets its
// events is reproved with the cause written out, never a fixed sleep.

namespace {

constexpr const char *k_title = "app_input_test";
constexpr std::size_t k_expected_events = 4; // two taps: press and release of each key
constexpr std::size_t k_max_steps = 600;     // the deadline, in ticks of the loop

// One step as the callbacks saw it: what on_event got, and what the window listed in on_frame.
struct step_record {
    std::vector<glintfx::gltfx_input_event> delivered;
    std::vector<glintfx::gltfx_input_event> listed;
};

struct probe {
    step_record current;            // the step in progress: on_event fills it, on_frame closes it
    std::vector<step_record> steps; // the closed steps, in order
    std::size_t delivered_total = 0;
    std::unique_ptr<glintfx::parity::input_driver> driver;
    bool injected = false;
};

// Keys are the only events this case counts. The window also reports focus and pointer events,
// which on_event receives too: they are logged by kind, and checked against the window's list in
// steps_match, but they are not counted as keys.
bool is_key_event(const glintfx::gltfx_input_event &event) {
    return event.kind == glintfx::gltfx_input_event_kind::key_pressed ||
           event.kind == glintfx::gltfx_input_event_kind::key_released;
}

const char *kind_name(glintfx::gltfx_input_event_kind kind) {
    switch (kind) {
    case glintfx::gltfx_input_event_kind::focus_gained:
        return "focus_gained";
    case glintfx::gltfx_input_event_kind::focus_lost:
        return "focus_lost";
    case glintfx::gltfx_input_event_kind::mouse_entered:
        return "mouse_entered";
    case glintfx::gltfx_input_event_kind::mouse_exited:
        return "mouse_exited";
    case glintfx::gltfx_input_event_kind::mouse_moved:
        return "mouse_moved";
    default:
        return "other";
    }
}

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
void on_event(void *context, glintfx::gltfx_app &,
              const glintfx::gltfx_input_event &event) noexcept {
    auto &p = *static_cast<probe *>(context);
    p.current.delivered.push_back(event);
    if (is_key_event(event)) {
        ++p.delivered_total;
        return;
    }
    (void)std::fprintf(stderr, "app_input_test: not counted, a non-key event: %s (kind %u)\n",
                       kind_name(event.kind), static_cast<unsigned>(event.kind));
}

// The keys are sent only once the window has the focus: a key sent before that is lost, and the
// driver can only name a window that is shown, which the focus implies. The keyboard case waits the
// same way (tests/parity/input_keyboard_test.cpp, step_until on has_focus).
void inject_once(probe &p, const glintfx::gltfx_input &input) {
    if (p.injected || !input.has_focus()) {
        return;
    }
    p.driver->newest_window_is(k_title);
    p.driver->tap(glintfx::gltfx_physical_key::letter_a);
    p.driver->tap(glintfx::gltfx_physical_key::letter_d);
    p.injected = true;
}

void close_step(probe &p, glintfx::gltfx_app &app) {
    for (const glintfx::gltfx_input_event &event : app.window().input().events()) {
        p.current.listed.push_back(event);
    }
    p.steps.push_back(std::move(p.current));
    p.current = step_record{};
}

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
void on_frame(void *context, glintfx::gltfx_app &app, const glintfx::gltfx_frame_tick &) noexcept {
    auto &p = *static_cast<probe *>(context);
    inject_once(p, app.window().input());
    close_step(p, app);
    if (p.delivered_total >= k_expected_events || p.steps.size() >= k_max_steps) {
        app.quit(0);
    }
}

void on_render(void *, glintfx::gltfx_app &, const glintfx::gltfx_frame_tick &) noexcept {}

// Same event: the sequence number names it, and the kind and key are read back as well.
bool same_event(const glintfx::gltfx_input_event &a, const glintfx::gltfx_input_event &b) {
    return a.sequence == b.sequence && a.kind == b.kind && a.physical_key == b.physical_key;
}

// True when every step delivered exactly the events it listed, in the same order.
bool steps_match(const std::vector<step_record> &steps) {
    for (const step_record &step : steps) {
        if (step.delivered.size() != step.listed.size()) {
            return false;
        }
        for (std::size_t i = 0; i < step.delivered.size(); ++i) {
            if (!same_event(step.delivered[i], step.listed[i])) {
                return false;
            }
        }
    }
    return true;
}

// The sequence the two taps must produce, written by hand: a press and a release of A, then the
// same for D. The delivered events are compared with this, not only with the window's own list.
struct expected_event {
    glintfx::gltfx_input_event_kind kind;
    glintfx::gltfx_physical_key key;
};
constexpr expected_event k_expected_sequence[k_expected_events] = {
    {glintfx::gltfx_input_event_kind::key_pressed, glintfx::gltfx_physical_key::letter_a},
    {glintfx::gltfx_input_event_kind::key_released, glintfx::gltfx_physical_key::letter_a},
    {glintfx::gltfx_input_event_kind::key_pressed, glintfx::gltfx_physical_key::letter_d},
    {glintfx::gltfx_input_event_kind::key_released, glintfx::gltfx_physical_key::letter_d},
};

// True when every event delivered, across all steps in order, is the expected one at its place,
// and there is no more and no fewer of them.
bool sequence_is_expected(const std::vector<step_record> &steps) {
    std::size_t at = 0;
    for (const step_record &step : steps) {
        for (const glintfx::gltfx_input_event &event : step.delivered) {
            if (!is_key_event(event)) {
                continue;
            }
            if (at >= k_expected_events || event.kind != k_expected_sequence[at].kind ||
                event.physical_key != k_expected_sequence[at].key) {
                return false;
            }
            ++at;
        }
    }
    return at == k_expected_events;
}

} // namespace

// Criterion 5: each step delivers to on_event exactly the events the window listed, once, in order,
// and the expected events did arrive before the deadline.
GLINTFX_TEST(app_input_events_are_the_listed_ones_once_and_in_order) {
    probe p;
    p.driver = glintfx::parity::make_platform_driver();
    GLINTFX_CHECK(p.driver != nullptr);
    if (p.driver == nullptr) {
        (void)std::fputs(
            "app_input_test: the platform driver refused (the guard or the compositor)\n", stderr);
        return;
    }
    glintfx::gltfx_app_desc desc{};
    desc.window.title = k_title;
    desc.window.application_id = "glintfx.app_input_test";
    desc.window.logical_size = glintfx::gltfx_window_size{.width = 64, .height = 64};
    glintfx::gltfx_app_callbacks callbacks{};
    callbacks.context = &p;
    callbacks.on_event = &on_event;
    callbacks.on_frame = &on_frame;
    callbacks.on_render = &on_render;
    (void)glintfx::gltfx_run_app(desc, callbacks);
    if (p.delivered_total != k_expected_events) {
        (void)std::fprintf(
            stderr, "app_input_test: %zu of %zu events arrived before the %zu-tick deadline\n",
            p.delivered_total, k_expected_events, k_max_steps);
    }
    GLINTFX_CHECK(p.delivered_total == k_expected_events);
    GLINTFX_CHECK(sequence_is_expected(p.steps));
    GLINTFX_CHECK(steps_match(p.steps));
}
