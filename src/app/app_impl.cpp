// SPDX-License-Identifier: AGPL-3.0-or-later
#include "app/app_impl.hpp"

// app/app_impl.cpp - APP-RUN, parte 1: the two decisions a callback can make. Both forward to the
// run's own state; neither touches the operating system (GODS_LAWS.md GL-19).

namespace glintfx {

void gltfx_app::quit(int exit_code) noexcept { m_impl->request_quit(exit_code); }

void gltfx_app::fail(const gltfx_err &error) noexcept { m_impl->request_fail(error); }

} // namespace glintfx
