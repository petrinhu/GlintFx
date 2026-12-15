// SPDX-License-Identifier: AGPL-3.0-or-later
#include <glintfx/app/app.hpp>

#include "app/app_real_ports.hpp"
#include "app/app_run.hpp"

// app/app_run_public.cpp - APP-RUN 2b: the public gltfx_run_app(). It builds the real ports and
// hands them to the engine; the order, the decisions and the refusals are all the engine's
// (app_run.hpp).

namespace glintfx {

gltfx_rslt<int> gltfx_run_app(const gltfx_app_desc &desc, gltfx_app_callbacks callbacks) noexcept {
    app::real_ports ports{};
    return app::app_run_engine(ports, desc, callbacks);
}

} // namespace glintfx
