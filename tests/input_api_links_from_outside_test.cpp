// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
//
// input_api_links_from_outside_test.cpp - every public input function is exported, and a program
// outside the library can take its address and link. check_exports.sh only rejects a symbol that is
// exported and should not be; a MISSING symbol passes it silently (measured). This test is the one
// that catches the missing one: the linker fails here when a shared library does not export a
// function named below. It only bites in the SHARED build (Linux and the DLL): in the static build
// every symbol is linked in anyway, so this case passes there without proving anything.
//
// Links against glintfx::glintfx only, like any consumer.

#include <glintfx/platform/input/input.hpp>
#include <glintfx/platform/input/input_event.hpp>
#include <glintfx/platform/input/physical_key.hpp>
#include <glintfx/platform/window/display.hpp>
#include <glintfx/platform/window/window.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

namespace {

// A concept, not a bare requires-expression: outside a template a missing member is a hard error.
template <typename T>
concept has_mouse_button_count = requires(const T &i) { i.mouse_button_count(); };

} // namespace

GLINTFX_TEST(every_new_public_input_function_links_from_outside) {
    // The addresses are kept in a volatile array so the compiler cannot drop them.
    const volatile auto key_name = &glintfx::gltfx_physical_key_name;
    const volatile auto held = &glintfx::gltfx_held_modifiers_of;
    const volatile auto has_focus = &glintfx::gltfx_input::has_focus;
    const volatile auto key_is_down = &glintfx::gltfx_input::key_is_down;
    const volatile auto key_presses = &glintfx::gltfx_input::key_presses_this_step;
    const volatile auto key_releases = &glintfx::gltfx_input::key_releases_this_step;
    const volatile auto key_canceled = &glintfx::gltfx_input::key_canceled_releases_this_step;
    const volatile auto held_modifiers = &glintfx::gltfx_input::held_modifiers;
    const volatile auto button_is_down = &glintfx::gltfx_input::mouse_button_is_down;
    const volatile auto button_presses = &glintfx::gltfx_input::mouse_button_presses_this_step;
    const volatile auto button_releases = &glintfx::gltfx_input::mouse_button_releases_this_step;
    const volatile auto button_canceled =
        &glintfx::gltfx_input::mouse_button_canceled_releases_this_step;
    const volatile auto inside = &glintfx::gltfx_input::mouse_is_inside_window;
    const volatile auto pixel = &glintfx::gltfx_input::mouse_pixel_position;
    const volatile auto logical = &glintfx::gltfx_input::mouse_logical_position;
    const volatile auto wheel = &glintfx::gltfx_input::wheel_notches_this_step;
    const volatile auto events = &glintfx::gltfx_input::events;
    const volatile auto window_input = &glintfx::gltfx_window::input;
    const volatile auto pump = &glintfx::gltfx_display::pump_events;

    GLINTFX_CHECK(key_name != nullptr && held != nullptr && has_focus != nullptr);
    GLINTFX_CHECK(key_is_down != nullptr && key_presses != nullptr && key_releases != nullptr);
    GLINTFX_CHECK(key_canceled != nullptr && held_modifiers != nullptr);
    GLINTFX_CHECK(button_is_down != nullptr && button_presses != nullptr);
    GLINTFX_CHECK(button_releases != nullptr && button_canceled != nullptr);
    // mouse_button_count is removed before 1.0: it must not be callable from outside.
    constexpr bool has_button_count = has_mouse_button_count<glintfx::gltfx_input>;
    GLINTFX_CHECK(!has_button_count);
    GLINTFX_CHECK(inside != nullptr && pixel != nullptr);
    GLINTFX_CHECK(logical != nullptr && wheel != nullptr && events != nullptr);
    GLINTFX_CHECK(window_input != nullptr && pump != nullptr);
}
