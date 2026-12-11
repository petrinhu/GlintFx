// SPDX-License-Identifier: AGPL-3.0-or-later
#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/wayland/mouse_button_count.hpp"
#include "platform/wayland/window_input_attachment.hpp"
#include "platform/window/display_impl.hpp"
#include "wayland_cursor_fixture.hpp"

// wayland_window_input_attachment_test.cpp - INPUT-EVENTS atom 7, Wayland half (ordem section 5:
// "Wayland: recusa, unsupported. Zero: nunca aparece"). The passage through the facade is proved
// in the facade's own test; here only the Wayland answer is proved, and it is a refusal.

namespace {

using glintfx::gltfx_err_code;
using glintfx::platform::system_mouse_button_count;

} // namespace

GLINTFX_TEST(the_button_count_is_the_one_of_the_system) {
    const glintfx::gltfx_rslt<std::uint32_t> count = system_mouse_button_count();
    GLINTFX_CHECK(count.has_error());
    GLINTFX_CHECK(count.err().code() == gltfx_err_code::unsupported);
    // The answer is the one of mouse_button_count(), not a copy of it.
    GLINTFX_CHECK(count.err().code() == glintfx::platform::mouse_button_count().err().code());
}

// The display form is the one the window facade calls: the display holds the seat and the delivery,
// so the caller passes it and the window is linked to the seat it owns.
GLINTFX_TEST(the_window_attaches_through_the_display_and_detaches) {
    wl_fake::fake_config config;
    config.shm = true;
    config.xdg = true;
    config.seat = true;
    glintfx_test::fake_session session(config);
    GLINTFX_CHECK(session.ready());
    glintfx::display_impl display{};
    GLINTFX_CHECK(!display.connection.open().has_error());
    GLINTFX_CHECK(
        !display.backend.open(display.connection.adapter(), display.delivery.sink()).has_error());
    glintfx::platform::selected_window_adapter adapter;
    glintfx::platform::selected_window_input input = glintfx::platform::make_window_input(adapter);

    GLINTFX_CHECK(glintfx::platform::attach_window_input(display, adapter, input, 1));
    glintfx::platform::detach_window_input(display, adapter);
}
