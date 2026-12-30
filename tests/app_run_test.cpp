// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <thread>
#include <vector>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/core/fixed_step.hpp>
#include <glintfx/core/log/event.hpp>
#include <glintfx/core/log/severity.hpp>
#include <glintfx/core/log/sink.hpp>
#include <glintfx/core/time.hpp>
#include <glintfx/platform/asset/file.hpp>
#include <glintfx/platform/input/input_event.hpp>
#include <glintfx/platform/loop/loop.hpp>

#include "app/app_impl.hpp"
#include "app/app_run.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include <glintfx/app/app.hpp>

// app_run_test.cpp - APP-RUN, parte 1 (the run's contract,
// criteria 1, 2, 3, 6, 14, 15 and 16). The pure engine app_run_engine() is driven by
// scripted doubles, never by a window, a display or a GL context: every case runs on all
// systems. Each case is one behaviour, named in its own GLINTFX_TEST.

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
using glintfx::gltfx_rslt;
using glintfx::app::app_run_engine;

// Scripted stand-in for every port the engine needs. Each call appends its name to `log`,
// so a case reads the whole order of the run as one vector of strings.
struct fake_ports {
    std::vector<std::string> *log = nullptr;
    int fail_open_at = -1; // open index (0 display .. 4 loop) that fails, -1: none
    std::size_t ticks_before_close = 1;
    bool tick_fails = false;
    std::vector<std::vector<gltfx_input_event>> events_per_tick{};
    std::size_t tick_index = 0;
    std::vector<gltfx_input_event> current{};
    // The elapsed time of each tick, cycled: varied on purpose, so a tick that is replaced or
    // reused shows up in the comparison (criterion 15).
    std::vector<std::int64_t> elapsed_ns_per_tick{16'000'000};
    // Every tick the port produced, in order: the reference the engine's ticks are compared to.
    std::vector<gltfx_frame_tick> produced{};

    gltfx_rslt<void> open_step(int index, const char *name) {
        log->emplace_back(name);
        if (index == fail_open_at) {
            return gltfx_rslt<void>::err(gltfx_err(gltfx_err_code::invalid_argument));
        }
        return gltfx_rslt<void>::ok();
    }
    // NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
    gltfx_rslt<void> open_display() noexcept { return open_step(0, "open_display"); }
    // NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
    gltfx_rslt<void> open_window(const gltfx_app_desc &) noexcept {
        return open_step(1, "open_window");
    }
    // NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
    gltfx_rslt<void> open_context(const gltfx_app_desc &) noexcept {
        return open_step(2, "open_context");
    }
    // NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
    gltfx_rslt<void> open_renderer(const gltfx_app_desc &) noexcept {
        return open_step(3, "open_renderer");
    }
    // NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
    gltfx_rslt<void> open_loop() noexcept { return open_step(4, "open_loop"); }

    // NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
    void close_loop() noexcept { log->emplace_back("close_loop"); }
    // NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
    void close_renderer() noexcept { log->emplace_back("close_renderer"); }
    // NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
    void close_context() noexcept { log->emplace_back("close_context"); }
    // NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
    void close_window() noexcept { log->emplace_back("close_window"); }
    // NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
    void close_display() noexcept { log->emplace_back("close_display"); }

    // NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
    gltfx_rslt<gltfx_frame_tick> next_tick() noexcept {
        log->emplace_back("tick");
        if (tick_fails) {
            return gltfx_rslt<gltfx_frame_tick>::err(gltfx_err(gltfx_err_code::invalid_argument));
        }
        current = tick_index < events_per_tick.size() ? events_per_tick[tick_index]
                                                      : std::vector<gltfx_input_event>{};
        gltfx_frame_tick tick{};
        tick.elapsed = glintfx::gltfx_duration{
            .nanoseconds = elapsed_ns_per_tick[tick_index % elapsed_ns_per_tick.size()]};
        tick.frame_index = static_cast<std::uint64_t>(tick_index + 1);
        tick.should_render = true;
        produced.push_back(tick);
        ++tick_index;
        return gltfx_rslt<gltfx_frame_tick>::ok(tick);
    }
    std::span<const gltfx_input_event> input_events() const noexcept { return current; }
    // NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
    gltfx_rslt<void> present() noexcept {
        log->emplace_back("present");
        return gltfx_rslt<void>::ok();
    }
    // APP-RUN 2b, criterion 4c: the background is armed before on_render, through this port.
    app_pieces *pieces() noexcept { return nullptr; }
    // Logged only where a case asks for it, so the sequences of the other cases stay as they were.
    bool log_prepare = false;
    // NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
    gltfx_rslt<void> prepare_render() noexcept {
        if (log_prepare) {
            log->emplace_back("prepare_render");
        }
        return gltfx_rslt<void>::ok();
    }
    bool close_requested() const noexcept { return tick_index >= ticks_before_close; }
    gltfx_rslt<void> pump_events() noexcept { return gltfx_rslt<void>::ok(); }
};

// Where, in the run, a case makes its own decision (quit or fail).
enum class at : std::uint8_t { none, start, event, frame, render, stop };

// The game: the engine's callbacks write to the same log as the ports, and the case
// configures when (and whether) the game asks to end.
struct scripted_game {
    std::vector<std::string> *log = nullptr;
    fake_ports *ports = nullptr;
    at first = at::none;
    bool first_is_fail = false;
    int first_code = 0;
    at second = at::none;
    int second_code = 0;
    bool second_is_fail = false;
    bool start_error = false;
    gltfx_err start_failure{gltfx_err_code::invalid_argument};
    bool nest_on_frame = false;
    bool nest_on_start = false;
    // The nested call hands its own game to the engine with destroy_context set, so a refusal
    // that destroys it can be counted in the log.
    bool inner_with_destroy = false;
    std::string inner_rejected{};
    bool inner_refused = false;
    std::vector<gltfx_frame_tick> seen_ticks{};
};

void maybe_decide(const scripted_game &g, at here, gltfx_app &app) noexcept {
    if (g.first == here) {
        if (g.first_is_fail) {
            app.fail(gltfx_err(gltfx_err_code::invalid_argument).with_path("user.fail"));
        } else {
            app.quit(g.first_code);
        }
    }
    if (g.second == here) {
        if (g.second_is_fail) {
            app.fail(gltfx_err(gltfx_err_code::invalid_argument).with_path("second.fail"));
        } else {
            app.quit(g.second_code);
        }
    }
}

void nested_call(scripted_game &g) noexcept;

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
gltfx_rslt<void> cb_start(void *c, gltfx_app &app) noexcept {
    auto &g = *static_cast<scripted_game *>(c);
    g.log->emplace_back("start");
    if (g.nest_on_start) {
        g.nest_on_start = false;
        nested_call(g);
    }
    maybe_decide(g, at::start, app);
    if (g.start_error) {
        return gltfx_rslt<void>::err(g.start_failure);
    }
    return gltfx_rslt<void>::ok();
}

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
void cb_event(void *c, gltfx_app &app, const gltfx_input_event &) noexcept {
    const auto &g = *static_cast<scripted_game *>(c);
    g.log->emplace_back("event");
    maybe_decide(g, at::event, app);
}

void noop_frame(void *, gltfx_app &, const gltfx_frame_tick &) noexcept {}
void noop_render(void *, gltfx_app &, const gltfx_frame_tick &) noexcept {}

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
void cb_frame(void *c, gltfx_app &app, const gltfx_frame_tick &tick) noexcept {
    auto &g = *static_cast<scripted_game *>(c);
    g.log->emplace_back("frame");
    g.seen_ticks.push_back(tick);
    if (g.nest_on_frame) {
        g.nest_on_frame = false;
        nested_call(g);
    }
    maybe_decide(g, at::frame, app);
}

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
void cb_render(void *c, gltfx_app &app, const gltfx_frame_tick &) noexcept {
    const auto &g = *static_cast<scripted_game *>(c);
    g.log->emplace_back("render");
    maybe_decide(g, at::render, app);
}

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
void cb_stop(void *c, gltfx_app &app) noexcept {
    const auto &g = *static_cast<scripted_game *>(c);
    g.log->emplace_back("stop");
    maybe_decide(g, at::stop, app);
}

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
void cb_destroy(void *c) noexcept {
    const auto &g = *static_cast<scripted_game *>(c);
    g.log->emplace_back("destroy");
}

// A second run, started from inside a callback of the first. Its refusal is recorded in the game.
// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
void nested_call(scripted_game &g) noexcept {
    gltfx_app_callbacks inner{};
    inner.context = &g;
    inner.on_frame = noop_frame;
    inner.on_render = noop_render;
    inner.destroy_context = g.inner_with_destroy ? cb_destroy : nullptr;
    gltfx_app_desc desc{};
    const gltfx_rslt<int> refused = app_run_engine(*g.ports, desc, inner);
    g.inner_refused = refused.has_error();
    if (refused.has_error()) {
        g.inner_rejected = std::string(refused.err().rejected_value());
    }
}

gltfx_app_callbacks callbacks_for(scripted_game &g, bool with_destroy) {
    gltfx_app_callbacks cb{};
    cb.context = &g;
    cb.on_start = cb_start;
    cb.on_frame = cb_frame;
    cb.on_render = cb_render;
    cb.on_event = cb_event;
    cb.on_stop = cb_stop;
    cb.destroy_context = with_destroy ? cb_destroy : nullptr;
    return cb;
}

gltfx_input_event key_event(std::uint64_t sequence) {
    gltfx_input_event e{};
    e.sequence = sequence;
    e.kind = gltfx_input_event_kind::key_pressed;
    return e;
}

const std::vector<std::string> k_open_names{"open_display", "open_window", "open_context",
                                            "open_renderer", "open_loop"};
const std::vector<std::string> k_close_names{"close_display", "close_window", "close_context",
                                             "close_renderer", "close_loop"};

// The full log of a run that opens everything, runs one tick with `events` events, and
// ends at the close request. Used as the baseline the other cases vary from.
std::vector<std::string> expected_full_run_log(std::vector<std::string> middle) {
    std::vector<std::string> out = k_open_names;
    out.emplace_back("start");
    out.insert(out.end(), middle.begin(), middle.end());
    out.emplace_back("stop");
    out.emplace_back("destroy");
    for (auto it = k_close_names.rbegin(); it != k_close_names.rend(); ++it) {
        out.push_back(*it);
    }
    return out;
}

// Builds the common setup: a fresh log, ports and game wired together.
struct setup {
    std::vector<std::string> log{};
    fake_ports ports{};
    scripted_game game{};
    setup() {
        ports.log = &log;
        game.log = &log;
        game.ports = &ports;
    }
};

} // namespace

// Criterion 1: the order of open, start, each step, stop, destroy and close, with the events
// of a step arriving before its on_frame.
GLINTFX_TEST(app_run_order_open_start_steps_stop_close) {
    setup s;
    s.ports.events_per_tick = {{key_event(1), key_event(2)}};
    gltfx_app_desc desc{};
    const gltfx_rslt<int> ran =
        app_run_engine(s.ports, desc, callbacks_for(s.game, /*with_destroy=*/true));
    GLINTFX_CHECK(ran.has_value());
    GLINTFX_CHECK(ran.value() == 0);
    const std::vector<std::string> expected =
        expected_full_run_log({"tick", "event", "event", "frame", "render", "present"});
    GLINTFX_CHECK(s.log == expected);
}

// Criterion 2: a failure at each of the five opening steps closes only what opened, runs no
// callback, and destroys the delivered game exactly once.
GLINTFX_TEST(app_run_open_failure_closes_only_what_opened_and_destroys_once) {
    for (int failing = 0; failing < 5; ++failing) {
        setup s;
        s.ports.fail_open_at = failing;
        gltfx_app_desc desc{};
        const gltfx_rslt<int> ran =
            app_run_engine(s.ports, desc, callbacks_for(s.game, /*with_destroy=*/true));
        GLINTFX_CHECK(ran.has_error());
        std::vector<std::string> expected(k_open_names.begin(), k_open_names.begin() + failing + 1);
        for (int i = failing - 1; i >= 0; --i) {
            expected.push_back(k_close_names[static_cast<std::size_t>(i)]);
        }
        expected.emplace_back("destroy");
        GLINTFX_CHECK(s.log == expected);
    }
}

// Criterion 3: an error returned by on_start stops before any frame, runs on_stop once,
// destroys the game, and returns the same error, path included.
GLINTFX_TEST(app_run_start_error_no_frame_stop_once_same_error_with_path) {
    setup s;
    s.game.start_error = true;
    s.game.start_failure = gltfx_err(gltfx_err_code::invalid_argument).with_path("assets/hero.png");
    gltfx_app_desc desc{};
    const gltfx_rslt<int> ran =
        app_run_engine(s.ports, desc, callbacks_for(s.game, /*with_destroy=*/true));
    GLINTFX_CHECK(ran.has_error());
    GLINTFX_CHECK(ran.err().path() == "assets/hero.png");
    GLINTFX_CHECK(s.game.seen_ticks.empty());
    std::vector<std::string> expected = k_open_names;
    expected.emplace_back("start");
    expected.emplace_back("stop");
    expected.emplace_back("destroy");
    for (auto it = k_close_names.rbegin(); it != k_close_names.rend(); ++it) {
        expected.push_back(*it);
    }
    GLINTFX_CHECK(s.log == expected);
}

// Criterion 3: quit() in on_start ends the run before any frame, with its code, and on_stop
// still runs once.
GLINTFX_TEST(app_run_quit_in_on_start_no_frame_stop_once) {
    setup s;
    s.game.first = at::start;
    s.game.first_code = 7;
    gltfx_app_desc desc{};
    const gltfx_rslt<int> ran =
        app_run_engine(s.ports, desc, callbacks_for(s.game, /*with_destroy=*/false));
    GLINTFX_CHECK(ran.has_value());
    GLINTFX_CHECK(ran.value() == 7);
    GLINTFX_CHECK(s.game.seen_ticks.empty());
    GLINTFX_CHECK(std::count(s.log.begin(), s.log.end(), std::string("stop")) == 1);
    GLINTFX_CHECK(std::count(s.log.begin(), s.log.end(), std::string("tick")) == 0);
}

// Criterion 3: fail() in on_start returns that error, with no frame and one on_stop.
GLINTFX_TEST(app_run_fail_in_on_start_returns_error_no_frame) {
    setup s;
    s.game.first = at::start;
    s.game.first_is_fail = true;
    gltfx_app_desc desc{};
    const gltfx_rslt<int> ran =
        app_run_engine(s.ports, desc, callbacks_for(s.game, /*with_destroy=*/false));
    GLINTFX_CHECK(ran.has_error());
    GLINTFX_CHECK(ran.err().path() == "user.fail");
    GLINTFX_CHECK(s.game.seen_ticks.empty());
    GLINTFX_CHECK(std::count(s.log.begin(), s.log.end(), std::string("stop")) == 1);
}

// Criterion 3 (decided: quit() ends the step in progress, fail() cuts it): quit() in the first
// event does not stop the step. The second event, on_frame, on_render and the present of that
// tick all run; only the next tick does not happen.
GLINTFX_TEST(app_run_quit_in_on_event_lets_the_step_finish) {
    setup s;
    s.ports.events_per_tick = {{key_event(1), key_event(2)}};
    s.game.first = at::event;
    s.game.first_code = 3;
    gltfx_app_desc desc{};
    const gltfx_rslt<int> ran =
        app_run_engine(s.ports, desc, callbacks_for(s.game, /*with_destroy=*/false));
    GLINTFX_CHECK(ran.has_value());
    GLINTFX_CHECK(ran.value() == 3);
    const std::vector<std::string> middle_tail{"tick",  "event",  "event",
                                               "frame", "render", "present"};
    std::vector<std::string> expected = k_open_names;
    expected.emplace_back("start");
    expected.insert(expected.end(), middle_tail.begin(), middle_tail.end());
    expected.emplace_back("stop");
    for (auto it = k_close_names.rbegin(); it != k_close_names.rend(); ++it) {
        expected.push_back(*it);
    }
    GLINTFX_CHECK(s.log == expected);
}

// Criterion 3 (decided: fail() cuts the rest of the step): fail() in the first event stops the
// step at once. The second event, on_frame, on_render and the present do not run.
GLINTFX_TEST(app_run_fail_in_on_event_cuts_the_rest_of_the_step) {
    setup s;
    s.ports.events_per_tick = {{key_event(1), key_event(2)}};
    s.game.first = at::event;
    s.game.first_is_fail = true;
    gltfx_app_desc desc{};
    const gltfx_rslt<int> ran =
        app_run_engine(s.ports, desc, callbacks_for(s.game, /*with_destroy=*/false));
    GLINTFX_CHECK(ran.has_error());
    GLINTFX_CHECK(ran.err().path() == "user.fail");
    GLINTFX_CHECK(std::count(s.log.begin(), s.log.end(), std::string("event")) == 1);
    GLINTFX_CHECK(std::count(s.log.begin(), s.log.end(), std::string("frame")) == 0);
    GLINTFX_CHECK(std::count(s.log.begin(), s.log.end(), std::string("render")) == 0);
    GLINTFX_CHECK(std::count(s.log.begin(), s.log.end(), std::string("present")) == 0);
    GLINTFX_CHECK(std::count(s.log.begin(), s.log.end(), std::string("stop")) == 1);
}

// Criterion 3 (decided: quit() ends the step in progress): quit() in on_frame lets on_render and
// the present of that tick run, and no next tick starts.
GLINTFX_TEST(app_run_quit_in_on_frame_lets_the_step_finish) {
    setup s;
    s.game.first = at::frame;
    s.game.first_code = 6;
    gltfx_app_desc desc{};
    const gltfx_rslt<int> ran =
        app_run_engine(s.ports, desc, callbacks_for(s.game, /*with_destroy=*/false));
    GLINTFX_CHECK(ran.has_value());
    GLINTFX_CHECK(ran.value() == 6);
    GLINTFX_CHECK(std::count(s.log.begin(), s.log.end(), std::string("render")) == 1);
    GLINTFX_CHECK(std::count(s.log.begin(), s.log.end(), std::string("present")) == 1);
    GLINTFX_CHECK(std::count(s.log.begin(), s.log.end(), std::string("tick")) == 1);
}

// Criterion 3 (decided: fail() cuts the rest of the step): fail() in on_frame returns the error;
// no on_render and no present follow it.
GLINTFX_TEST(app_run_fail_in_on_frame_returns_error_no_render) {
    setup s;
    s.game.first = at::frame;
    s.game.first_is_fail = true;
    gltfx_app_desc desc{};
    const gltfx_rslt<int> ran =
        app_run_engine(s.ports, desc, callbacks_for(s.game, /*with_destroy=*/false));
    GLINTFX_CHECK(ran.has_error());
    GLINTFX_CHECK(std::count(s.log.begin(), s.log.end(), std::string("render")) == 0);
    GLINTFX_CHECK(std::count(s.log.begin(), s.log.end(), std::string("present")) == 0);
}

// Criterion 3: quit() in on_render: the frame was already rendered, so its present still runs.
GLINTFX_TEST(app_run_quit_in_on_render_keeps_the_step_present) {
    setup s;
    s.game.first = at::render;
    s.game.first_code = 4;
    gltfx_app_desc desc{};
    const gltfx_rslt<int> ran =
        app_run_engine(s.ports, desc, callbacks_for(s.game, /*with_destroy=*/false));
    GLINTFX_CHECK(ran.has_value());
    GLINTFX_CHECK(ran.value() == 4);
    GLINTFX_CHECK(std::count(s.log.begin(), s.log.end(), std::string("present")) == 1);
}

// APP-RUN 2b, criterion 4c (seam only, the pixel proof is in the container case): the run arms the
// background through prepare_render() before on_render, once per tick that renders.
GLINTFX_TEST(app_run_arms_the_background_before_on_render) {
    setup s;
    s.ports.log_prepare = true;
    gltfx_app_desc desc{};
    (void)app_run_engine(s.ports, desc, callbacks_for(s.game, /*with_destroy=*/false));
    const auto prepared = std::find(s.log.begin(), s.log.end(), std::string("prepare_render"));
    const auto rendered = std::find(s.log.begin(), s.log.end(), std::string("render"));
    GLINTFX_CHECK(prepared != s.log.end());
    GLINTFX_CHECK(rendered != s.log.end());
    GLINTFX_CHECK(prepared < rendered);
}

// APP-RUN 2b, criterion 4e (observation O-4 of APP-RUN 1 round 2): fail() in on_render still
// presents the frame already drawn, and no next tick starts.
GLINTFX_TEST(app_run_fail_in_on_render_still_presents_and_stops_before_next_tick) {
    setup s;
    s.ports.ticks_before_close = 5;
    s.game.first = at::render;
    s.game.first_is_fail = true;
    gltfx_app_desc desc{};
    const gltfx_rslt<int> ran =
        app_run_engine(s.ports, desc, callbacks_for(s.game, /*with_destroy=*/false));
    GLINTFX_CHECK(ran.has_error());
    GLINTFX_CHECK(std::count(s.log.begin(), s.log.end(), std::string("present")) == 1);
    GLINTFX_CHECK(std::count(s.log.begin(), s.log.end(), std::string("tick")) == 1);
}

// Criterion 3: quit() in on_stop, when nothing decided before, sets the result.
GLINTFX_TEST(app_run_quit_in_on_stop_sets_the_result_when_first) {
    setup s;
    s.game.first = at::stop;
    s.game.first_code = 5;
    gltfx_app_desc desc{};
    const gltfx_rslt<int> ran =
        app_run_engine(s.ports, desc, callbacks_for(s.game, /*with_destroy=*/false));
    GLINTFX_CHECK(ran.has_value());
    GLINTFX_CHECK(ran.value() == 5);
}

// Criterion 3: the first decision wins. quit(1) in on_frame, then quit(2) in on_stop: 1.
GLINTFX_TEST(app_run_first_decision_wins) {
    setup s;
    s.game.first = at::frame;
    s.game.first_code = 1;
    s.game.second = at::stop;
    s.game.second_code = 2;
    gltfx_app_desc desc{};
    const gltfx_rslt<int> ran =
        app_run_engine(s.ports, desc, callbacks_for(s.game, /*with_destroy=*/false));
    GLINTFX_CHECK(ran.has_value());
    GLINTFX_CHECK(ran.value() == 1);
}

// Criterion 3: the first decision wins, whatever comes after it, in three orders. A fail() kept
// first is not replaced by a later quit() or by a later fail() (the second keeps its own path out
// of the answer); a quit() kept first is not replaced by a later fail().
GLINTFX_TEST(app_run_first_decision_wins_across_fail_and_quit) {
    gltfx_app_desc desc{};
    {
        // fail first, quit after: the fail stays and the quit code is never returned.
        setup s;
        s.game.first = at::frame;
        s.game.first_is_fail = true;
        s.game.second = at::stop;
        s.game.second_code = 5;
        const gltfx_rslt<int> ran =
            app_run_engine(s.ports, desc, callbacks_for(s.game, /*with_destroy=*/false));
        GLINTFX_CHECK(ran.has_error());
        GLINTFX_CHECK(ran.err().path() == "user.fail");
    }
    {
        // fail first, fail after: the first error's path is the one returned.
        setup s;
        s.game.first = at::frame;
        s.game.first_is_fail = true;
        s.game.second = at::stop;
        s.game.second_is_fail = true;
        const gltfx_rslt<int> ran =
            app_run_engine(s.ports, desc, callbacks_for(s.game, /*with_destroy=*/false));
        GLINTFX_CHECK(ran.has_error());
        GLINTFX_CHECK(ran.err().path() == "user.fail");
    }
    {
        // quit first, fail after: the quit code stays.
        setup s;
        s.game.first = at::frame;
        s.game.first_code = 4;
        s.game.second = at::stop;
        s.game.second_is_fail = true;
        const gltfx_rslt<int> ran =
            app_run_engine(s.ports, desc, callbacks_for(s.game, /*with_destroy=*/false));
        GLINTFX_CHECK(ran.has_value());
        GLINTFX_CHECK(ran.value() == 4);
    }
}

// Criterion 6: a required callback left empty is refused by name, before any port is touched.
// The game is still destroyed once, because the engine received it.
GLINTFX_TEST(app_run_refuses_empty_required_callback_before_opening) {
    setup s;
    gltfx_app_desc desc{};
    gltfx_app_callbacks no_frame = callbacks_for(s.game, /*with_destroy=*/true);
    no_frame.on_frame = nullptr;
    const gltfx_rslt<int> ran = app_run_engine(s.ports, desc, no_frame);
    GLINTFX_CHECK(ran.has_error());
    GLINTFX_CHECK(ran.err().code() == gltfx_err_code::invalid_argument);
    GLINTFX_CHECK(ran.err().rejected_value() == "on_frame");
    const std::vector<std::string> only_destroy{"destroy"};
    GLINTFX_CHECK(s.log == only_destroy);

    setup t;
    gltfx_app_callbacks no_render = callbacks_for(t.game, /*with_destroy=*/false);
    no_render.on_render = nullptr;
    const gltfx_rslt<int> refused = app_run_engine(t.ports, desc, no_render);
    GLINTFX_CHECK(refused.has_error());
    GLINTFX_CHECK(refused.err().rejected_value() == "on_render");
    GLINTFX_CHECK(t.log.empty());
}

// Criterion 6: a call to the engine from inside a callback is refused by name, and the inner
// call touches no port: the log holds one open_display, the outer one.
GLINTFX_TEST(app_run_refuses_a_call_from_inside_a_callback) {
    setup s;
    s.game.nest_on_frame = true;
    gltfx_app_desc desc{};
    const gltfx_rslt<int> ran =
        app_run_engine(s.ports, desc, callbacks_for(s.game, /*with_destroy=*/false));
    GLINTFX_CHECK(ran.has_value());
    GLINTFX_CHECK(s.game.inner_refused);
    GLINTFX_CHECK(s.game.inner_rejected == "running");
    GLINTFX_CHECK(std::count(s.log.begin(), s.log.end(), std::string("open_display")) == 1);
}

namespace {

// A run started from another thread while the first one is active: the program has one run, so the
// second is refused by the same name as the nested call, and touches none of its own ports.
struct cross_thread_probe {
    fake_ports *inner_ports = nullptr;
    gltfx_app_callbacks inner{};
    bool spawned = false;
    bool refused = false;
    std::string rejected{};
};

void quit_on_frame(void *, gltfx_app &app, const gltfx_frame_tick &) noexcept { app.quit(0); }

void cross_thread_on_frame(void *c, gltfx_app &app, const gltfx_frame_tick &) noexcept {
    auto &p = *static_cast<cross_thread_probe *>(c);
    if (p.spawned) {
        app.quit(0);
        return;
    }
    p.spawned = true;
    std::thread other_run([&p] {
        const gltfx_app_desc desc{};
        const gltfx_rslt<int> out = app_run_engine(*p.inner_ports, desc, p.inner);
        p.refused = out.has_error();
        if (out.has_error()) {
            p.rejected = std::string(out.err().rejected_value());
        }
    });
    other_run.join();
}

} // namespace

// Criterion 6, one run per program: a run from another thread while a run is active is refused as
// the nested one is, and the refused run opens nothing.
GLINTFX_TEST(app_run_refuses_a_call_from_another_thread_during_a_run) {
    setup outer;
    setup other;
    cross_thread_probe probe;
    probe.inner_ports = &other.ports;
    probe.inner.on_frame = &quit_on_frame;
    probe.inner.on_render = &noop_render;
    gltfx_app_callbacks callbacks{};
    callbacks.context = &probe;
    callbacks.on_frame = &cross_thread_on_frame;
    callbacks.on_render = &noop_render;
    const gltfx_app_desc desc{};
    const gltfx_rslt<int> ran = app_run_engine(outer.ports, desc, callbacks);
    GLINTFX_CHECK(ran.has_value());
    GLINTFX_CHECK(probe.refused);
    GLINTFX_CHECK(probe.rejected == "running");
    GLINTFX_CHECK(std::count(other.log.begin(), other.log.end(), std::string("open_display")) == 0);
}

// Gap A4 (review of the single-run rule): an opening that fails by a port error (fail_open_at), not
// by a refusal of the rule, must release the one-run mark at each opening step, so the run that
// follows is accepted. The count of steps is the size of the table of step names, so a new step is
// covered here.
GLINTFX_TEST(app_run_is_accepted_after_a_failed_opening_at_each_step) {
    const gltfx_app_desc desc{};
    constexpr std::size_t k_opening_steps = glintfx::app::detail::open_step_names.size();
    for (std::size_t k = 0; k < k_opening_steps; ++k) {
        setup failing;
        failing.ports.fail_open_at = static_cast<int>(k);
        const gltfx_rslt<int> failed = app_run_engine(
            failing.ports, desc, callbacks_for(failing.game, /*with_destroy=*/false));
        GLINTFX_CHECK(failed.has_error());

        setup normal;
        const gltfx_rslt<int> ran =
            app_run_engine(normal.ports, desc, callbacks_for(normal.game, /*with_destroy=*/false));
        GLINTFX_CHECK(ran.has_value());
    }
}

// Gap A1, nested: the refused inner run destroys the game it was handed exactly once. The outer
// game has no destroy, so the one "destroy" in the log can only come from the refused call.
GLINTFX_TEST(app_run_refusal_destroys_the_handed_game_once_nested) {
    setup s;
    s.game.nest_on_frame = true;
    s.game.inner_with_destroy = true;
    gltfx_app_desc desc{};
    const gltfx_rslt<int> ran =
        app_run_engine(s.ports, desc, callbacks_for(s.game, /*with_destroy=*/false));
    GLINTFX_CHECK(ran.has_value());
    GLINTFX_CHECK(s.game.inner_refused);
    GLINTFX_CHECK(std::count(s.log.begin(), s.log.end(), std::string("destroy")) == 1);
}

// Gap A1, from another thread: the refused run destroys the game it was handed exactly once.
GLINTFX_TEST(app_run_refusal_destroys_the_handed_game_once_from_another_thread) {
    setup outer;
    setup other;
    cross_thread_probe probe;
    probe.inner_ports = &other.ports;
    probe.inner = callbacks_for(other.game, /*with_destroy=*/true);
    gltfx_app_callbacks callbacks{};
    callbacks.context = &probe;
    callbacks.on_frame = &cross_thread_on_frame;
    callbacks.on_render = &noop_render;
    const gltfx_app_desc desc{};
    const gltfx_rslt<int> ran = app_run_engine(outer.ports, desc, callbacks);
    GLINTFX_CHECK(ran.has_value());
    GLINTFX_CHECK(probe.refused);
    GLINTFX_CHECK(std::count(other.log.begin(), other.log.end(), std::string("destroy")) == 1);
}

// Gap A2: a nested call from on_start, not only from on_frame, is refused by the same name, and the
// inner run opens nothing. The outer run quits in its first frame, so the refusal alone is proved.
GLINTFX_TEST(app_run_refuses_a_nested_call_from_on_start) {
    setup s;
    s.game.nest_on_start = true;
    s.game.first = at::frame;
    s.game.first_code = 0;
    gltfx_app_desc desc{};
    const gltfx_rslt<int> ran =
        app_run_engine(s.ports, desc, callbacks_for(s.game, /*with_destroy=*/false));
    GLINTFX_CHECK(ran.has_value());
    GLINTFX_CHECK(s.game.inner_refused);
    GLINTFX_CHECK(s.game.inner_rejected == "running");
    GLINTFX_CHECK(std::count(s.log.begin(), s.log.end(), std::string("open_display")) == 1);
}

// Criterion 14: without ownership (destroy_context null), the engine never touches the game, in
// each of the four endings: no destroy is logged, and the game's own state is exactly what its
// callbacks left (one "frame" entry in the log for every tick the callbacks saw).
namespace {

// The four ways a run can end, which criteria 14 and 16 must cover one by one.
enum class ending : std::uint8_t { window_closed, quit, fail, start_error };
constexpr std::array<ending, 4> k_endings{ending::window_closed, ending::quit, ending::fail,
                                          ending::start_error};

// Arranges the game so the run ends the given way.
void arrange_ending(setup &s, ending how) {
    switch (how) {
    case ending::window_closed:
        s.game.first = at::none;
        break;
    case ending::quit:
        s.game.first = at::frame;
        s.game.first_code = 3;
        break;
    case ending::fail:
        s.game.first = at::frame;
        s.game.first_is_fail = true;
        break;
    case ending::start_error:
        s.game.start_error = true;
        break;
    }
}

} // namespace

GLINTFX_TEST(app_run_without_ownership_game_survives_untouched) {
    for (const ending how : k_endings) {
        setup s;
        arrange_ending(s, how);
        gltfx_app_desc desc{};
        static_cast<void>(
            app_run_engine(s.ports, desc, callbacks_for(s.game, /*with_destroy=*/false)));
        GLINTFX_CHECK(std::count(s.log.begin(), s.log.end(), std::string("destroy")) == 0);
        GLINTFX_CHECK(std::count(s.log.begin(), s.log.end(), std::string("frame")) ==
                      static_cast<std::ptrdiff_t>(s.game.seen_ticks.size()));
        if (how == ending::window_closed) {
            GLINTFX_CHECK(s.game.seen_ticks.size() == 1);
            GLINTFX_CHECK(s.game.seen_ticks.front().frame_index == 1);
        }
        if (how == ending::start_error) {
            GLINTFX_CHECK(s.game.seen_ticks.empty());
        }
    }
}

// Criterion 15: on_frame receives the port's own tick, unchanged, field by field: elapsed,
// frame_index and should_render of every tick the engine delivers equal those the port produced.
// A fixed step fed with the delivered elapsed gives the same whole steps as the same sequence fed
// with the produced one.
GLINTFX_TEST(app_run_on_frame_tick_is_the_port_tick_field_by_field) {
    setup s;
    s.ports.ticks_before_close = 3;
    s.ports.elapsed_ns_per_tick = {5'000'000, 16'000'000, 33'000'000};
    gltfx_app_desc desc{};
    const gltfx_rslt<int> ran =
        app_run_engine(s.ports, desc, callbacks_for(s.game, /*with_destroy=*/false));
    GLINTFX_CHECK(ran.has_value());
    GLINTFX_CHECK(s.ports.produced.size() == 3);
    GLINTFX_CHECK(s.game.seen_ticks.size() == s.ports.produced.size());
    for (std::size_t i = 0; i < s.ports.produced.size() && i < s.game.seen_ticks.size(); ++i) {
        const gltfx_frame_tick &made = s.ports.produced[i];
        const gltfx_frame_tick &got = s.game.seen_ticks[i];
        GLINTFX_CHECK(got.elapsed.nanoseconds == made.elapsed.nanoseconds);
        GLINTFX_CHECK(got.frame_index == made.frame_index);
        GLINTFX_CHECK(got.should_render == made.should_render);
    }

    glintfx::gltfx_fixed_step through_engine{};
    through_engine.dt = glintfx::gltfx_duration{.nanoseconds = 10'000'000};
    through_engine.max_steps = 8;
    glintfx::gltfx_fixed_step direct{};
    direct.dt = glintfx::gltfx_duration{.nanoseconds = 10'000'000};
    direct.max_steps = 8;
    std::uint32_t steps_engine = 0;
    std::uint32_t steps_direct = 0;
    for (const gltfx_frame_tick &tick : s.game.seen_ticks) {
        steps_engine += glintfx::gltfx_fixed_step_accumulate(through_engine, tick.elapsed).steps;
    }
    for (const gltfx_frame_tick &tick : s.ports.produced) {
        steps_direct += glintfx::gltfx_fixed_step_accumulate(direct, tick.elapsed).steps;
    }
    GLINTFX_CHECK(steps_engine == steps_direct);
    GLINTFX_CHECK(steps_engine > 0);
}

// Criterion 16: reading a file before the run and after it returns gives the same bytes as a
// read that never met the app port, whichever of the four endings the run took.
#ifndef GLINTFX_APP_RUN_TEST_SOURCE
#error "tests/CMakeLists.txt must define GLINTFX_APP_RUN_TEST_SOURCE (an absolute path)"
#endif

GLINTFX_TEST(app_run_file_read_before_and_after_the_run_is_unchanged) {
    const auto before = glintfx::asset::gltfx_load_file_bytes(GLINTFX_APP_RUN_TEST_SOURCE);
    GLINTFX_CHECK(before.has_value());
    gltfx_app_desc desc{};
    for (const ending how : k_endings) {
        setup s;
        arrange_ending(s, how);
        const gltfx_rslt<int> ran =
            app_run_engine(s.ports, desc, callbacks_for(s.game, /*with_destroy=*/false));
        GLINTFX_CHECK(ran.has_value() == (how == ending::window_closed || how == ending::quit));
        if (how == ending::quit) {
            GLINTFX_CHECK(ran.value() == 3);
        }
        const auto after = glintfx::asset::gltfx_load_file_bytes(GLINTFX_APP_RUN_TEST_SOURCE);
        GLINTFX_CHECK(after.has_value());
        GLINTFX_CHECK(before.value() == after.value());
        GLINTFX_CHECK(!after.value().empty());
    }
    // A run after all of them, with a game that asks for nothing, must end with 0: no state from
    // an earlier run (a stuck flag, a kept decision) may reach it.
    setup t;
    const gltfx_rslt<int> again =
        app_run_engine(t.ports, desc, callbacks_for(t.game, /*with_destroy=*/false));
    GLINTFX_CHECK(again.has_value());
    GLINTFX_CHECK(again.value() == 0);
}

// APP-RUN 2b, D-CTO-1612-03: the run writes ONE app_present_skipped line when a present starts to
// skip a hidden window, and none while it keeps skipping. Captured through the core registry, at
// debug.
namespace {

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
void capture_name(void *context, const glintfx::gltfx_log_event &event) noexcept {
    static_cast<std::vector<std::string> *>(context)->emplace_back(std::string(event.name()));
}

int count_skip_lines(const std::vector<std::string> &names) {
    return static_cast<int>(
        std::count(names.begin(), names.end(), std::string("app_present_skipped")));
}

// Runs `steps` on a fresh tracker with the capturing sink installed, and returns the lines written.
template <typename Steps> int skip_lines_of(Steps &&steps) {
    std::vector<std::string> names;
    const glintfx::gltfx_log_sink previous = glintfx::gltfx_log_set_sink(glintfx::gltfx_log_sink{
        .function = &capture_name,
        .context = &names,
        .minimum = glintfx::gltfx_log_severity::debug,
    });
    {
        glintfx::app::detail::present_skip_log tracker;
        steps(tracker);
    }
    glintfx::gltfx_log_set_sink(previous);
    return count_skip_lines(names);
}

} // namespace

GLINTFX_TEST(app_present_skip_log_one_line_for_a_run_of_skipped_presents) {
    const int lines = skip_lines_of([](glintfx::app::detail::present_skip_log &tracker) {
        tracker.observe(glintfx::gltfx_present_outcome::presented);
        tracker.observe(glintfx::gltfx_present_outcome::skipped_hidden);
        tracker.observe(glintfx::gltfx_present_outcome::skipped_hidden);
        tracker.observe(glintfx::gltfx_present_outcome::skipped_hidden);
    });
    GLINTFX_CHECK_EQ(lines, 1);
}

GLINTFX_TEST(app_present_skip_log_one_line_per_new_run_of_skips) {
    const int lines = skip_lines_of([](glintfx::app::detail::present_skip_log &tracker) {
        tracker.observe(glintfx::gltfx_present_outcome::skipped_hidden);
        tracker.observe(glintfx::gltfx_present_outcome::presented);
        tracker.observe(glintfx::gltfx_present_outcome::skipped_hidden);
        tracker.observe(glintfx::gltfx_present_outcome::skipped_hidden);
        tracker.observe(glintfx::gltfx_present_outcome::presented);
        tracker.observe(glintfx::gltfx_present_outcome::skipped_hidden);
    });
    GLINTFX_CHECK_EQ(lines, 3);
}

GLINTFX_TEST(app_present_skip_log_a_failure_ends_the_run_of_skips) {
    const int lines = skip_lines_of([](glintfx::app::detail::present_skip_log &tracker) {
        tracker.observe(glintfx::gltfx_present_outcome::skipped_hidden);
        tracker.observe_failure();
        tracker.observe(glintfx::gltfx_present_outcome::skipped_hidden);
    });
    GLINTFX_CHECK_EQ(lines, 2);
}

GLINTFX_TEST(app_present_skip_log_nothing_is_written_when_nothing_is_skipped) {
    const int lines = skip_lines_of([](glintfx::app::detail::present_skip_log &tracker) {
        tracker.observe(glintfx::gltfx_present_outcome::presented);
        tracker.observe(glintfx::gltfx_present_outcome::presented);
    });
    GLINTFX_CHECK_EQ(lines, 0);
}
