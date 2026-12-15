// SPDX-License-Identifier: AGPL-3.0-or-later
#include "app/app_impl.hpp"

// app/app_impl.cpp - APP-RUN: the two decisions a callback can make, and the three accessors that
// give back the pieces the run opened. Each forwards to the run's own state; none touches the
// operating system itself (GODS_LAWS.md GL-19). An accessor used outside a callback, or under
// scripted ports, is a precondition violation (app.hpp), not an error to report.

namespace glintfx {

void gltfx_app::quit(int exit_code) noexcept { m_impl->request_quit(exit_code); }

void gltfx_app::fail(const gltfx_err &error) noexcept { m_impl->request_fail(error); }

// Only on_start and on_stop read the system. Anywhere else the call reads nothing and is refused by
// value: the run goes on, and the refusal decides nothing.
gltfx_rslt<void> gltfx_app::pump_events() noexcept {
    app_impl &impl = *m_impl;
    if (impl.phase != app_phase::start && impl.phase != app_phase::stop) {
        return gltfx_rslt<void>::err(
            gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("pump_events"));
    }
    gltfx_rslt<void> read = impl.pump(impl.pump_context);
    if (read.has_error()) {
        // A failed read ends the run as fail() does; the first decision stands.
        impl.request_fail(read.err());
    }
    return read;
}

gltfx_window &gltfx_app::window() noexcept { return *m_impl->pieces->window; }

gltfx_gl_context &gltfx_app::context() noexcept { return *m_impl->pieces->context; }

gltfx_renderer_2d &gltfx_app::renderer() noexcept { return *m_impl->pieces->renderer; }

} // namespace glintfx
