// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <memory>

#include <wayland-client.h>

// tests/wayland_proxy_owners.hpp - owners for the proxies the test helpers hand out.
// wayland_display_adapter::bind() and wl_seat_get_pointer() return proxies the CALLER owns:
// the adapter never tracks them, so a helper that returns a raw pointer leaks it unless the
// caller releases it. These owners release them with the matching wl_*_destroy(). Declare an
// owner AFTER the display adapter, so the proxy is destroyed while the connection is still
// open, and never destroy a wl_pointer that a pointer_adapter already released.

namespace glintfx_test {

struct seat_destroyer {
    void operator()(wl_seat *seat) const noexcept { wl_seat_destroy(seat); }
};

struct compositor_destroyer {
    void operator()(wl_compositor *compositor) const noexcept { wl_compositor_destroy(compositor); }
};

struct pointer_destroyer {
    void operator()(wl_pointer *pointer) const noexcept { wl_pointer_destroy(pointer); }
};

struct buffer_destroyer {
    void operator()(wl_buffer *buffer) const noexcept { wl_buffer_destroy(buffer); }
};

using seat_owner = std::unique_ptr<wl_seat, seat_destroyer>;
using compositor_owner = std::unique_ptr<wl_compositor, compositor_destroyer>;
using pointer_owner = std::unique_ptr<wl_pointer, pointer_destroyer>;
using buffer_owner = std::unique_ptr<wl_buffer, buffer_destroyer>;

} // namespace glintfx_test
