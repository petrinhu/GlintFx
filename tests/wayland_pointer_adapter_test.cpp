// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>

#include <wayland-client.h>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_target_table.hpp"
#include "platform/wayland/default_cursor.hpp"
#include "platform/wayland/display_adapter.hpp"
#include "platform/wayland/input_fact_sink.hpp"
#include "platform/wayland/pointer_adapter.hpp"
#include "wayland_cursor_fixture.hpp"
#include "wayland_proxy_owners.hpp"

// wayland_pointer_adapter_test.cpp - WL-POINTER atom 9, the protocol half (ordem-wl-entrada.md
// section 2.2 and the test table of section 3). Runs against the protocol fake in its private
// socket: the seat hands out one pointer, the adapter listens to it, and close releases it.
// The events themselves are pinned by wayland_pointer_router_test, which needs no protocol.

namespace {

using glintfx::input_target_table;
using glintfx::platform::default_cursor;
using glintfx::platform::input_fact_sink;
using glintfx::platform::pointer_adapter;
using glintfx::platform::wayland_display_adapter;

constexpr std::uint32_t k_seat_version = 4;

void ignore_fact(void *, std::uint32_t, const glintfx::input_fact &) noexcept {}
void ignore_repeat(void *, std::uint32_t, glintfx::gltfx_duration) noexcept {}

glintfx_test::seat_owner seat_from_globals(wayland_display_adapter &display) {
    const auto *global = display.globals().find_by_interface("wl_seat");
    if (global == nullptr) {
        return {};
    }
    auto bound = display.bind(*global, wl_seat_interface, k_seat_version);
    if (bound.has_error()) {
        return {};
    }
    return glintfx_test::seat_owner(static_cast<wl_seat *>(bound.value()));
}

} // namespace

GLINTFX_TEST(open_gets_one_pointer_from_the_seat_and_close_releases_it) {
    wl_fake::fake_config config;
    config.seat = true;
    glintfx_test::fake_session session(config);
    wayland_display_adapter display;
    GLINTFX_CHECK(!display.open().has_error());
    const auto seat_owned = seat_from_globals(display);
    wl_seat *seat = seat_owned.get();
    GLINTFX_CHECK(seat != nullptr);

    input_target_table table;
    default_cursor cursor;
    pointer_adapter adapter(table, input_fact_sink{nullptr, &ignore_fact, &ignore_repeat}, cursor);
    adapter.open(seat);
    adapter.open(seat); // a second open is the same pointer
    GLINTFX_CHECK(adapter.is_open());
    wl_display_roundtrip(display.native_display());
    GLINTFX_CHECK(session.counts().pointer_created == 1);

    adapter.close();
    GLINTFX_CHECK(!adapter.is_open());
    adapter.close(); // closing twice is safe
    wl_display_roundtrip(display.native_display());
}
