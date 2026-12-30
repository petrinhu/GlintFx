// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/core/log/event.hpp>
#include <glintfx/core/log/severity.hpp>
#include <glintfx/core/log/sink.hpp>
#include <glintfx/core/log/value.hpp>
#include <glintfx/platform/input/input_event.hpp>
#include <glintfx/platform/input/physical_key.hpp>
#include <glintfx/platform/loop/loop.hpp>

#include "app/app_impl.hpp"
#include "app/app_run.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include <glintfx/app/app.hpp>

// app_pump_test.cpp - APP-PUMP, criteria P1 to P6, P8 of os-app-pump-v2.md (red first, GL-20).
// Scripted ports only, no window: every case runs on all systems. Each case picks the callback
// that calls pump_events() (the probe), and the probe runs once per run, so a count is exact.
// P3c and P4d are guards by construction: they have no red of their own, and say so below.
// P7 (the real window) lives in tests/parity/app_pump_window_test.cpp, not here.
//
// Against the skeleton (pump_events() returns ok() without reading or refusing), red: P1, P1b,
// P2a-d, P3a, P4a-c, P5a-b, and the P6a/P6b lines are missing. P3c, P4d and P6c are green by
// construction and say so.

namespace {

using glintfx::app_pieces;
using glintfx::gltfx_app;
using glintfx::gltfx_app_callbacks;
using glintfx::gltfx_app_desc;
using glintfx::gltfx_err;
using glintfx::gltfx_err_code;
using glintfx::gltfx_frame_tick;
using glintfx::gltfx_input_event;
using glintfx::gltfx_input_event_kind;
using glintfx::gltfx_log_event;
using glintfx::gltfx_log_field;
using glintfx::gltfx_log_severity;
using glintfx::gltfx_log_sink;
using glintfx::gltfx_log_value_kind;
using glintfx::gltfx_physical_key;
using glintfx::gltfx_rslt;
using glintfx::app::app_run_engine;

// Where the probe calls pump_events(). `none` means the callbacks never call it.
enum class site : std::uint8_t { none, start, frame, render, event, stop };

// What the game did and asked for. The probe runs once per run, at `call_at`, and records the
// reply of every pump_events() call it makes.
struct probe_game {
    site call_at = site::none;
    int start_pump_times = 1;
    int stop_pump_times = 1;
    int start_quit_code = -1; // quit() in on_start, after the probe; -1: none
    bool start_returns_error = false;
    int quit_at_frame = 0; // quit() in on_frame when the frame count reaches this; 0: none
    int quit_code = 0;
    bool probed = false;
    int pump_calls = 0;
    int pump_ok = 0;
    bool last_is_ok = false;
    gltfx_err_code last_code = gltfx_err_code::unknown; // set by every probe; a case reads it only
                                                        // after checking pump_calls
    std::string last_rejected;
    int frames = 0;
    int renders = 0;
    int events = 0;
    int stops = 0;
    int events_at_stop_entry = -1;
    std::vector<gltfx_physical_key> seen_keys{};
};

void run_probe(probe_game &g, gltfx_app &app) {
    const gltfx_rslt<void> reply = app.pump_events();
    ++g.pump_calls;
    g.last_is_ok = reply.has_value();
    if (reply.has_value()) {
        ++g.pump_ok;
        return;
    }
    g.last_code = reply.err().code();
    g.last_rejected = std::string(reply.err().rejected_value());
}

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
gltfx_rslt<void> cb_start(void *context, gltfx_app &app) noexcept {
    auto &g = *static_cast<probe_game *>(context);
    if (g.call_at == site::start && !g.probed) {
        g.probed = true;
        for (int i = 0; i < g.start_pump_times; ++i) {
            run_probe(g, app);
        }
    }
    if (g.start_quit_code >= 0) {
        app.quit(g.start_quit_code);
    }
    if (g.start_returns_error) {
        return gltfx_rslt<void>::err(gltfx_err(gltfx_err_code::invalid_argument));
    }
    return gltfx_rslt<void>::ok();
}

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
void cb_event(void *context, gltfx_app &app, const gltfx_input_event &event) noexcept {
    auto &g = *static_cast<probe_game *>(context);
    ++g.events;
    g.seen_keys.push_back(event.physical_key);
    if (g.call_at == site::event && !g.probed) {
        g.probed = true;
        run_probe(g, app);
    }
}

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
void cb_frame(void *context, gltfx_app &app, const gltfx_frame_tick &) noexcept {
    auto &g = *static_cast<probe_game *>(context);
    ++g.frames;
    if (g.call_at == site::frame && !g.probed) {
        g.probed = true;
        run_probe(g, app);
    }
    if (g.quit_at_frame > 0 && g.frames == g.quit_at_frame) {
        app.quit(g.quit_code);
    }
}

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
void cb_render(void *context, gltfx_app &app, const gltfx_frame_tick &) noexcept {
    auto &g = *static_cast<probe_game *>(context);
    ++g.renders;
    if (g.call_at == site::render && !g.probed) {
        g.probed = true;
        run_probe(g, app);
    }
}

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
void cb_stop(void *context, gltfx_app &app) noexcept {
    auto &g = *static_cast<probe_game *>(context);
    ++g.stops;
    g.events_at_stop_entry = g.events;
    if (g.call_at == site::stop && !g.probed) {
        g.probed = true;
        for (int i = 0; i < g.stop_pump_times; ++i) {
            run_probe(g, app);
        }
    }
}

gltfx_app_callbacks callbacks_for(probe_game &g) noexcept {
    gltfx_app_callbacks callbacks{};
    callbacks.context = &g;
    callbacks.on_start = &cb_start;
    callbacks.on_event = &cb_event;
    callbacks.on_frame = &cb_frame;
    callbacks.on_render = &cb_render;
    callbacks.on_stop = &cb_stop;
    return callbacks;
}

// Scripted ports. Every opening succeeds. pump_events() counts its reads, and each read can fail
// with a code and queue a key for the next tick, by its own index: read i fails with read_codes[i]
// while i is in range, and read i queues keys_per_read[i] while i is in range.
struct pump_ports {
    std::vector<gltfx_err_code> read_codes{};
    std::vector<gltfx_physical_key> keys_per_read{};
    std::vector<gltfx_input_event> pending{};
    std::vector<gltfx_input_event> current{};
    int pump_reads = 0;
    std::size_t ticks_before_close = 1;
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
        current = std::move(pending);
        pending.clear();
        ++tick_count;
        return gltfx_rslt<gltfx_frame_tick>::ok(tick);
    }
    std::span<const gltfx_input_event> input_events() const noexcept { return current; }
    gltfx_rslt<void> prepare_render() noexcept { return gltfx_rslt<void>::ok(); }
    app_pieces *pieces() noexcept { return nullptr; }
    gltfx_rslt<void> present() noexcept { return gltfx_rslt<void>::ok(); }
    bool close_requested() const noexcept { return tick_count >= ticks_before_close; }

    // NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
    gltfx_rslt<void> pump_events() noexcept {
        const std::size_t index = static_cast<std::size_t>(pump_reads);
        ++pump_reads;
        if (index < keys_per_read.size()) {
            gltfx_input_event event{};
            event.kind = gltfx_input_event_kind::key_pressed;
            event.physical_key = keys_per_read[index];
            pending.push_back(event);
        }
        if (index < read_codes.size()) {
            gltfx_err error(read_codes[index]);
            error.with_rejected_value("pump");
            return gltfx_rslt<void>::err(error);
        }
        return gltfx_rslt<void>::ok();
    }
};

// One captured registry event, flattened so a case reads it without the log's types.
struct captured {
    std::string name;
    std::string category;
    gltfx_log_severity severity = gltfx_log_severity::unknown;
    std::vector<std::pair<std::string, std::string>> fields;
};

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
void capture(void *context, const gltfx_log_event &event) noexcept {
    auto *out = static_cast<std::vector<captured> *>(context);
    captured record;
    record.name = std::string(event.name());
    record.category = std::string(event.category());
    record.severity = event.severity();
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
        : m_previous(glintfx::gltfx_log_set_sink(gltfx_log_sink{
              .function = &capture, .context = &out, .minimum = gltfx_log_severity::info})) {}
    ~sink_scope() { glintfx::gltfx_log_set_sink(m_previous); }
    sink_scope(const sink_scope &) = delete;
    sink_scope &operator=(const sink_scope &) = delete;

  private:
    gltfx_log_sink m_previous;
};

std::size_t count_named(const std::vector<captured> &events, const std::string &name) {
    std::size_t total = 0;
    for (const captured &event : events) {
        if (event.name == name) {
            ++total;
        }
    }
    return total;
}

std::size_t count_prefixed(const std::vector<captured> &events, const std::string &prefix) {
    std::size_t total = 0;
    for (const captured &event : events) {
        if (event.name.rfind(prefix, 0) == 0) {
            ++total;
        }
    }
    return total;
}

const captured *first_named(const std::vector<captured> &events, const std::string &name) {
    for (const captured &event : events) {
        if (event.name == name) {
            return &event;
        }
    }
    return nullptr;
}

std::string field_of(const captured &event, const std::string &field) {
    for (const auto &[key, value] : event.fields) {
        if (key == field) {
            return value;
        }
    }
    return "<missing>";
}

// Compile-time promises of P8: noexcept, the return type, and the size of the public class.
static_assert(noexcept(std::declval<gltfx_app &>().pump_events()),
              "P8: gltfx_app::pump_events() is noexcept");
static_assert(std::is_same_v<decltype(std::declval<gltfx_app &>().pump_events()), gltfx_rslt<void>>,
              "P8: gltfx_app::pump_events() returns gltfx_rslt<void>");
static_assert(sizeof(gltfx_app) == sizeof(void *), "P8: gltfx_app keeps its size");

} // namespace

// P1: in on_start, each call reads the system once and returns ok. Three calls, three reads. No
// line is logged for an accepted call (P6c).
GLINTFX_TEST(app_pump_start_reads_each_call) {
    std::vector<captured> events;
    const sink_scope sink(events);
    probe_game g;
    g.call_at = site::start;
    g.start_pump_times = 3;
    g.quit_at_frame = 1;
    pump_ports p;
    const gltfx_rslt<int> ran = app_run_engine(p, gltfx_app_desc{}, callbacks_for(g));
    GLINTFX_CHECK(ran.has_value());
    GLINTFX_CHECK(g.pump_calls == 3);
    GLINTFX_CHECK(g.pump_ok == 3);
    GLINTFX_CHECK(p.pump_reads == 3);
    GLINTFX_CHECK(count_prefixed(events, "app_pump") == 0);
}

// P1b, the positive twin of P3c and P4d: what on_start reads reaches the first step, in order, each
// event once. Without this, the two guards would pass with no delivery at all.
GLINTFX_TEST(app_pump_start_reads_reach_the_first_step) {
    probe_game g;
    g.call_at = site::start;
    g.start_pump_times = 2;
    g.quit_at_frame = 1;
    pump_ports p;
    p.keys_per_read = {gltfx_physical_key::letter_a, gltfx_physical_key::letter_d};
    const gltfx_rslt<int> ran = app_run_engine(p, gltfx_app_desc{}, callbacks_for(g));
    GLINTFX_CHECK(ran.has_value());
    GLINTFX_CHECK(g.events == 2);
    const std::vector<gltfx_physical_key> expected{gltfx_physical_key::letter_a,
                                                   gltfx_physical_key::letter_d};
    GLINTFX_CHECK(g.seen_keys == expected);
}

// P2a-c: from on_frame, on_render and on_event, the call is refused by value with invalid_argument
// and "pump_events" as the rejected value. The port is not read, one line app_pump_refused goes to
// the registry with phase "frames" (P6a), and the run goes on to quit(5) in its second frame.
namespace {

void expect_refused_in_frames(site where) {
    std::vector<captured> events;
    const sink_scope sink(events);
    probe_game g;
    g.call_at = where;
    g.quit_at_frame = 2;
    g.quit_code = 5;
    pump_ports p;
    p.ticks_before_close = 2;
    p.keys_per_read = {};
    if (where == site::event) {
        p.pending.push_back(gltfx_input_event{});
    }
    const gltfx_rslt<int> ran = app_run_engine(p, gltfx_app_desc{}, callbacks_for(g));
    GLINTFX_CHECK(g.pump_calls == 1);
    GLINTFX_CHECK(!g.last_is_ok);
    GLINTFX_CHECK(g.last_code == gltfx_err_code::invalid_argument);
    GLINTFX_CHECK(g.last_rejected == "pump_events");
    GLINTFX_CHECK(p.pump_reads == 0);
    GLINTFX_CHECK(g.frames == 2);
    GLINTFX_CHECK(ran.has_value());
    if (ran.has_value()) {
        GLINTFX_CHECK(ran.value() == 5);
    }
    GLINTFX_CHECK(count_named(events, "app_pump_refused") == 1);
    const captured *line = first_named(events, "app_pump_refused");
    GLINTFX_CHECK(line != nullptr);
    if (line != nullptr) {
        GLINTFX_CHECK(line->severity == gltfx_log_severity::warn);
        GLINTFX_CHECK(line->category == "app");
        GLINTFX_CHECK(field_of(*line, "phase") == "frames");
    }
}

} // namespace

GLINTFX_TEST(app_pump_refused_in_frame) { expect_refused_in_frames(site::frame); }
GLINTFX_TEST(app_pump_refused_in_render) { expect_refused_in_frames(site::render); }
GLINTFX_TEST(app_pump_refused_in_event) { expect_refused_in_frames(site::event); }

// P2d: a gltfx_app over an app_impl that is in no phase (none, as before the run and after it)
// refuses the same way, with phase "none" in the line, and decides nothing.
GLINTFX_TEST(app_pump_refused_outside_run) {
    std::vector<captured> events;
    const sink_scope sink(events);
    glintfx::app_impl impl{};
    gltfx_app app = glintfx::app_impl::handle_of(impl);
    const gltfx_rslt<void> reply = app.pump_events();
    GLINTFX_CHECK(reply.has_error());
    if (reply.has_error()) {
        GLINTFX_CHECK(reply.err().code() == gltfx_err_code::invalid_argument);
        GLINTFX_CHECK(reply.err().rejected_value() == "pump_events");
    }
    GLINTFX_CHECK(!impl.decided());
    GLINTFX_CHECK(count_named(events, "app_pump_refused") == 1);
    const captured *line = first_named(events, "app_pump_refused");
    GLINTFX_CHECK(line != nullptr);
    if (line != nullptr) {
        GLINTFX_CHECK(field_of(*line, "phase") == "none");
    }
}

// P3a: in on_stop, after quit(3) in the first frame, one call reads once and returns ok, and the
// run returns 3. No line is logged for the accepted call (P6c).
GLINTFX_TEST(app_pump_stop_reads) {
    std::vector<captured> events;
    const sink_scope sink(events);
    probe_game g;
    g.call_at = site::stop;
    g.quit_at_frame = 1;
    g.quit_code = 3;
    pump_ports p;
    const gltfx_rslt<int> ran = app_run_engine(p, gltfx_app_desc{}, callbacks_for(g));
    GLINTFX_CHECK(g.pump_calls == 1);
    GLINTFX_CHECK(g.last_is_ok);
    GLINTFX_CHECK(p.pump_reads == 1);
    GLINTFX_CHECK(ran.has_value());
    if (ran.has_value()) {
        GLINTFX_CHECK(ran.value() == 3);
    }
    GLINTFX_CHECK(count_prefixed(events, "app_pump") == 0);
}

// P3c, GUARD BY CONSTRUCTION, no red of its own: the port queues two keys on the two reads of
// on_stop, and no step follows, so none of them reaches on_event. The count of on_event is the same
// when on_stop starts and when the run ends.
GLINTFX_TEST(app_pump_stop_reads_reach_no_event) {
    probe_game g;
    g.call_at = site::stop;
    g.stop_pump_times = 2;
    g.quit_at_frame = 1;
    pump_ports p;
    p.keys_per_read = {gltfx_physical_key::letter_a, gltfx_physical_key::letter_d};
    const gltfx_rslt<int> ran = app_run_engine(p, gltfx_app_desc{}, callbacks_for(g));
    GLINTFX_CHECK(ran.has_value());
    GLINTFX_CHECK(p.pump_reads == 2);
    GLINTFX_CHECK(g.events == g.events_at_stop_entry);
    GLINTFX_CHECK(g.events == 0);
}

// P4a: a read that fails in on_start ends the run with the port's error (same code and the same
// rejected value), although on_start returns ok(). No frame runs, on_stop runs once, one line
// app_pump_failed is written with code "platform_failure" (P6b).
GLINTFX_TEST(app_pump_start_failure_decides) {
    std::vector<captured> events;
    const sink_scope sink(events);
    probe_game g;
    g.call_at = site::start;
    pump_ports p;
    p.read_codes = {gltfx_err_code::platform_failure};
    std::string_view named{};
    const gltfx_rslt<int> ran = app_run_engine(p, gltfx_app_desc{}, callbacks_for(g), &named);
    GLINTFX_CHECK(!ran.has_value());
    if (!ran.has_value()) {
        GLINTFX_CHECK(ran.err().code() == gltfx_err_code::platform_failure);
        GLINTFX_CHECK(ran.err().rejected_value() == "pump");
    }
    GLINTFX_CHECK(g.frames == 0);
    GLINTFX_CHECK(g.stops == 1);
    GLINTFX_CHECK(!g.last_is_ok);
    GLINTFX_CHECK(count_named(events, "app_pump_failed") == 1);
    const captured *line = first_named(events, "app_pump_failed");
    GLINTFX_CHECK(line != nullptr);
    if (line != nullptr) {
        GLINTFX_CHECK(line->severity == gltfx_log_severity::err);
        GLINTFX_CHECK(line->category == "app");
        GLINTFX_CHECK(field_of(*line, "code") == "platform_failure");
    }
    const captured *step_line = first_named(events, "app_step_failed");
    GLINTFX_CHECK(step_line != nullptr);
    if (step_line != nullptr) {
        GLINTFX_CHECK(field_of(*step_line, "step") == "start");
    }
    GLINTFX_CHECK(named == "start");
}

// P4b: the read fails with E1 and then on_start returns E2. The run returns E1: the first decision.
GLINTFX_TEST(app_pump_start_failure_first_wins) {
    probe_game g;
    g.call_at = site::start;
    g.start_returns_error = true;
    pump_ports p;
    p.read_codes = {gltfx_err_code::platform_failure};
    const gltfx_rslt<int> ran = app_run_engine(p, gltfx_app_desc{}, callbacks_for(g));
    GLINTFX_CHECK(!ran.has_value());
    if (!ran.has_value()) {
        GLINTFX_CHECK(ran.err().code() == gltfx_err_code::platform_failure);
    }
}

// P4c: after a failed read, a second call in the same on_start reaches the port (two reads), gets
// its own error back, and the run keeps the first error. One app_pump_failed line per failed call.
GLINTFX_TEST(app_pump_start_failure_second_call) {
    std::vector<captured> events;
    const sink_scope sink(events);
    probe_game g;
    g.call_at = site::start;
    g.start_pump_times = 2;
    pump_ports p;
    p.read_codes = {gltfx_err_code::platform_failure, gltfx_err_code::invalid_argument};
    const gltfx_rslt<int> ran = app_run_engine(p, gltfx_app_desc{}, callbacks_for(g));
    GLINTFX_CHECK(p.pump_reads == 2);
    GLINTFX_CHECK(g.last_code == gltfx_err_code::invalid_argument);
    GLINTFX_CHECK(!ran.has_value());
    if (!ran.has_value()) {
        GLINTFX_CHECK(ran.err().code() == gltfx_err_code::platform_failure);
    }
    GLINTFX_CHECK(count_named(events, "app_pump_failed") == 2);
}

// P4d, GUARD BY CONSTRUCTION, no red of its own: on_start reads once (the port has a key to queue)
// and then quit(4). The run ends in on_start, so no step runs and the key reaches no on_event.
GLINTFX_TEST(app_pump_start_quit_reaches_no_event) {
    probe_game g;
    g.call_at = site::start;
    g.start_quit_code = 4;
    pump_ports p;
    p.keys_per_read = {gltfx_physical_key::letter_a};
    const gltfx_rslt<int> ran = app_run_engine(p, gltfx_app_desc{}, callbacks_for(g));
    GLINTFX_CHECK(ran.has_value());
    if (ran.has_value()) {
        GLINTFX_CHECK(ran.value() == 4);
    }
    GLINTFX_CHECK(g.events == 0);
    GLINTFX_CHECK(g.frames == 0);
}

// P5a: a read that fails in on_stop, after quit(3), returns the error to its caller, and the run
// keeps 3. One app_pump_failed line.
GLINTFX_TEST(app_pump_stop_failure_after_quit) {
    std::vector<captured> events;
    const sink_scope sink(events);
    probe_game g;
    g.call_at = site::stop;
    g.quit_at_frame = 1;
    g.quit_code = 3;
    pump_ports p;
    p.read_codes = {gltfx_err_code::platform_failure};
    const gltfx_rslt<int> ran = app_run_engine(p, gltfx_app_desc{}, callbacks_for(g));
    GLINTFX_CHECK(!g.last_is_ok);
    GLINTFX_CHECK(ran.has_value());
    if (ran.has_value()) {
        GLINTFX_CHECK(ran.value() == 3);
    }
    GLINTFX_CHECK(count_named(events, "app_pump_failed") == 1);
}

// P5b: without any decision before on_stop (the window asked to close), the failed read decides the
// run, which returns the error.
GLINTFX_TEST(app_pump_stop_failure_decides) {
    std::vector<captured> events;
    const sink_scope sink(events);
    probe_game g;
    g.call_at = site::stop;
    pump_ports p;
    p.read_codes = {gltfx_err_code::platform_failure};
    std::string_view named{};
    const gltfx_rslt<int> ran = app_run_engine(p, gltfx_app_desc{}, callbacks_for(g), &named);
    GLINTFX_CHECK(!ran.has_value());
    if (!ran.has_value()) {
        GLINTFX_CHECK(ran.err().code() == gltfx_err_code::platform_failure);
    }
    GLINTFX_CHECK(count_named(events, "app_pump_failed") == 1);
    const captured *step_line = first_named(events, "app_step_failed");
    GLINTFX_CHECK(step_line != nullptr);
    if (step_line != nullptr) {
        GLINTFX_CHECK(field_of(*step_line, "step") == "stop");
    }
    GLINTFX_CHECK(named == "stop");
}
