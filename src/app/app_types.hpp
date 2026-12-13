// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <glintfx/core/err.hpp>
#include <glintfx/draw2d/renderer_2d.hpp>
#include <glintfx/draw2d/renderer_2d_desc.hpp>
#include <glintfx/export.hpp>
#include <glintfx/platform/gl/context.hpp>
#include <glintfx/platform/input/input_event.hpp>
#include <glintfx/platform/loop/loop.hpp>
#include <glintfx/platform/window/window.hpp>

// app/app_types.hpp - APP-RUN, parte 1 : the value
// types of the application port, written exactly as the approved signatures. Internal for now:
// APP-RUN 2 promotes this file to include/glintfx/app/app.hpp together with the real binding.
// Nothing in src/platform/ or src/core/ includes it (GODS_LAWS.md GL-19: app/ sits on top).

namespace glintfx {

// What to open. Only the window needs filling in.
struct gltfx_app_desc {
    gltfx_window_desc window;
    gltfx_gl_context_desc context{};
    gltfx_renderer_2d_desc renderer{};
};

struct app_impl;

// What glintfx opened for you. Valid only while one of your callbacks runs.
class gltfx_app {
  public:
    gltfx_app(const gltfx_app &) = delete;
    gltfx_app &operator=(const gltfx_app &) = delete;
    // Declared as in the approved signatures; defined by APP-RUN 2, which binds them to the real
    // pieces.
    [[nodiscard]] GLINTFX_API gltfx_window &window() noexcept;
    [[nodiscard]] GLINTFX_API gltfx_gl_context &context() noexcept;
    [[nodiscard]] GLINTFX_API gltfx_renderer_2d &renderer() noexcept;
    // Ends the program after this frame. The first call of quit() or fail() decides.
    GLINTFX_API void quit(int exit_code = 0) noexcept;
    // Ends the program now: the rest of this step is cut (a frame already drawn is still
    // presented), and gltfx_run_app() returns this error.
    GLINTFX_API void fail(const gltfx_err &error) noexcept;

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
    gltfx_rslt<void> (*on_start)(void *context, gltfx_app &app) noexcept = nullptr;
    void (*on_frame)(void *context, gltfx_app &app,
                     const gltfx_frame_tick &tick) noexcept = nullptr;
    void (*on_render)(void *context, gltfx_app &app,
                      const gltfx_frame_tick &tick) noexcept = nullptr;
    void (*on_event)(void *context, gltfx_app &app,
                     const gltfx_input_event &event) noexcept = nullptr;
    void (*on_stop)(void *context, gltfx_app &app) noexcept = nullptr;
    // Null: context stays yours. Not null: context is handed over, and glintfx calls this function
    // once, whatever the run returns, after on_stop and before the renderer closes.
    void (*destroy_context)(void *context) noexcept = nullptr;
};

} // namespace glintfx
