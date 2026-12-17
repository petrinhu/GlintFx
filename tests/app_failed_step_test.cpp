// SPDX-License-Identifier: AGPL-3.0-or-later
// tests/app_failed_step_test.cpp - APP-MAIN 2, criterion 9b and step 3 (os-app-main-2.md, sections
// 3, 4.3 and 6): the run must NAME the step that failed, for the two steps the registry does not
// name yet: "callbacks" (a refused run) and "run" (an error during the loop). The openings and
// "start" are already named by app_open_log_test (APP-RUN 2b), and are not repeated here.
//
// The name is read from the event registry (core/log), so this test needs no new parameter on
// app_run_engine(): the parameter failed_step of step 3 is added later, in app_run.hpp, and this
// test then also asserts it. Scripted ports, no window: every case runs on all systems.
//
// RED, SEEN: the engine does not write a step named "callbacks" or "run" today, so both cases fail
// at run time (see the log kept in the scratchpad).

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

    gltfx_rslt<void> open_display() noexcept { return gltfx_rslt<void>::ok(); }
    gltfx_rslt<void> open_window(const gltfx_app_desc &) noexcept { return gltfx_rslt<void>::ok(); }
    gltfx_rslt<void> open_context(const gltfx_app_desc &) noexcept {
        return gltfx_rslt<void>::ok();
    }
    gltfx_rslt<void> open_renderer(const gltfx_app_desc &) noexcept {
        return gltfx_rslt<void>::ok();
    }
    gltfx_rslt<void> open_loop() noexcept { return gltfx_rslt<void>::ok(); }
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
    bool close_requested() const noexcept { return close_requested_flag || tick_count >= 2; }
};

// A game whose on_frame fails the run on demand.
struct game {
    bool fail_in_frame = false;
    int frames_seen = 0;
};

gltfx_rslt<void> g_on_start(void *, gltfx_app &) noexcept { return gltfx_rslt<void>::ok(); }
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
    (void)app_run_engine(p, gltfx_app_desc{}, callbacks);
    GLINTFX_CHECK(any_event_names_step(events, "callbacks"));
}

// 9b: an error during the loop names its step "run" in the registry.
GLINTFX_TEST(loop_error_names_the_step_run) {
    std::vector<captured> events;
    const sink_scope sink(events);
    ports p;
    game g{};
    g.fail_in_frame = true;
    (void)app_run_engine(p, gltfx_app_desc{}, callbacks_for(g));
    GLINTFX_CHECK(any_event_names_step(events, "run"));
    GLINTFX_CHECK(g.frames_seen >= 1);
}
