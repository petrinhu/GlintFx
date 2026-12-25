// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cassert>
#include <new>
#include <optional>
#include <span>
#include <utility>

#include <glintfx/app/app.hpp>
#include <glintfx/core/err.hpp>
#include <glintfx/draw2d/renderer_2d.hpp>
#include <glintfx/platform/gl/context.hpp>
#include <glintfx/platform/input/input.hpp>
#include <glintfx/platform/input/input_event.hpp>
#include <glintfx/platform/loop/loop.hpp>
#include <glintfx/platform/window/display.hpp>
#include <glintfx/platform/window/window.hpp>

#include "app/app_impl.hpp"
#include "app/app_run.hpp"
#include "draw2d/renderer_2d_background.hpp"

// app/app_real_ports.hpp - APP-RUN 2b: the real ports of gltfx_run_app(). Each open step fills one
// optional with the piece it returns; each close resets that optional, in the order the engine
// calls them (the engine closes the loop first and the display last). The engine never sees these
// types, only the port concept of app_run.hpp.
//
// The background of criterion 4c goes through the internal header
// draw2d/renderer_2d_background.hpp: the step begins in next_tick(), the background is armed in
// prepare_render() (only with paint_background), and it is settled in present() before the loop
// presents the frame.

namespace glintfx::app {

class real_ports {
  public:
    gltfx_rslt<void> open_display() noexcept { return adopt(m_display, gltfx_display::open()); }
    gltfx_rslt<void> open_window(const gltfx_app_desc &desc) noexcept {
        return adopt(m_window, gltfx_window::open(held(m_display), desc.window));
    }
    gltfx_rslt<void> open_context(const gltfx_app_desc &desc) noexcept {
        return adopt(m_context, gltfx_gl_context::open(held(m_window), desc.context));
    }
    gltfx_rslt<void> open_renderer(const gltfx_app_desc &desc) noexcept {
        m_paint_background = desc.paint_background;
        m_background_color = desc.background_color;
        return adopt(m_renderer, gltfx_renderer_2d::open(held(m_context), desc.renderer));
    }
    gltfx_rslt<void> open_loop() noexcept {
        return adopt(m_loop, gltfx_loop::open(held(m_display), held(m_window), held(m_context)));
    }

    void close_loop() noexcept { m_loop.reset(); }
    void close_renderer() noexcept { m_renderer.reset(); }
    void close_context() noexcept { m_context.reset(); }
    void close_window() noexcept { m_window.reset(); }
    void close_display() noexcept { m_display.reset(); }

    // The display is open for the whole run, before on_start, so the reading is always possible.
    gltfx_rslt<void> pump_events() noexcept { return held(m_display).pump_events(); }

    gltfx_rslt<gltfx_frame_tick> next_tick() noexcept {
        draw2d::begin_background_step(held(m_renderer));
        return held(m_loop).step();
    }
    std::span<const gltfx_input_event> input_events() noexcept {
        return held(m_window).input().events();
    }

    // Called by the run only when paint_background is on (see the top of this file).
    gltfx_rslt<void> prepare_render() noexcept {
        draw2d::arm_background(held(m_renderer), m_background_color);
        return gltfx_rslt<void>::ok();
    }

    // The background is settled before the loop presents, so the loop still learns the outcome of
    // the frame even when the background failed; the first failure is the one returned.
    // skipped_hidden is not a failure: the frame simply did not reach a hidden screen.
    gltfx_rslt<void> present() noexcept {
        gltfx_rslt<void> background = m_paint_background
                                          ? draw2d::settle_background(held(m_renderer))
                                          : gltfx_rslt<void>::ok();
        const gltfx_rslt<gltfx_present_outcome> outcome = held(m_loop).present();
        if (outcome.has_error()) {
            m_skip_log.observe_failure();
        } else {
            m_skip_log.observe(outcome.value());
        }
        if (background.has_error()) {
            return background;
        }
        if (outcome.has_error()) {
            return gltfx_rslt<void>::err(outcome.err());
        }
        return gltfx_rslt<void>::ok();
    }

    bool close_requested() noexcept { return held(m_window).close_requested(); }

    // The pieces as they stand now. Read by the run once the opening is over, before on_start.
    app_pieces *pieces() noexcept {
        m_pieces.window = m_window ? &*m_window : nullptr;
        m_pieces.context = m_context ? &*m_context : nullptr;
        m_pieces.renderer = m_renderer ? &*m_renderer : nullptr;
        return &m_pieces;
    }

  private:
    // The piece an earlier step opened. An empty slot cannot be reached: open_all()
    // (app_run.hpp:112) calls the openings in order and stops at the first failure, and run_open()
    // is called only when open_all() returned ok (app_run.hpp:308-316), so every held() finds its
    // piece. The assert checks that precondition in Debug. In Release it is compiled out, and the
    // dereference of an empty optional would be undefined behaviour: the construction above keeps
    // that from happening, it is not a runtime check.
    template <class T> static T &held(std::optional<T> &slot) noexcept {
        assert(slot.has_value() && "a port used a piece before its opening step ran");
        return *slot; // NOLINT(bugprone-unchecked-optional-access) reason: the assert above is the
                      // precondition; the tidy run does not read it.
    }

    // Moves the opened piece into its slot; a failure leaves the slot empty and is passed on.
    template <class T>
    static gltfx_rslt<void> adopt(std::optional<T> &slot, gltfx_rslt<T> opened) noexcept {
        if (opened.has_error()) {
            return gltfx_rslt<void>::err(opened.err());
        }
        // The slot takes the piece by move; the allocation that a move may need is the one case
        // that can throw here, and it becomes out_of_memory. A piece that did not reach the slot is
        // closed by the destructor of `opened`, as any other unused gltfx_rslt<T> is.
        try {
            slot.emplace(std::move(opened.value()));
        } catch (const std::bad_alloc &) {
            return gltfx_rslt<void>::err(gltfx_err(gltfx_err_code::out_of_memory));
        }
        return gltfx_rslt<void>::ok();
    }

    std::optional<gltfx_display> m_display;
    std::optional<gltfx_window> m_window;
    std::optional<gltfx_gl_context> m_context;
    std::optional<gltfx_renderer_2d> m_renderer;
    std::optional<gltfx_loop> m_loop;
    app_pieces m_pieces{};
    bool m_paint_background = false;
    detail::present_skip_log m_skip_log{};
    gltfx_rgba m_background_color{};
};

} // namespace glintfx::app
