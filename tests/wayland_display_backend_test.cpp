// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>
#include <sys/mman.h>
#include <unistd.h>

#include <wayland-client.h>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_step_roster.hpp"
#include "platform/wayland/display_adapter.hpp"
#include "platform/wayland/display_backend.hpp"
#include "platform/wayland/window_adapter.hpp"
#include "platform/wayland/window_fact_delivery.hpp"
#include "wayland_cursor_fixture.hpp"
#include "wayland_proxy_owners.hpp"

// wayland_display_backend_test.cpp - INPUT-EVENTS atom 5 (ordem section 3.1, the I12 rule of
// section 3.2). The compositor is the fake one, served on a private socket: no real session is
// touched. The fake has no wl_seat unless its config says so.

namespace {

constexpr std::uint32_t k_width = 320;
constexpr std::uint32_t k_height = 240;
constexpr std::uint32_t k_shm_version = 1;

wl_fake::fake_config without_a_seat() {
    wl_fake::fake_config config;
    config.shm = true;
    config.xdg = true;
    config.seat = false;
    return config;
}

// Attaches a blank ARGB buffer, so the fake compositor maps the surface. The buffer goes to keep:
// the surface uses it after this returns, so the caller declares keep AFTER the display.
bool map_blank(glintfx::platform::wayland_display_adapter &display, wl_surface *surface,
               glintfx_test::buffer_owner &keep) {
    const glintfx::platform::wayland_global *global = display.globals().find_by_interface("wl_shm");
    if (global == nullptr) {
        return false;
    }
    glintfx::gltfx_rslt<void *> bound = display.bind(*global, wl_shm_interface, k_shm_version);
    if (bound.has_error()) {
        return false;
    }
    auto *shm = static_cast<wl_shm *>(bound.value());
    const std::size_t bytes = std::size_t{k_width} * k_height * 4;
    const int fd = memfd_create("wayland_display_backend_test", 0);
    if (fd < 0 || ftruncate(fd, static_cast<off_t>(bytes)) != 0) {
        return false;
    }
    wl_shm_pool *pool = wl_shm_create_pool(shm, fd, static_cast<std::int32_t>(bytes));
    ::close(fd);
    wl_proxy_destroy(reinterpret_cast<wl_proxy *>(shm));
    if (pool == nullptr) {
        return false;
    }
    wl_buffer *buffer =
        wl_shm_pool_create_buffer(pool, 0, k_width, k_height, k_width * 4, WL_SHM_FORMAT_ARGB8888);
    wl_shm_pool_destroy(pool);
    if (buffer == nullptr) {
        return false;
    }
    keep.reset(buffer);
    wl_surface_attach(surface, buffer, 0, 0);
    wl_surface_commit(surface);
    return true;
}

} // namespace

// I12: a compositor without wl_seat still opens the display, and a window on it, with no seat
// input open. The seat's absence is the one refusal the backend absorbs.
GLINTFX_TEST(a_display_without_a_seat_opens_a_window) {
    const glintfx_test::fake_session session(without_a_seat());
    GLINTFX_CHECK(session.ready());

    glintfx::platform::wayland_display_adapter display;
    glintfx_test::buffer_owner blank;
    GLINTFX_CHECK(!display.open().has_error());

    glintfx::input_step_roster roster;
    glintfx::platform::window_fact_delivery delivery(roster);
    glintfx::platform::wayland_display_backend backend;
    GLINTFX_CHECK(!backend.open(display, delivery.sink()).has_error());
    GLINTFX_CHECK(!backend.input().pointer_open());
    GLINTFX_CHECK(!backend.input().keyboard_open());

    glintfx::platform::wayland_window_adapter window;
    const glintfx::platform::wayland_window_desc desc{
        .logical_width = k_width,
        .logical_height = k_height,
        .title = "wayland_display_backend_test",
        .application_id = "org.glintfx.wayland_display_backend_test",
    };
    GLINTFX_CHECK(!window.open(display, backend.shell(), desc).has_error());
    GLINTFX_CHECK(map_blank(display, window.surface(), blank));

    window.close();
    backend.close();
    // The buffer belongs to the connection: it is released while the connection is still open.
    blank.reset();
    display.close();
}

// Only "this compositor has no wl_seat" (not_found) is absorbed; any other seat failure refuses the
// display, so a broken seat is never a silent display without input (ordem section 5, item 6).
GLINTFX_TEST(another_seat_failure_refuses_the_display) {
    const glintfx::gltfx_rslt<void> seat = glintfx::gltfx_rslt<void>::err(
        glintfx::gltfx_err(glintfx::gltfx_err_code::invalid_argument));
    const glintfx::gltfx_rslt<void> outcome = glintfx::platform::absorb_missing_seat(seat);
    GLINTFX_CHECK(outcome.has_error());
    GLINTFX_CHECK(outcome.err().code() == glintfx::gltfx_err_code::invalid_argument);
}

GLINTFX_TEST(a_missing_seat_is_absorbed) {
    const glintfx::gltfx_rslt<void> seat =
        glintfx::gltfx_rslt<void>::err(glintfx::gltfx_err(glintfx::gltfx_err_code::not_found));
    GLINTFX_CHECK(!glintfx::platform::absorb_missing_seat(seat).has_error());
}

// Not a container case: the fake compositor sends the first wl_pointer.enter itself. The window
// must show the arrow then, through the backend's own wiring (cursor opened, then the seat
// attached), so a backend that never opens the cursor sends no set_shape and this case goes red.
GLINTFX_TEST(the_window_shows_the_arrow_on_the_first_enter_without_a_container) {
    constexpr std::uint32_t k_serial = 7;
    constexpr std::uint32_t k_shape_default = 1; // wp_cursor_shape_device_v1.shape default
    constexpr bool k_expect_protocol = GLINTFX_CURSOR_SHAPE_COMPILED != 0;
    wl_fake::fake_config config = without_a_seat();
    config.seat = true;
    config.cursor_shape = true;
    glintfx_test::fake_session session(config);
    GLINTFX_CHECK(session.ready());

    glintfx::platform::wayland_display_adapter display;
    glintfx_test::buffer_owner blank;
    GLINTFX_CHECK(!display.open().has_error());

    glintfx::input_step_roster roster;
    glintfx::platform::window_fact_delivery delivery(roster);
    glintfx::platform::wayland_display_backend backend;
    GLINTFX_CHECK(!backend.open(display, delivery.sink()).has_error());

    glintfx::platform::wayland_window_adapter window;
    const glintfx::platform::wayland_window_desc desc{
        .logical_width = k_width,
        .logical_height = k_height,
        .title = "wayland_display_backend_test",
        .application_id = "org.glintfx.wayland_display_backend_test",
    };
    GLINTFX_CHECK(!window.open(display, backend.shell(), desc).has_error());
    GLINTFX_CHECK(map_blank(display, window.surface(), blank));
    wl_display_roundtrip(display.native_display());

    // Precondition, stated before the enter: the seat's pointer is open, so the enter can reach it.
    GLINTFX_CHECK(backend.input().pointer_open());
    session.send_pointer_enter(k_serial);
    // The first roundtrip receives the enter and the client's set_shape; the second one is sent
    // after that request, so the fake has counted it before it answers. One roundtrip is a race.
    wl_display_roundtrip(display.native_display());
    wl_display_roundtrip(display.native_display());

    const auto seen = session.counts();
    if (k_expect_protocol) {
        GLINTFX_CHECK(seen.set_shape_serials.size() == 1);
        GLINTFX_CHECK(seen.set_shape_serials.front() == k_serial);
        GLINTFX_CHECK(seen.set_shape_values.front() == k_shape_default);
    }
}
