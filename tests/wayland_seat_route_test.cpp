// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>

#include <wayland-client.h>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/seat_capabilities.hpp"
#include "platform/wayland/seat_adapter.hpp"

// wayland_seat_route_test.cpp - WL-KEYBOARD atom 1 (ordem-wl-entrada.md
// section 2.1): the seat asks for protocol version 8, and tells one
// registered function when its capabilities change. The callbacks are
// called directly with a null wl_seat*, the same technique
// seat_adapter_listener_test.cpp uses. open() and the bind version as the
// compositor sees it are proven in the container (tests/container/seat_test.cpp).

namespace {

using glintfx::platform::seat_capabilities;
using glintfx::platform::seat_capability;
using glintfx::platform::seat_change_route;
using glintfx::platform::wayland_seat_adapter;

struct change_record {
    int calls = 0;
    bool pointer_seen = false;
};

void record_change(void *context, const seat_capabilities &capabilities) noexcept {
    auto *record = static_cast<change_record *>(context);
    ++record->calls;
    record->pointer_seen = capabilities.has_capability(seat_capability::pointer);
}

} // namespace

GLINTFX_TEST(capability_change_without_a_route_is_silent) {
    wayland_seat_adapter adapter;

    wayland_seat_adapter::wl_seat_capabilities(&adapter, nullptr, WL_SEAT_CAPABILITY_POINTER);

    GLINTFX_CHECK(adapter.capabilities().has_capability(seat_capability::pointer));
    GLINTFX_CHECK(adapter.last_change() == 1);
}

GLINTFX_TEST(capability_change_calls_the_route_once_with_the_new_value) {
    wayland_seat_adapter adapter;
    change_record record;
    adapter.set_change_route(seat_change_route{&record, &record_change});

    wayland_seat_adapter::wl_seat_capabilities(&adapter, nullptr, WL_SEAT_CAPABILITY_POINTER);

    GLINTFX_CHECK(record.calls == 1);
    GLINTFX_CHECK(record.pointer_seen);
}

GLINTFX_TEST(name_event_does_not_call_the_route) {
    wayland_seat_adapter adapter;
    change_record record;
    adapter.set_change_route(seat_change_route{&record, &record_change});

    wayland_seat_adapter::wl_seat_name(&adapter, nullptr, "seat0");

    GLINTFX_CHECK(record.calls == 0);
}

GLINTFX_TEST(native_seat_is_null_while_closed) {
    wayland_seat_adapter adapter;

    GLINTFX_CHECK(adapter.native_seat() == nullptr);
}

GLINTFX_TEST(the_seat_is_asked_for_protocol_version_eight) {
    GLINTFX_CHECK(wayland_seat_adapter::k_seat_version == 8);
}
