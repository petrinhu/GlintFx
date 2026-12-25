// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>

#include <wayland-client.h>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/wayland/default_cursor.hpp"
#include "platform/wayland/display_adapter.hpp"
#include "wayland_cursor_fixture.hpp"
#include "wayland_proxy_owners.hpp"

// wayland_default_cursor_test.cpp - WL-POINTER atom 10 (ordem-wl-entrada.md section 2.2 and
// the test table of section 3). Every case runs against the protocol fake in its own private
// socket (wayland_cursor_fixture.hpp); the live session is never reached (GL-09). The cases
// pin what each enter sends: the serial of that enter, the shape when cursor-shape exists,
// our own arrow through wl_shm when it does not, and nothing when neither is there.

namespace {

using glintfx::platform::default_cursor;
using glintfx::platform::wayland_display_adapter;

constexpr std::uint32_t k_seat_version = 4;
constexpr std::uint32_t k_compositor_version = 4;
constexpr std::uint32_t k_serial_first = 7;
constexpr std::uint32_t k_serial_second = 9;

glintfx_test::pointer_owner pointer_from_seat(wayland_display_adapter &display) {
    const auto *seat_global = display.globals().find_by_interface("wl_seat");
    if (seat_global == nullptr) {
        return {};
    }
    auto seat = display.bind(*seat_global, wl_seat_interface, k_seat_version);
    if (seat.has_error()) {
        return {};
    }
    // The seat proxy is a temporary: the pointer outlives it, and only the pointer is returned.
    const glintfx_test::seat_owner seat_owner(static_cast<wl_seat *>(seat.value()));
    return glintfx_test::pointer_owner(wl_seat_get_pointer(seat_owner.get()));
}

glintfx_test::compositor_owner compositor_from_globals(wayland_display_adapter &display) {
    const auto *global = display.globals().find_by_interface("wl_compositor");
    if (global == nullptr) {
        return {};
    }
    auto bound = display.bind(*global, wl_compositor_interface, k_compositor_version);
    if (bound.has_error()) {
        return {};
    }
    return glintfx_test::compositor_owner(static_cast<wl_compositor *>(bound.value()));
}

} // namespace

GLINTFX_TEST(each_enter_asks_for_the_arrow_with_its_own_serial) {
    wl_fake::fake_config config;
    config.seat = true;
    config.cursor_shape = true;
    config.shm = true;
    glintfx_test::fake_session session(config);
    wayland_display_adapter display;
    GLINTFX_CHECK(session.ready());
    GLINTFX_CHECK(!display.open().has_error());
    const auto pointer_owned = pointer_from_seat(display);
    wl_pointer *pointer = pointer_owned.get();
    const auto compositor_owned = compositor_from_globals(display);
    wl_compositor *compositor = compositor_owned.get();
    GLINTFX_CHECK(pointer != nullptr && compositor != nullptr);

    default_cursor cursor;
    cursor.open(display, compositor);
    cursor.show(pointer, k_serial_first);
    cursor.show(pointer, k_serial_second);
    wl_display_roundtrip(display.native_display());

    const auto seen = session.counts();
    GLINTFX_CHECK(seen.set_shape_serials.size() == 2 &&
                  seen.set_shape_serials[0] == k_serial_first &&
                  seen.set_shape_serials[1] == k_serial_second);
    GLINTFX_CHECK(seen.set_cursor_serials.empty());
    cursor.close();
}

GLINTFX_TEST(without_cursor_shape_our_arrow_is_used) {
    wl_fake::fake_config config;
    config.seat = true;
    config.cursor_shape = false;
    config.shm = true;
    glintfx_test::fake_session session(config);
    wayland_display_adapter display;
    GLINTFX_CHECK(!display.open().has_error());
    const auto pointer_owned = pointer_from_seat(display);
    wl_pointer *pointer = pointer_owned.get();
    const auto compositor_owned = compositor_from_globals(display);
    wl_compositor *compositor = compositor_owned.get();
    GLINTFX_CHECK(pointer != nullptr && compositor != nullptr);

    default_cursor cursor;
    cursor.open(display, compositor);
    cursor.show(pointer, k_serial_first);
    wl_display_roundtrip(display.native_display());

    const auto seen = session.counts();
    GLINTFX_CHECK(seen.set_shape_serials.empty());
    GLINTFX_CHECK(seen.set_cursor_serials.size() == 1);
    GLINTFX_CHECK(seen.set_cursor_serials.size() == 1 &&
                  seen.set_cursor_serials[0] == k_serial_first);
    GLINTFX_CHECK(seen.shm_pool_created == 1);
    cursor.close();
}

GLINTFX_TEST(without_shared_memory_the_window_still_works) {
    wl_fake::fake_config config;
    config.seat = true;
    config.cursor_shape = true;
    config.shm = false; // no wl_shm announced: our arrow cannot be made
    glintfx_test::fake_session session(config);
    wayland_display_adapter display;
    GLINTFX_CHECK(!display.open().has_error());
    const auto pointer_owned = pointer_from_seat(display);
    wl_pointer *pointer = pointer_owned.get();
    const auto compositor_owned = compositor_from_globals(display);
    wl_compositor *compositor = compositor_owned.get();
    GLINTFX_CHECK(pointer != nullptr && compositor != nullptr);

    default_cursor cursor;
    cursor.open(display, compositor);
    cursor.show(pointer, k_serial_first);
    wl_display_roundtrip(display.native_display());

    const auto seen = session.counts();
    GLINTFX_CHECK(seen.set_shape_serials.size() == 1);
    GLINTFX_CHECK(seen.set_cursor_serials.empty());
    GLINTFX_CHECK(seen.shm_pool_created == 0);
    cursor.close();
}

GLINTFX_TEST(without_both_nothing_is_sent_and_nothing_breaks) {
    wl_fake::fake_config config;
    config.seat = true;
    config.cursor_shape = false;
    config.shm = false;
    glintfx_test::fake_session session(config);
    wayland_display_adapter display;
    GLINTFX_CHECK(!display.open().has_error());
    const auto pointer_owned = pointer_from_seat(display);
    wl_pointer *pointer = pointer_owned.get();
    const auto compositor_owned = compositor_from_globals(display);
    wl_compositor *compositor = compositor_owned.get();
    GLINTFX_CHECK(pointer != nullptr && compositor != nullptr);

    default_cursor cursor;
    cursor.open(display, compositor);
    cursor.show(pointer, k_serial_first);
    cursor.show(pointer, k_serial_second);
    wl_display_roundtrip(display.native_display());

    const auto seen = session.counts();
    GLINTFX_CHECK(seen.set_shape_serials.empty());
    GLINTFX_CHECK(seen.set_cursor_serials.empty());
    GLINTFX_CHECK(seen.unknown.empty());
    cursor.close();
    cursor.close(); // closing twice is safe
}

GLINTFX_TEST(opening_twice_replaces_the_arrow_without_a_leak) {
    wl_fake::fake_config config;
    config.seat = true;
    config.cursor_shape = false;
    config.shm = true;
    glintfx_test::fake_session session(config);
    wayland_display_adapter display;
    GLINTFX_CHECK(!display.open().has_error());
    const auto compositor_owned = compositor_from_globals(display);
    wl_compositor *compositor = compositor_owned.get();
    GLINTFX_CHECK(compositor != nullptr);

    const auto pointer_owned = pointer_from_seat(display);
    wl_pointer *pointer = pointer_owned.get();
    GLINTFX_CHECK(pointer != nullptr);

    default_cursor cursor;
    cursor.open(display, compositor);
    cursor.open(display, compositor); // opening draws nothing, so a second open leaks nothing
    cursor.show(pointer, k_serial_first);
    wl_display_roundtrip(display.native_display());

    // One pool for the one arrow the first show needed: two opens made none, and the show made
    // exactly one, which the second show reuses rather than building another.
    cursor.show(pointer, k_serial_second);
    wl_display_roundtrip(display.native_display());
    GLINTFX_CHECK(session.counts().shm_pool_created == 1);
    cursor.close();
}

GLINTFX_TEST(opening_makes_no_arrow_until_a_show_needs_one) {
    wl_fake::fake_config config;
    config.seat = true;
    config.cursor_shape = false;
    config.shm = true;
    glintfx_test::fake_session session(config);
    wayland_display_adapter display;
    GLINTFX_CHECK(!display.open().has_error());
    const auto pointer_owned = pointer_from_seat(display);
    wl_pointer *pointer = pointer_owned.get();
    const auto compositor_owned = compositor_from_globals(display);
    wl_compositor *compositor = compositor_owned.get();
    GLINTFX_CHECK(pointer != nullptr && compositor != nullptr);

    default_cursor cursor;
    cursor.open(display, compositor);
    wl_display_roundtrip(display.native_display());
    // Nothing is drawn or committed at open: the window may never show the pointer at all.
    const auto after_open = session.counts();
    GLINTFX_CHECK(after_open.create_surface == 0);
    GLINTFX_CHECK(after_open.shm_pool_created == 0);

    cursor.show(pointer, k_serial_first);
    wl_display_roundtrip(display.native_display());
    const auto after_show = session.counts();
    GLINTFX_CHECK(after_show.create_surface == 1);
    GLINTFX_CHECK(after_show.shm_pool_created == 1);
    cursor.close();
}

GLINTFX_TEST(cursor_shape_serves_the_enter_and_no_arrow_is_ever_made) {
    wl_fake::fake_config config;
    config.seat = true;
    config.cursor_shape = true;
    config.shm = true;
    glintfx_test::fake_session session(config);
    wayland_display_adapter display;
    GLINTFX_CHECK(!display.open().has_error());
    const auto pointer_owned = pointer_from_seat(display);
    wl_pointer *pointer = pointer_owned.get();
    const auto compositor_owned = compositor_from_globals(display);
    wl_compositor *compositor = compositor_owned.get();
    GLINTFX_CHECK(pointer != nullptr && compositor != nullptr);

    default_cursor cursor;
    cursor.open(display, compositor);
    cursor.show(pointer, k_serial_first);
    cursor.show(pointer, k_serial_second);
    wl_display_roundtrip(display.native_display());
    const auto seen = session.counts();
    GLINTFX_CHECK(seen.set_shape_serials.size() == 2);
    GLINTFX_CHECK(seen.create_surface == 0);
    GLINTFX_CHECK(seen.shm_pool_created == 0);
    cursor.close();
}
