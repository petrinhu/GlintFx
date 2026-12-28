// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <glintfx/app/app.hpp>

#include "app/app_real_ports.hpp"
#include "app/app_run.hpp"

// app/app_run_public.cpp - APP-RUN 2b: the public gltfx_run_app(). It builds the real ports and
// hands them to the engine; the order, the decisions and the refusals are all the engine's
// (app_run.hpp).

namespace glintfx {

// The public header fixes the callbacks by value: the run owns the handed game and destroys
// it once, and a reference would let the caller keep a handle to a context the engine already
// destroyed.
// cppcheck-suppress passedByValue ; reason: see the three lines above (as in app_run.hpp).
gltfx_rslt<int> gltfx_run_app(const gltfx_app_desc &desc, gltfx_app_callbacks callbacks) noexcept {
    app::real_ports ports{};
    return app::app_run_engine(ports, desc, callbacks);
}

} // namespace glintfx
