// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>

#include <wayland-client.h>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/seat_capabilities.hpp"
#include "platform/wayland/display_adapter.hpp"
#include "platform/wayland/input_fact_sink.hpp"
#include "platform/wayland/seat_input.hpp"
#include "wayland_cursor_fixture.hpp"
#include "wayland_proxy_owners.hpp"

// wayland_seat_input_test.cpp - WL-KEYBOARD atom 5 (ordem-wl-entrada.md section 2.1 and the
// test table of section 3). The seat layer opens and closes the keyboard and the pointer as the
// capabilities say, against the protocol fake in its private socket; and the window table
// refuses the 65th surface, reading the refusal back since bind() cannot report it.

namespace {

using glintfx::platform::seat_capabilities;
using glintfx::platform::seat_capability;
using glintfx::platform::seat_input;
using glintfx::platform::wayland_display_adapter;

constexpr std::uint32_t k_seat_version = 4;
constexpr std::uint32_t k_table_capacity = 64;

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

glintfx_test::compositor_owner compositor_from_globals(wayland_display_adapter &display) {
    const auto *global = display.globals().find_by_interface("wl_compositor");
    if (global == nullptr) {
        return {};
    }
    auto bound = display.bind(*global, wl_compositor_interface, 4);
    if (bound.has_error()) {
        return {};
    }
    return glintfx_test::compositor_owner(static_cast<wl_compositor *>(bound.value()));
}

wl_surface *fake_surface(std::uintptr_t index) {
    // NOLINTNEXTLINE(performance-no-int-to-ptr) reason: fake key, never dereferenced
    return reinterpret_cast<wl_surface *>(index << 4U);
}

} // namespace

GLINTFX_TEST(capabilities_open_and_close_the_keyboard_and_the_pointer) {
    wl_fake::fake_config config;
    config.seat = true;
    config.keyboard = true;
    glintfx_test::fake_session session(config);
    wayland_display_adapter display;
    GLINTFX_CHECK(!display.open().has_error());
    const auto seat_owned = seat_from_globals(display);
    wl_seat *seat = seat_owned.get();
    GLINTFX_CHECK(seat != nullptr);

    seat_input input(glintfx::platform::input_fact_sink{nullptr, &ignore_fact, &ignore_repeat});
    input.attach(seat);
    seat_capabilities both;
    both.set_capability(seat_capability::keyboard, true);
    both.set_capability(seat_capability::pointer, true);
    input.capabilities_changed(both);
    GLINTFX_CHECK(input.keyboard_open());
    GLINTFX_CHECK(input.pointer_open());
    wl_display_roundtrip(display.native_display());
    GLINTFX_CHECK(session.counts().keyboard_created == 1);
    GLINTFX_CHECK(session.counts().pointer_created == 1);

    seat_capabilities pointer_only;
    pointer_only.set_capability(seat_capability::pointer, true);
    input.capabilities_changed(pointer_only);
    GLINTFX_CHECK(!input.keyboard_open());
    GLINTFX_CHECK(input.pointer_open());
    input.close();
    GLINTFX_CHECK(!input.pointer_open());
}

GLINTFX_TEST(the_table_takes_more_surfaces_than_its_first_64_places) {
    // The merged core's table grows on demand (input_target_table.hpp): no fixed refusal at 64.
    seat_input input(glintfx::platform::input_fact_sink{nullptr, &ignore_fact, &ignore_repeat});
    constexpr std::uintptr_t k_surfaces = k_table_capacity + 6;
    for (std::uintptr_t i = 1; i <= k_surfaces; ++i) {
        GLINTFX_CHECK(input.add_window(fake_surface(i), 1));
    }
}

GLINTFX_TEST(the_first_enter_after_open_cursor_sets_a_cursor) {
    wl_fake::fake_config config;
    config.seat = true;
    config.shm = true; // our arrow is the one that goes out: cursor-shape is off
    config.cursor_shape = false;
    glintfx_test::fake_session session(config);
    wayland_display_adapter display;
    GLINTFX_CHECK(!display.open().has_error());
    const auto seat_owned = seat_from_globals(display);
    wl_seat *seat = seat_owned.get();
    const auto compositor_owned = compositor_from_globals(display);
    wl_compositor *compositor = compositor_owned.get();
    GLINTFX_CHECK(seat != nullptr && compositor != nullptr);

    seat_input input(glintfx::platform::input_fact_sink{nullptr, &ignore_fact, &ignore_repeat});
    input.attach(seat);
    seat_capabilities pointer;
    pointer.set_capability(seat_capability::pointer, true);
    input.capabilities_changed(pointer);
    input.open_cursor(display, compositor);
    // The window's own surface: a real enter always names one. The arrow is made at the first
    // show that needs it, so the window's surface is the one the enter carries.
    wl_surface *window_surface = wl_compositor_create_surface(compositor);
    GLINTFX_CHECK(window_surface != nullptr);
    wl_display_roundtrip(display.native_display());
    session.send_pointer_enter(77);
    wl_display_roundtrip(display.native_display());
    // The set_cursor request is written during the roundtrip above, after its flush: a third
    // roundtrip sends it to the fake compositor before the count is read.
    wl_display_roundtrip(display.native_display());

    // The enter carried serial 77; the seat layer's pointer asked for the arrow with it.
    const auto seen = session.counts();
    GLINTFX_CHECK(seen.set_cursor_serials.size() == 1);
    GLINTFX_CHECK(seen.set_cursor_serials.size() == 1 && seen.set_cursor_serials[0] == 77);
    input.close();
    wl_surface_destroy(window_surface);
}

// Attach seam of atom 5 (INPUT-EVENTS, the c4 draft): the table answers false or true
// depending on the memory it is granted. Its helpers stay in their own namespace.
namespace attach_seam {

using glintfx::platform::input_fact_sink;
using glintfx::platform::seat_input;

namespace {

void drop_fact(void *, std::uint32_t, const glintfx::input_fact &) noexcept {}
void drop_rate(void *, std::uint32_t, glintfx::gltfx_duration) noexcept {}

bool refuse_every_growth(void *, std::size_t) noexcept { return false; }

bool grant_every_growth(void *, std::size_t) noexcept { return true; }

input_fact_sink dropping_sink() noexcept {
    return input_fact_sink{.context = nullptr, .deliver = &drop_fact, .repeat_changed = &drop_rate};
}

} // namespace

} // namespace attach_seam
using attach_seam::dropping_sink;
using attach_seam::grant_every_growth;
using attach_seam::refuse_every_growth;

GLINTFX_TEST(attach_answers_false_without_memory) {
    seat_input seats(dropping_sink(), &refuse_every_growth, nullptr);
    int marker = 0;
    auto *surface = reinterpret_cast<wl_surface *>(&marker);

    GLINTFX_CHECK(!seats.add_window(surface, 1));
}

GLINTFX_TEST(attach_answers_true_when_memory_is_granted) {
    seat_input seats(dropping_sink(), &grant_every_growth, nullptr);
    int marker = 0;
    auto *surface = reinterpret_cast<wl_surface *>(&marker);

    GLINTFX_CHECK(seats.add_window(surface, 1));
    seats.remove_window(surface);
}
