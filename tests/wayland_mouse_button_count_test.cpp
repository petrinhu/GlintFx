// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/wayland/mouse_button_count.hpp"

// wayland_mouse_button_count_test.cpp - WL-POINTER atom 13 (ordem-wl-entrada.md section
// 2.2): wl_pointer does not say how many buttons a mouse has, so the count is refused
// with `unsupported` rather than guessed. The library then uses the button numbers it sees.

GLINTFX_TEST(button_count_is_refused_on_wayland) {
    const auto count = glintfx::platform::mouse_button_count();

    GLINTFX_CHECK(count.has_error());
    GLINTFX_CHECK(count.err().code() == glintfx::gltfx_err_code::unsupported);
}
