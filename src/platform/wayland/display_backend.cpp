// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/wayland/display_backend.hpp"

#include "platform/wayland/display_adapter.hpp"

#include <new>

namespace glintfx::platform {

wayland_display_backend::~wayland_display_backend() { close(); }

// Not noexcept: building the seat's input allocates, and a std::bad_alloc becomes the error
// out_of_memory, the answer a caller can handle, instead of a terminate.
gltfx_rslt<void> wayland_display_backend::open(wayland_display_adapter &connection,
                                               input_fact_sink sink) {
    // Kept as a pointer, not read back from the optional: it is set only when emplace() returns.
    seat_input *input = nullptr;
    try {
        input = &m_input.emplace(sink);
    } catch (const std::bad_alloc &) {
        return gltfx_rslt<void>::err(gltfx_err(gltfx_err_code::out_of_memory));
    }
    const gltfx_rslt<void> shell = m_shell.open(connection);
    if (shell.has_error()) {
        close();
        return gltfx_rslt<void>::err(shell.err());
    }
    gltfx_rslt<void> seat = open_seat(connection);
    if (seat.has_error()) {
        close();
        return seat;
    }
    // The cursor first: attach() can hand over a seat whose pointer is already announced, and the
    // cursor shape must exist by then (ordem section 11).
    input->open_cursor(connection, m_shell.compositor());
    if (m_seat.is_open()) {
        input->attach(m_seat.native_seat());
    }
    m_seat.set_change_route(seat_change_route{input, &route_capabilities});
    // The capabilities that came before the route was set are given now, so none is missed.
    input->capabilities_changed(m_seat.capabilities());
    return gltfx_rslt<void>::ok();
}

gltfx_rslt<void> absorb_missing_seat(const gltfx_rslt<void> &seat) noexcept {
    if (seat.has_error() && seat.err().code() != gltfx_err_code::not_found) {
        return gltfx_rslt<void>::err(seat.err());
    }
    return gltfx_rslt<void>::ok();
}

gltfx_rslt<void> wayland_display_backend::open_seat(wayland_display_adapter &connection) noexcept {
    return absorb_missing_seat(m_seat.open(connection));
}

void wayland_display_backend::close() noexcept {
    m_seat.set_change_route(seat_change_route{});
    if (m_input.has_value()) {
        m_input->close();
        m_input.reset();
    }
    m_seat.close();
    m_shell.close();
}

void wayland_display_backend::route_capabilities(void *context,
                                                 const seat_capabilities &capabilities) noexcept {
    static_cast<seat_input *>(context)->capabilities_changed(capabilities);
}

} // namespace glintfx::platform
