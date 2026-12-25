// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>

#include <wayland-client.h>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/wayland/cursor_shape.hpp"
#include "platform/wayland/display_adapter.hpp"
#include "wayland_cursor_fixture.hpp"
#include "wayland_proxy_owners.hpp"

// wayland_cursor_shape_test.cpp - WL-POINTER atom 11 (ordem-wl-entrada.md section 2.2).
// CMake defines GLINTFX_CURSOR_SHAPE_COMPILED as 1 when cursor-shape-v1.xml exists on the
// build machine (the protocol variant is compiled) and as 0 otherwise (the absent variant).
// One test body proves whichever variant this binary holds: with the protocol, the default
// shape goes out with its serial; without it, nothing is sent and the window goes on.

namespace {

using glintfx::platform::cursor_shape;
using glintfx::platform::wayland_display_adapter;

constexpr bool k_expect_protocol = GLINTFX_CURSOR_SHAPE_COMPILED != 0;
constexpr std::uint32_t k_shape_default = 1; // wp_cursor_shape_device_v1.shape default
constexpr std::uint32_t k_serial = 42;

glintfx_test::pointer_owner pointer_from_seat(wayland_display_adapter &display) {
    const auto *seat_global = display.globals().find_by_interface("wl_seat");
    if (seat_global == nullptr) {
        return {};
    }
    auto seat = display.bind(*seat_global, wl_seat_interface, 4);
    if (seat.has_error()) {
        return {};
    }
    // The seat proxy is a temporary: the pointer outlives it, and only the pointer is returned.
    const glintfx_test::seat_owner seat_owner(static_cast<wl_seat *>(seat.value()));
    return glintfx_test::pointer_owner(wl_seat_get_pointer(seat_owner.get()));
}

} // namespace

GLINTFX_TEST(the_default_shape_is_sent_with_the_serial_of_the_enter) {
    wl_fake::fake_config config;
    config.seat = true;
    config.cursor_shape = true;
    glintfx_test::fake_session session(config);
    wayland_display_adapter display;
    GLINTFX_CHECK(session.ready());
    GLINTFX_CHECK(!display.open().has_error());
    const auto pointer_owned = pointer_from_seat(display);
    wl_pointer *pointer = pointer_owned.get();
    GLINTFX_CHECK(pointer != nullptr);

    cursor_shape shape;
    GLINTFX_CHECK(shape.open(display) == k_expect_protocol);
    GLINTFX_CHECK(shape.show_default(pointer, k_serial) == k_expect_protocol);
    wl_display_roundtrip(display.native_display());

    const auto seen = session.counts();
    if (k_expect_protocol) {
        GLINTFX_CHECK(seen.set_shape_serials.size() == 1);
        GLINTFX_CHECK(seen.set_shape_serials.front() == k_serial);
        GLINTFX_CHECK(seen.set_shape_values.front() == k_shape_default);
    } else {
        GLINTFX_CHECK(seen.set_shape_serials.empty());
    }
    shape.close();
}

GLINTFX_TEST(without_the_manager_the_shape_is_refused_and_nothing_is_sent) {
    wl_fake::fake_config config;
    config.seat = true; // the seat is there, the cursor-shape manager is not
    glintfx_test::fake_session session(config);
    wayland_display_adapter display;
    GLINTFX_CHECK(!display.open().has_error());
    const auto pointer_owned = pointer_from_seat(display);
    wl_pointer *pointer = pointer_owned.get();
    GLINTFX_CHECK(pointer != nullptr);

    cursor_shape shape;
    GLINTFX_CHECK(!shape.open(display));
    GLINTFX_CHECK(!shape.show_default(pointer, k_serial));
    wl_display_roundtrip(display.native_display());

    GLINTFX_CHECK(session.counts().set_shape_serials.empty());
    shape.close();
}

GLINTFX_TEST(after_forget_the_same_pointer_address_asks_for_a_new_device) {
    wl_fake::fake_config config;
    config.seat = true;
    config.cursor_shape = true;
    glintfx_test::fake_session session(config);
    wayland_display_adapter display;
    GLINTFX_CHECK(!display.open().has_error());
    const auto pointer_owned = pointer_from_seat(display);
    wl_pointer *pointer = pointer_owned.get();
    GLINTFX_CHECK(pointer != nullptr);

    cursor_shape shape;
    if (!shape.open(display)) {
        return; // the absent variant never asks for a device; nothing to forget
    }
    GLINTFX_CHECK(shape.show_default(pointer, 1));
    shape.forget_pointer();
    GLINTFX_CHECK(shape.show_default(pointer, 2));
    wl_display_roundtrip(display.native_display());

    // A pointer released and granted again at the same address must get a fresh device.
    GLINTFX_CHECK(session.counts().cursor_device_created == 2);
    shape.close();
}
