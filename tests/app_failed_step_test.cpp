// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// tests/app_failed_step_test.cpp - APP-MAIN 2, criterion 9b (os-app-main-2.md, sections 3, 4.3, 6):
// the run must NAME the step that failed. Each case checks two things: the event registry names
// the step, and the failed_step parameter of app_run_engine() carries the same name. The steps are
// the five openings (display, window, context, renderer, loop), start (on_start fails), callbacks
// (a refused run) and run (an error during the loop). Scripted ports, no window: every case runs on
// all systems.

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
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

// True when some captured event carries a field "step" with this value.
bool any_event_names_step(const std::vector<captured> &events, const std::string &step) {
    for (const captured &event : events) {
        for (const auto &[key, value] : event.fields) {
            if (key == "step" && value == step) {
                return true;
            }
        }
    }
    return false;
}

struct ports {
    bool close_requested_flag = false;
    std::size_t tick_count = 0;

    // The opening that fails on purpose, by its step name; empty means that none fails.
    std::string_view fail_at{};
    gltfx_rslt<void> opening(std::string_view step) const noexcept {
        if (step == fail_at) {
            return gltfx_rslt<void>::err(gltfx_err(gltfx_err_code::platform_failure));
        }
        return gltfx_rslt<void>::ok();
    }
    gltfx_rslt<void> open_display() noexcept { return opening("display"); }
    gltfx_rslt<void> open_window(const gltfx_app_desc &) noexcept { return opening("window"); }
    gltfx_rslt<void> open_context(const gltfx_app_desc &) noexcept { return opening("context"); }
    gltfx_rslt<void> open_renderer(const gltfx_app_desc &) noexcept { return opening("renderer"); }
    gltfx_rslt<void> open_loop() noexcept { return opening("loop"); }
    void close_loop() noexcept {}
    void close_renderer() noexcept {}
    void close_context() noexcept {}
    void close_window() noexcept {}
    void close_display() noexcept {}
    gltfx_rslt<gltfx_frame_tick> next_tick() noexcept {
        gltfx_frame_tick tick{};
        tick.frame_index = static_cast<std::uint64_t>(tick_count + 1);
        tick.should_render = true;
        ++tick_count;
        return gltfx_rslt<gltfx_frame_tick>::ok(tick);
    }
    std::span<const gltfx_input_event> input_events() const noexcept { return {}; }
    gltfx_rslt<void> prepare_render() noexcept { return gltfx_rslt<void>::ok(); }
    app_pieces *pieces() noexcept { return nullptr; }
    gltfx_rslt<void> present() noexcept { return gltfx_rslt<void>::ok(); }
    gltfx_rslt<void> pump_events() noexcept { return gltfx_rslt<void>::ok(); }
    bool close_requested() const noexcept { return close_requested_flag || tick_count >= 2; }
};

// A game whose on_start and on_frame fail the run on demand.
struct game {
    bool fail_in_start = false;
    bool fail_in_frame = false;
    bool fail_call_in_start = false;
    bool fail_call_in_stop = false;
    int starts_seen = 0;
    int frames_seen = 0;
    int stops_seen = 0;
};

gltfx_rslt<void> g_on_start(void *context, gltfx_app &) noexcept {
    auto &g = *static_cast<game *>(context);
    ++g.starts_seen;
    if (g.fail_in_start) {
        return gltfx_rslt<void>::err(gltfx_err(gltfx_err_code::platform_failure));
    }
    return gltfx_rslt<void>::ok();
}
gltfx_rslt<void> g_on_start_fail_call(void *context, gltfx_app &app) noexcept {
    ++static_cast<game *>(context)->starts_seen;
    app.fail(gltfx_err(gltfx_err_code::platform_failure));
    return gltfx_rslt<void>::ok();
}
void g_on_stop(void *context, gltfx_app &app) noexcept {
    auto &g = *static_cast<game *>(context);
    ++g.stops_seen;
    if (g.fail_call_in_stop) {
        app.fail(gltfx_err(gltfx_err_code::platform_failure));
    }
}
void g_on_frame(void *context, gltfx_app &app, const gltfx_frame_tick &) noexcept {
    auto &g = *static_cast<game *>(context);
    ++g.frames_seen;
    if (g.fail_in_frame) {
        app.fail(gltfx_err(gltfx_err_code::platform_failure));
    }
}
void g_on_render(void *, gltfx_app &, const gltfx_frame_tick &) noexcept {}

gltfx_app_callbacks callbacks_for(game &g) noexcept {
    gltfx_app_callbacks callbacks{};
    callbacks.context = &g;
    callbacks.on_start = &g_on_start;
    callbacks.on_frame = &g_on_frame;
    callbacks.on_render = &g_on_render;
    callbacks.on_stop = &g_on_stop;
    return callbacks;
}

} // namespace

// 9b: a refused run (on_frame missing) names its step "callbacks" in the registry.
GLINTFX_TEST(refused_run_names_the_step_callbacks) {
    std::vector<captured> events;
    const sink_scope sink(events);
    ports p;
    game g{};
    gltfx_app_callbacks callbacks = callbacks_for(g);
    callbacks.on_frame = nullptr;
    std::string_view named{};
    (void)app_run_engine(p, gltfx_app_desc{}, callbacks, &named);
    GLINTFX_CHECK(any_event_names_step(events, "callbacks"));
    GLINTFX_CHECK(named == "callbacks");
}

// 9b: an error during the loop names its step "run" in the registry.
GLINTFX_TEST(loop_error_names_the_step_run) {
    std::vector<captured> events;
    const sink_scope sink(events);
    ports p;
    game g{};
    g.fail_in_frame = true;
    std::string_view named{};
    (void)app_run_engine(p, gltfx_app_desc{}, callbacks_for(g), &named);
    GLINTFX_CHECK(any_event_names_step(events, "run"));
    GLINTFX_CHECK(named == "run");
    GLINTFX_CHECK(g.frames_seen >= 1);
}

// 9b: each opening that fails names its step, in the registry and in the failed_step parameter.
GLINTFX_TEST(failed_opening_names_its_step) {
    const std::string_view openings[] = {"display", "window", "context", "renderer", "loop"};
    for (const std::string_view step : openings) {
        std::vector<captured> events;
        const sink_scope sink(events);
        ports p;
        p.fail_at = step;
        game g{};
        std::string_view named{};
        (void)app_run_engine(p, gltfx_app_desc{}, callbacks_for(g), &named);
        GLINTFX_CHECK(any_event_names_step(events, std::string(step)));
        GLINTFX_CHECK(named == step);
    }
}

// 9b: a start that fails (on_start returns the error) names its step "start" in failed_step.
GLINTFX_TEST(failed_start_names_the_step_start) {
    std::vector<captured> events;
    const sink_scope sink(events);
    ports p;
    game g{};
    g.fail_in_start = true;
    std::string_view named{};
    (void)app_run_engine(p, gltfx_app_desc{}, callbacks_for(g), &named);
    GLINTFX_CHECK(g.starts_seen == 1);
    GLINTFX_CHECK(named == "start");
}

namespace {
int g_null_context_destroys = 0;
void count_destroy(void *) noexcept { ++g_null_context_destroys; }
} // namespace

// 9b: fail() called by on_start names the step "start", in the registry and in failed_step.
GLINTFX_TEST(fail_call_in_start_names_the_step_start) {
    std::vector<captured> events;
    const sink_scope sink(events);
    ports p;
    game g{};
    gltfx_app_callbacks callbacks = callbacks_for(g);
    callbacks.on_start = &g_on_start_fail_call;
    std::string_view named{};
    (void)app_run_engine(p, gltfx_app_desc{}, callbacks, &named);
    GLINTFX_CHECK(any_event_names_step(events, "start"));
    GLINTFX_CHECK(!any_event_names_step(events, "run"));
    GLINTFX_CHECK(named == "start");
}

// 9b: fail() called by on_stop names the step "stop", once, in the registry and in failed_step.
GLINTFX_TEST(fail_call_in_stop_names_the_step_stop) {
    std::vector<captured> events;
    const sink_scope sink(events);
    ports p;
    game g{};
    g.fail_call_in_stop = true;
    std::string_view named{};
    (void)app_run_engine(p, gltfx_app_desc{}, callbacks_for(g), &named);
    GLINTFX_CHECK(g.stops_seen == 1);
    GLINTFX_CHECK(any_event_names_step(events, "stop"));
    GLINTFX_CHECK(!any_event_names_step(events, "run"));
    GLINTFX_CHECK(named == "stop");
}

// 9b: a start that returns its error is named once, by app_open_failed; no second step line
// repeats it.
GLINTFX_TEST(start_error_is_named_once_by_the_open_line) {
    std::vector<captured> events;
    const sink_scope sink(events);
    ports p;
    game g{};
    g.fail_in_start = true;
    std::string_view named{};
    (void)app_run_engine(p, gltfx_app_desc{}, callbacks_for(g), &named);
    GLINTFX_CHECK(any_event_names_step(events, "start"));
    GLINTFX_CHECK(!any_event_names_step(events, "run"));
    GLINTFX_CHECK(named == "start");
}

// 9b: a handed-over game that failed to allocate (context null, destroy_context set) names its step
// "callbacks" in the registry and in failed_step, and destroy_context is not called: there is no
// game to destroy.
GLINTFX_TEST(null_context_refusal_names_the_step_callbacks) {
    std::vector<captured> events;
    const sink_scope sink(events);
    ports p;
    game g{};
    gltfx_app_callbacks callbacks = callbacks_for(g);
    callbacks.context = nullptr;
    callbacks.destroy_context = &count_destroy;
    g_null_context_destroys = 0;
    std::string_view named{};
    (void)app_run_engine(p, gltfx_app_desc{}, callbacks, &named);
    GLINTFX_CHECK(any_event_names_step(events, "callbacks"));
    GLINTFX_CHECK(named == "callbacks");
    GLINTFX_CHECK(g_null_context_destroys == 0);
}
