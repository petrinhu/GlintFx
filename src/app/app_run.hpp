// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <atomic>
#include <concepts>
#include <cstddef>
#include <span>
#include <string_view>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/core/log/field.hpp>
#include <glintfx/core/log/severity.hpp>
#include <glintfx/core/log/value.hpp>
#include <glintfx/platform/loop/loop.hpp>

#include "app/app_impl.hpp"
#include "core/log/emit.hpp"
#include <glintfx/app/app.hpp>

// app/app_run.hpp - APP-RUN, parte 1: the pure
// engine of gltfx_run_app(). It opens, calls and closes, and it never knows the operating system:
// every piece it touches is a port, a compile-time concept (GODS_LAWS.md GL-19), so tests drive it
// with scripted doubles and no window.
//
// ORDER: open display, window, context, renderer, loop; on_start; then, per tick: next_tick(), the
// events of that step (on_event, each one), on_frame, on_render and present() when the tick asks to
// render, then the close check; when the run ends: on_stop, destroy_context (if glintfx owns the
// game), close loop, renderer, context, window and display, in reverse order.
//
// DECISIONS: the first quit()/fail() or the error of on_start wins (app_impl.hpp). quit() lets the
// step in progress finish: its remaining events still reach on_event, then on_frame, on_render and
// the present run. fail() and the errors cut the step where they happen: nothing of it runs after
// them, except that a frame already drawn is still presented. Either way, no next tick starts. A
// close request ends the run after the tick that received it, never before, as the loop does.
//
// REFUSALS come before any port is touched: a call made while another run of this program is
// still active, from any thread, nested or not, and a null on_frame or on_render. A refused run
// still destroys the game it was handed, once, because glintfx received it.
//
// ONE RUN PER PROGRAM: the one piece of state outside a run is `run_claimed`, a process-wide atomic
// flag. A run claims it on entry with a compare-and-swap and releases it in its own destructor.
// It is not thread-local on purpose: a thread-local would give each thread its own claim, and then
// a second run from another thread would be accepted.

namespace glintfx::app {

template <class P>
concept app_ports = requires(P &ports, const gltfx_app_desc &desc) {
    { ports.open_display() } noexcept -> std::same_as<gltfx_rslt<void>>;
    { ports.open_window(desc) } noexcept -> std::same_as<gltfx_rslt<void>>;
    { ports.open_context(desc) } noexcept -> std::same_as<gltfx_rslt<void>>;
    { ports.open_renderer(desc) } noexcept -> std::same_as<gltfx_rslt<void>>;
    { ports.open_loop() } noexcept -> std::same_as<gltfx_rslt<void>>;
    { ports.close_loop() } noexcept;
    { ports.close_renderer() } noexcept;
    { ports.close_context() } noexcept;
    { ports.close_window() } noexcept;
    { ports.close_display() } noexcept;
    { ports.next_tick() } noexcept -> std::same_as<gltfx_rslt<gltfx_frame_tick>>;
    { ports.input_events() } noexcept -> std::same_as<std::span<const gltfx_input_event>>;
    { ports.prepare_render() } noexcept -> std::same_as<gltfx_rslt<void>>;
    { ports.present() } noexcept -> std::same_as<gltfx_rslt<void>>;
    { ports.pieces() } noexcept -> std::same_as<app_pieces *>;
    { ports.close_requested() } noexcept -> std::same_as<bool>;
    { ports.pump_events() } noexcept -> std::same_as<gltfx_rslt<void>>;
};

namespace detail {

// The framework's own lines about the run (APP-RUN 2b, criteria 4a, 4d and 4f). They go to the
// event registry only: a consumer that installs no sink pays nothing but the severity check.
inline void log_open_failure(std::string_view step) noexcept {
    const gltfx_log_field fields[] = {
        {.name = "step", .value = gltfx_log_value::make_text(step)},
    };
    log_emit_fields(gltfx_log_severity::err, "app", "app_open_failed", fields);
}

inline void log_bound_callbacks(const gltfx_app_callbacks &callbacks) noexcept {
    const gltfx_log_field fields[] = {
        {.name = "on_start", .value = gltfx_log_value::make_boolean(callbacks.on_start != nullptr)},
        {.name = "on_event", .value = gltfx_log_value::make_boolean(callbacks.on_event != nullptr)},
        {.name = "on_stop", .value = gltfx_log_value::make_boolean(callbacks.on_stop != nullptr)},
    };
    log_emit_fields(gltfx_log_severity::info, "app", "app_callbacks", fields);
}

// APP-RUN 2b, D-CTO-1612-03: writes app_present_skipped once when a present starts to skip a hidden
// window, and not again while it keeps skipping. A present that fails, or that presents, ends the
// run of skips. Debug severity: it is a diagnosis of the windowing system, not a failure.
class present_skip_log {
  public:
    void observe(gltfx_present_outcome outcome) noexcept {
        const bool skipping = outcome == gltfx_present_outcome::skipped_hidden;
        if (skipping && !m_skipping) {
            log_emit_fields(gltfx_log_severity::debug, "app", "app_present_skipped",
                            std::span<const gltfx_log_field>{});
        }
        m_skipping = skipping;
    }
    void observe_failure() noexcept { m_skipping = false; }

  private:
    bool m_skipping = false;
};

// The line that names the step of a failed run (criterion 9b): the step and the error code.
inline void log_step_failed(std::string_view step, const gltfx_err &error) noexcept {
    const gltfx_log_field fields[] = {
        {.name = "step", .value = gltfx_log_value::make_text(step)},
        {.name = "code", .value = gltfx_log_value::make_text(gltfx_err_code_name(error.code()))},
    };
    log_emit_fields(gltfx_log_severity::err, "app", "app_step_failed", fields);
}

inline void log_present_failure(const gltfx_err &error) noexcept {
    const gltfx_log_field fields[] = {
        {.name = "code", .value = gltfx_log_value::make_text(gltfx_err_code_name(error.code()))},
    };
    log_emit_fields(gltfx_log_severity::err, "app", "app_present_failed", fields);
}

// True only while a run of this program executes. Claimed by run_scope, released by its destructor.
inline std::atomic<bool> run_claimed{false};

// Holds the program's single run. `claimed()` is false when another run is already active, in any
// thread; the scope then owns nothing and its destructor releases nothing.
class run_scope {
  public:
    run_scope() noexcept {
        bool expected = false;
        owned_ = run_claimed.compare_exchange_strong(expected, true, std::memory_order_acq_rel,
                                                     std::memory_order_acquire);
    }
    ~run_scope() {
        if (owned_) {
            run_claimed.store(false, std::memory_order_release);
        }
    }
    run_scope(const run_scope &) = delete;
    run_scope &operator=(const run_scope &) = delete;

    [[nodiscard]] bool claimed() const noexcept { return owned_; }

  private:
    bool owned_ = false;
};

// The one destroy of the handed-over game. Null: glintfx does not own it, so nothing runs.
inline void destroy_game(const gltfx_app_callbacks &callbacks) noexcept {
    if (callbacks.destroy_context != nullptr) {
        callbacks.destroy_context(callbacks.context);
    }
}

template <app_ports P>
gltfx_rslt<void> open_all(P &ports, const gltfx_app_desc &desc, int &opened) noexcept {
    if (const gltfx_rslt<void> step = ports.open_display(); step.has_error()) {
        return step;
    }
    opened = 1;
    if (const gltfx_rslt<void> step = ports.open_window(desc); step.has_error()) {
        return step;
    }
    opened = 2;
    if (const gltfx_rslt<void> step = ports.open_context(desc); step.has_error()) {
        return step;
    }
    opened = 3;
    if (const gltfx_rslt<void> step = ports.open_renderer(desc); step.has_error()) {
        return step;
    }
    opened = 4;
    if (const gltfx_rslt<void> step = ports.open_loop(); step.has_error()) {
        return step;
    }
    opened = 5;
    return gltfx_rslt<void>::ok();
}

// The name of each opening step, by the index open_all() stops at: opened == k means step k failed.
inline constexpr std::array<std::string_view, 5> open_step_names{"display", "window", "context",
                                                                 "renderer", "loop"};

// Closes what opened, in reverse order. `opened` counts the steps that succeeded.
template <app_ports P> void close_opened(P &ports, int opened) noexcept {
    if (opened >= 5) {
        ports.close_loop();
    }
    if (opened >= 4) {
        ports.close_renderer();
    }
    if (opened >= 3) {
        ports.close_context();
    }
    if (opened >= 2) {
        ports.close_window();
    }
    if (opened >= 1) {
        ports.close_display();
    }
}

// The events of one step, in order. The list is read by index and asked again every turn, so an
// on_event that makes the port reallocate it never leaves a dangling view behind. A fail() cuts the
// rest of the events; a quit() does not (see DECISIONS at the top).
template <app_ports P>
void deliver_events(P &ports, const gltfx_app_callbacks &callbacks, app_impl &impl,
                    gltfx_app &app) noexcept {
    if (callbacks.on_event == nullptr) {
        return;
    }
    for (std::size_t index = 0; index < ports.input_events().size(); ++index) {
        if (impl.failed()) {
            return;
        }
        const gltfx_input_event event = ports.input_events()[index];
        callbacks.on_event(callbacks.context, app, event);
    }
}

// Arms the background of the frame about to be drawn. False when the port refused: the failure is
// decided here, and the step is cut by the caller.
template <app_ports P> bool arm_background(P &ports, app_impl &impl) noexcept {
    const gltfx_rslt<void> armed = ports.prepare_render();
    if (armed.has_error()) {
        impl.request_fail(armed.err());
        return false;
    }
    return true;
}

// The render of one tick: arm the background, on_render, present. False when the step is cut here.
// A frame already drawn is still presented, even when on_render decided; a failure to present
// decides only if nothing decided before (first decision wins).
template <app_ports P>
bool render_frame(P &ports, const gltfx_app_callbacks &callbacks, app_impl &impl, gltfx_app &app,
                  const gltfx_frame_tick &tick, bool paint_background) noexcept {
    // The background is armed and painted before on_render, so a game that draws nothing shows it
    // (criterion 4c).
    if (paint_background && !arm_background(ports, impl)) {
        return false;
    }
    callbacks.on_render(callbacks.context, app, tick);
    if (const gltfx_rslt<void> presented = ports.present(); presented.has_error()) {
        log_present_failure(presented.err());
        impl.request_fail(presented.err());
    }
    return true;
}

// Steps until a decision is made or the window asks to close. A quit() lets the step in progress
// finish; a fail() cuts it, and no next tick starts after any decision. Every exit path leaves the
// decision, if any, in `impl`.
template <app_ports P>
void run_frames(P &ports, const gltfx_app_callbacks &callbacks, app_impl &impl, gltfx_app &app,
                bool paint_background) noexcept {
    while (!impl.decided()) {
        const gltfx_rslt<gltfx_frame_tick> ticked = ports.next_tick();
        if (ticked.has_error()) {
            impl.request_fail(ticked.err());
            return;
        }
        const gltfx_frame_tick tick = ticked.value();

        deliver_events(ports, callbacks, impl, app);
        if (impl.failed()) {
            return;
        }

        callbacks.on_frame(callbacks.context, app, tick);
        // cppcheck-suppress identicalConditionAfterEarlyExit ; reason: on_frame gets `app`, and
        // app.fail() decides the run by writing through that handle to impl. cppcheck does not
        // follow the callback, so this second check is not identical to the first.
        if (impl.failed()) {
            return;
        }

        if (tick.should_render &&
            !render_frame(ports, callbacks, impl, app, tick, paint_background)) {
            return;
        }

        if (ports.close_requested()) {
            return;
        }
    }
}

// The reading hook of pump_events(): the port's own reading, reached through a plain function
// pointer (docs/api-conventions.md, R8). It is set for the whole run, and only start and stop
// ever call it.
template <app_ports P> gltfx_rslt<void> pump_through(void *context) noexcept {
    return static_cast<P *>(context)->pump_events();
}

// The run after a successful open: on_start, the frames, on_stop, the game's destroy, and the
// close of everything, in reverse. Returns the answer of the run.
template <app_ports P>
gltfx_rslt<int> run_open(P &ports, const gltfx_app_callbacks &callbacks, bool paint_background,
                         std::string_view *failed_step) noexcept {
    app_impl impl{};
    gltfx_app app = app_impl::handle_of(impl);
    impl.pieces = ports.pieces();
    impl.pump = &pump_through<P>;
    impl.pump_context = &ports;

    // The on_start error is named once, by app_open_failed, and no step line repeats it.
    bool start_refused = false;
    impl.phase = app_phase::start;
    if (callbacks.on_start != nullptr) {
        if (const gltfx_rslt<void> started = callbacks.on_start(callbacks.context, app);
            started.has_error()) {
            log_open_failure("start");
            impl.request_fail(started.err());
            start_refused = true;
        }
    }
    log_bound_callbacks(callbacks);
    if (!impl.decided()) {
        impl.phase = app_phase::frames;
        run_frames(ports, callbacks, impl, app, paint_background);
    }

    // on_stop runs once whenever on_start was reached, which is always true here.
    impl.phase = app_phase::stop;
    if (callbacks.on_stop != nullptr) {
        callbacks.on_stop(callbacks.context, app);
    }
    impl.phase = app_phase::none;
    // The first failure of the run, whatever its step, is named once here, after on_stop, so a
    // failure in on_stop is named too.
    if (impl.failed() && !start_refused) {
        log_step_failed(impl.failed_step, impl.failure);
    }
    destroy_game(callbacks);
    close_opened(ports, 5);
    if (failed_step != nullptr && impl.failed()) {
        *failed_step = impl.failed_step;
    }

    return impl.answer();
}

} // namespace detail

// Runs the application over `ports`. See this file's top comment for the order and the decisions.
// Returns the code given to quit(), or the error that stopped the run.
template <app_ports P>
[[nodiscard]] gltfx_rslt<int> app_run_engine(P &ports, const gltfx_app_desc &desc,
                                             // cppcheck-suppress passedByValue ; reason: the
                                             // callbacks go by value on purpose: the handed game is
                                             // owned by the run, which destroys it once. A const
                                             // reference would let the caller keep a handle to a
                                             // context the engine has already destroyed.
                                             gltfx_app_callbacks callbacks,
                                             std::string_view *failed_step = nullptr) noexcept {
    // The claim comes first: a second run, nested or from another thread, is refused by name,
    // before any port is touched. The handed game is still destroyed once, because glintfx
    // received it. The scope lives to the end of this call; it is the only claim of the run.
    const detail::run_scope scope{};
    if (!scope.claimed()) {
        detail::destroy_game(callbacks);
        return gltfx_rslt<int>::err(
            gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("running"));
    }
    if (callbacks.destroy_context != nullptr && callbacks.context == nullptr) {
        // A handed-over game that failed to allocate (adopt(nullptr)): refused by name, and
        // destroy_context is not called, because there is no game to destroy. The refusal is the
        // same as the callbacks one below: logged under the step "callbacks" and named in
        // failed_step.
        const gltfx_err refused =
            gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("context");
        detail::log_step_failed("callbacks", refused);
        if (failed_step != nullptr) {
            *failed_step = "callbacks";
        }
        return gltfx_rslt<int>::err(refused);
    }
    if (callbacks.on_frame == nullptr || callbacks.on_render == nullptr) {
        const gltfx_err refused =
            gltfx_err(gltfx_err_code::invalid_argument)
                .with_rejected_value(callbacks.on_frame == nullptr ? "on_frame" : "on_render");
        detail::log_step_failed("callbacks", refused);
        if (failed_step != nullptr) {
            *failed_step = "callbacks";
        }
        detail::destroy_game(callbacks);
        return gltfx_rslt<int>::err(refused);
    }

    int opened = 0;
    if (const gltfx_rslt<void> opening = detail::open_all(ports, desc, opened);
        opening.has_error()) {
        // Only what opened is closed; no callback ran, and the game is destroyed once.
        const std::string_view step = detail::open_step_names[static_cast<std::size_t>(opened)];
        detail::log_open_failure(step);
        detail::close_opened(ports, opened);
        detail::destroy_game(callbacks);
        if (failed_step != nullptr) {
            *failed_step = step;
        }
        return gltfx_rslt<int>::err(opening.err());
    }
    return detail::run_open(ports, callbacks, desc.paint_background, failed_step);
}

} // namespace glintfx::app
