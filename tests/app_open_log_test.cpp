// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/core/log/event.hpp>
#include <glintfx/core/log/sink.hpp>
#include <glintfx/core/log/value.hpp>
#include <glintfx/platform/input/input_event.hpp>
#include <glintfx/platform/loop/loop.hpp>

#include "app/app_impl.hpp"
#include "app/app_run.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include <glintfx/app/app.hpp>

// app_open_log_test.cpp - APP-RUN 2b, criteria 4a, 4d and 4f of os-app-run-2.md: the run writes its
// own lines to the framework's event registry (core/log), so a consumer can see WHICH step of the
// opening failed, WHICH optional callbacks are bound, and WHICH present failure came after a quit.
// Each case captures the registry through gltfx_log_set_sink and restores the one it found.
// Scripted ports only, no window: every case runs on all systems.

namespace {

using glintfx::app_pieces;
using glintfx::gltfx_app;
using glintfx::gltfx_app_callbacks;
using glintfx::gltfx_app_desc;
using glintfx::gltfx_err;
using glintfx::gltfx_err_code;
using glintfx::gltfx_frame_tick;
using glintfx::gltfx_input_event;
using glintfx::gltfx_log_event;
using glintfx::gltfx_log_field;
using glintfx::gltfx_log_sink;
using glintfx::gltfx_log_value_kind;
using glintfx::gltfx_rslt;
using glintfx::app::app_run_engine;

// One captured event, flattened to plain strings so a case reads it without the log's own types.
struct captured {
    std::string name;
    std::vector<std::pair<std::string, std::string>> fields;
};

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
void capture(void *context, const gltfx_log_event &event) noexcept {
    auto *out = static_cast<std::vector<captured> *>(context);
    captured record;
    record.name = std::string(event.name());
    for (const gltfx_log_field &field : event.fields()) {
        std::string text;
        if (field.value.kind == gltfx_log_value_kind::text) {
            text = std::string(field.value.as_text.data, field.value.as_text.size);
        } else if (field.value.kind == gltfx_log_value_kind::boolean) {
            text = field.value.as_boolean ? "true" : "false";
        }
        record.fields.emplace_back(std::string(field.name), std::move(text));
    }
    out->push_back(std::move(record));
}

// Installs the capturing sink for one case and puts the previous registration back on exit.
class sink_scope {
  public:
    explicit sink_scope(std::vector<captured> &out) noexcept
        : m_previous(glintfx::gltfx_log_set_sink(
              gltfx_log_sink{.function = &capture,
                             .context = &out,
                             .minimum = glintfx::gltfx_log_severity::info})) {}
    ~sink_scope() { glintfx::gltfx_log_set_sink(m_previous); }
    sink_scope(const sink_scope &) = delete;
    sink_scope &operator=(const sink_scope &) = delete;

  private:
    gltfx_log_sink m_previous;
};

// Counts the events with this name, and returns the value of `field` in the first of them.
std::size_t count_named(const std::vector<captured> &events, const std::string &name) {
    std::size_t total = 0;
    for (const captured &event : events) {
        if (event.name == name) {
            ++total;
        }
    }
    return total;
}

std::string field_of(const captured &event, const std::string &field) {
    for (const auto &[key, value] : event.fields) {
        if (key == field) {
            return value;
        }
    }
    return "<missing>";
}

const captured *first_named(const std::vector<captured> &events, const std::string &name) {
    for (const captured &event : events) {
        if (event.name == name) {
            return &event;
        }
    }
    return nullptr;
}

// Scripted ports. Opening can fail at one step, and present() can fail on demand.
struct ports {
    int fail_open_at = -1; // 0 display .. 4 loop; -1: none
    bool present_fails = false;
    std::size_t ticks_before_close = 2;
    std::size_t tick_count = 0;
    bool current_should_render = true;

    gltfx_rslt<void> step(int index) noexcept {
        if (index == fail_open_at) {
            return gltfx_rslt<void>::err(gltfx_err(gltfx_err_code::invalid_argument));
        }
        return gltfx_rslt<void>::ok();
    }
    gltfx_rslt<void> open_display() noexcept { return step(0); }
    gltfx_rslt<void> open_window(const gltfx_app_desc &) noexcept { return step(1); }
    gltfx_rslt<void> open_context(const gltfx_app_desc &) noexcept { return step(2); }
    gltfx_rslt<void> open_renderer(const gltfx_app_desc &) noexcept { return step(3); }
    gltfx_rslt<void> open_loop() noexcept { return step(4); }
    void close_loop() noexcept {}
    void close_renderer() noexcept {}
    void close_context() noexcept {}
    void close_window() noexcept {}
    void close_display() noexcept {}
    gltfx_rslt<gltfx_frame_tick> next_tick() noexcept {
        gltfx_frame_tick tick{};
        tick.frame_index = static_cast<std::uint64_t>(tick_count + 1);
        tick.should_render = current_should_render;
        ++tick_count;
        return gltfx_rslt<gltfx_frame_tick>::ok(tick);
    }
    std::span<const gltfx_input_event> input_events() const noexcept { return {}; }
    gltfx_rslt<void> prepare_render() noexcept { return gltfx_rslt<void>::ok(); }
    app_pieces *pieces() noexcept { return nullptr; }
    gltfx_rslt<void> present() noexcept {
        if (present_fails) {
            return gltfx_rslt<void>::err(gltfx_err(gltfx_err_code::platform_failure));
        }
        return gltfx_rslt<void>::ok();
    }
    bool close_requested() const noexcept { return tick_count >= ticks_before_close; }
    gltfx_rslt<void> pump_events() noexcept { return gltfx_rslt<void>::ok(); }
};

// A game that can quit in on_frame, and whose optional callbacks can be left null.
struct game {
    bool quit_in_frame = false;
    int quit_code = 0;
    bool with_on_start = true;
    bool with_on_event = true;
    bool with_on_stop = true;
};

gltfx_rslt<void> g_on_start(void *, gltfx_app &) noexcept { return gltfx_rslt<void>::ok(); }
void g_on_event(void *, gltfx_app &, const gltfx_input_event &) noexcept {}
void g_on_stop(void *, gltfx_app &) noexcept {}
void g_on_frame(
    // The callback signature is void *, fixed by the public contract; the game is only read.
    // NOLINTNEXTLINE(misc-const-correctness) reason: the public contract fixes void *.
    void *context, gltfx_app &app, const gltfx_frame_tick &) noexcept {
    const auto &g = *static_cast<const game *>(context);
    if (g.quit_in_frame) {
        app.quit(g.quit_code);
    }
}
void g_on_render(void *, gltfx_app &, const gltfx_frame_tick &) noexcept {}

gltfx_app_callbacks callbacks_for(const game &g) noexcept {
    gltfx_app_callbacks callbacks{};
    callbacks.context = const_cast<game *>(&g);
    callbacks.on_start = g.with_on_start ? &g_on_start : nullptr;
    callbacks.on_event = g.with_on_event ? &g_on_event : nullptr;
    callbacks.on_stop = g.with_on_stop ? &g_on_stop : nullptr;
    callbacks.on_frame = &g_on_frame;
    callbacks.on_render = &g_on_render;
    return callbacks;
}

} // namespace

// Criterion 4a, each of the five openings: the step that failed is named by its own word, once. The
// words are written here, not read from the engine, so a renamed step is a failure of this case.
GLINTFX_TEST(app_open_failure_names_each_step_once) {
    const std::string steps[] = {"display", "window", "context", "renderer", "loop"};
    for (int k = 0; k < 5; ++k) {
        std::vector<captured> events;
        const sink_scope sink(events);
        ports p;
        p.fail_open_at = k;
        const game g{};
        const gltfx_app_desc desc{};
        (void)app_run_engine(p, desc, callbacks_for(g));
        GLINTFX_CHECK(count_named(events, "app_open_failed") == 1);
        const captured *event = first_named(events, "app_open_failed");
        GLINTFX_CHECK(event != nullptr);
        if (event != nullptr) {
            GLINTFX_CHECK(field_of(*event, "step") == steps[static_cast<std::size_t>(k)]);
        }
    }
}

// Criterion 4a: a failing opening names the step that failed, once, in the registry.
GLINTFX_TEST(app_open_failure_names_the_failed_step) {
    std::vector<captured> events;
    const sink_scope sink(events);
    ports p;
    p.fail_open_at = 1; // window
    const game g{};
    const gltfx_app_desc desc{};
    (void)app_run_engine(p, desc, callbacks_for(g));
    GLINTFX_CHECK(count_named(events, "app_open_failed") == 1);
    const captured *event = first_named(events, "app_open_failed");
    GLINTFX_CHECK(event != nullptr);
    if (event != nullptr) {
        GLINTFX_CHECK(field_of(*event, "step") == "window");
    }
}

// Criterion 4a: an error returned by on_start is named as the step "start".
GLINTFX_TEST(app_start_error_is_named_as_start) {
    std::vector<captured> events;
    const sink_scope sink(events);
    ports p;
    const game g{};
    gltfx_app_callbacks callbacks = callbacks_for(g);
    callbacks.on_start = [](void *, gltfx_app &) noexcept -> gltfx_rslt<void> {
        return gltfx_rslt<void>::err(gltfx_err(gltfx_err_code::invalid_argument));
    };
    const gltfx_app_desc desc{};
    (void)app_run_engine(p, desc, callbacks);
    const captured *event = first_named(events, "app_open_failed");
    GLINTFX_CHECK(event != nullptr);
    if (event != nullptr) {
        GLINTFX_CHECK(field_of(*event, "step") == "start");
    }
}

// Criterion 4d: after on_start, one line says which optional callbacks are bound, in both cases.
GLINTFX_TEST(app_bound_callbacks_are_logged_when_bound) {
    std::vector<captured> events;
    const sink_scope sink(events);
    ports p;
    game g;
    g.quit_in_frame = true;
    const gltfx_app_desc desc{};
    (void)app_run_engine(p, desc, callbacks_for(g));
    const captured *event = first_named(events, "app_callbacks");
    GLINTFX_CHECK(event != nullptr);
    if (event != nullptr) {
        GLINTFX_CHECK(field_of(*event, "on_start") == "true");
        GLINTFX_CHECK(field_of(*event, "on_event") == "true");
        GLINTFX_CHECK(field_of(*event, "on_stop") == "true");
    }
}

// Criterion 4d: a null optional callback is logged as false, and the line is still written once.
GLINTFX_TEST(app_bound_callbacks_are_logged_when_null) {
    std::vector<captured> events;
    const sink_scope sink(events);
    ports p;
    game g;
    g.quit_in_frame = true;
    g.with_on_start = false;
    g.with_on_event = false;
    g.with_on_stop = false;
    const gltfx_app_desc desc{};
    (void)app_run_engine(p, desc, callbacks_for(g));
    GLINTFX_CHECK(count_named(events, "app_callbacks") == 1);
    const captured *event = first_named(events, "app_callbacks");
    GLINTFX_CHECK(event != nullptr);
    if (event != nullptr) {
        GLINTFX_CHECK(field_of(*event, "on_start") == "false");
        GLINTFX_CHECK(field_of(*event, "on_event") == "false");
        GLINTFX_CHECK(field_of(*event, "on_stop") == "false");
    }
}

// Criterion 4f: a present failure after quit() does not change the result (the quit's code stands),
// and it is not swallowed: one error line reaches the registry.
GLINTFX_TEST(app_present_failure_after_quit_is_logged_and_quit_stands) {
    std::vector<captured> events;
    const sink_scope sink(events);
    ports p;
    p.present_fails = true;
    game g;
    g.quit_in_frame = true;
    g.quit_code = 7;
    const gltfx_app_desc desc{};
    const gltfx_rslt<int> ran = app_run_engine(p, desc, callbacks_for(g));
    GLINTFX_CHECK(ran.has_value());
    if (ran.has_value()) {
        GLINTFX_CHECK(ran.value() == 7);
    }
    GLINTFX_CHECK(count_named(events, "app_present_failed") == 1);
}
