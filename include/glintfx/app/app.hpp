// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <glintfx/core/color.hpp>
#include <glintfx/core/err.hpp>
#include <glintfx/draw2d/renderer_2d.hpp>
#include <glintfx/draw2d/renderer_2d_desc.hpp>
#include <glintfx/export.hpp>
#include <glintfx/platform/gl/context.hpp>
#include <glintfx/platform/input/input_event.hpp>
#include <glintfx/platform/loop/loop.hpp>
#include <glintfx/platform/window/window.hpp>

// glintfx/app/app.hpp - APP-RUN: the application
// layer. gltfx_run_app() opens the display, window, GL context, 2D renderer and loop, calls your
// callbacks, and closes everything in reverse order. The layers below it never include this
// header: the application layer sits on top of them (GODS_LAWS.md GL-19).

namespace glintfx {

// What to open. Only the window needs filling in.
struct gltfx_app_desc {
    gltfx_window_desc window;
    gltfx_gl_context_desc context{};
    gltfx_renderer_2d_desc renderer{};
    // The colour the frame starts with when the game draws nothing (APP-RUN 2b, criterion 4c). A
    // begin_frame() with its own clear colour replaces it; one with no clear colour draws over it.
    gltfx_rgba background_color{0.2F, 0.2F, 0.2F, 1.0F};
    // false: no background is painted, and an empty frame is the game's own (it may be refused by
    // the system, as the loop always reports it).
    bool paint_background = true;
};

struct app_impl;

// What glintfx opened for you. Valid only while one of your callbacks runs.
class gltfx_app {
  public:
    gltfx_app(const gltfx_app &) = delete;
    gltfx_app &operator=(const gltfx_app &) = delete;
    // Declared as in the approved signatures; defined by APP-RUN 2, which binds them to the real
    // pieces.
    // Each piece belongs to the run, not to the game: do not move it, and do not keep the
    // reference after on_stop returns. The run closes it, in reverse order, when the run ends.
    [[nodiscard]] GLINTFX_API gltfx_window &window() noexcept;
    [[nodiscard]] GLINTFX_API gltfx_gl_context &context() noexcept;
    [[nodiscard]] GLINTFX_API gltfx_renderer_2d &renderer() noexcept;
    // Ends the program after this frame. The first call of quit() or fail() decides.
    GLINTFX_API void quit(int exit_code = 0) noexcept;
    // Ends the program now: the rest of this step is cut (a frame already drawn is still
    // presented), and gltfx_run_app() returns this error.
    GLINTFX_API void fail(const gltfx_err &error) noexcept;
    // Reads what the system sent, as gltfx_display::pump_events() does. Call it from on_start while
    // you load, or from on_stop while you save; anywhere else the run already reads every step.
    // Call it on the thread that called gltfx_run_app(), which runs the callbacks; the framework
    // does not check which thread calls it.
    // In on_start, what it reads comes once, in order, to on_event in the first step, and
    // window().input() does not change until then. When on_start returns an error, or calls quit()
    // or fail(), no step runs, and what it read reaches no on_event. In on_stop no step follows, so
    // what it reads reaches no on_event either.
    // Called from on_frame, on_render or on_event, it reads nothing, writes one warning line to the
    // log, and returns invalid_argument with "pump_events" as the rejected value; the run goes on.
    // When reading fails, the connection is gone: the call returns the error, and the run ends with
    // it, as with fail(), even if on_start then returns ok().
    // Once the window is shown, a program that reads nothing for some seconds is shown as not
    // responding on Windows, and on Linux the compositor can close its connection (see
    // gltfx_display::pump_events()). On Windows this call may not return while the user moves or
    // resizes the window, or has the menu of one open.
    // Proved by: app_pump_test, app_pump_window_test, input_event_sequence_test and
    // input_step_roster_test.
    [[nodiscard]] GLINTFX_API gltfx_rslt<void> pump_events() noexcept;

  private:
    friend struct app_impl;
    explicit gltfx_app(app_impl *impl) noexcept : m_impl(impl) {}
    app_impl *m_impl;
};

// Your code, called by glintfx. on_frame and on_render are required.
struct gltfx_app_callbacks {
    void *context = nullptr;
    // Load here what the program needs. Return the error when it cannot go on: no frame runs,
    // on_stop runs, and the error comes back from the run.
    //
    // The window is not shown until a frame is presented, and the run presents its first frame
    // after on_start. A long load here still leaves the system unread, so call app.pump_events()
    // about as often as you would draw a frame: between two files, for example.
    //
    // To show a loading screen, keep on_start short and load a part in each on_frame instead,
    // drawing the progress in on_render.
    gltfx_rslt<void> (*on_start)(void *context, gltfx_app &app) noexcept = nullptr;
    void (*on_frame)(void *context, gltfx_app &app,
                     const gltfx_frame_tick &tick) noexcept = nullptr;
    void (*on_render)(void *context, gltfx_app &app,
                      const gltfx_frame_tick &tick) noexcept = nullptr;
    void (*on_event)(void *context, gltfx_app &app,
                     const gltfx_input_event &event) noexcept = nullptr;
    void (*on_stop)(void *context, gltfx_app &app) noexcept = nullptr;
    // Null: context stays yours. Not null: context is handed over, and glintfx calls this function
    // once, whatever the run returns, after on_stop and before the renderer closes. The one
    // exception is a handed-over context that is null (a game that failed to allocate): there is no
    // game to destroy, so the run refuses it and does not call this function.
    void (*destroy_context)(void *context) noexcept = nullptr;
};

// Runs the application. Returns the code given to quit(), or the error that stopped the run; the
// callbacks are handed over, and the game's destroy_context runs once, whatever the run returns,
// except when the handed-over context is null: that run is refused and calls nothing.
// One run per program: while a run is active, a second call is refused with invalid_argument
// (rejected value "running"), from the same thread or from another one.
[[nodiscard]] GLINTFX_API gltfx_rslt<int> gltfx_run_app(const gltfx_app_desc &desc,
                                                        gltfx_app_callbacks callbacks) noexcept;

} // namespace glintfx
