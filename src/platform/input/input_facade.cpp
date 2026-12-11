// SPDX-License-Identifier: AGPL-3.0-or-later
#include <glintfx/platform/input/input.hpp>

#include "platform/input/input_impl.hpp"

namespace glintfx {

gltfx_input input_internal_access::make(input_impl *impl) noexcept { return gltfx_input(impl); }

bool gltfx_input::has_focus() const noexcept { return m_impl->step->has_focus(); }

bool gltfx_input::key_is_down(gltfx_physical_key key) const noexcept {
    return m_impl->step->key_is_down(key);
}

std::uint32_t gltfx_input::key_presses_this_step(gltfx_physical_key key) const noexcept {
    return m_impl->step->key_presses(key);
}

std::uint32_t gltfx_input::key_releases_this_step(gltfx_physical_key key) const noexcept {
    return m_impl->step->key_releases(key);
}

std::uint32_t gltfx_input::key_canceled_releases_this_step(gltfx_physical_key key) const noexcept {
    return m_impl->step->key_canceled_releases(key);
}

gltfx_held_modifiers gltfx_input::held_modifiers() const noexcept {
    // Only the bits of the step: the same conversion gltfx_held_modifiers_of makes for an event.
    gltfx_input_event bits{};
    bits.held_modifier_keys = m_impl->step->held_modifiers();
    return gltfx_held_modifiers_of(bits);
}

bool gltfx_input::mouse_button_is_down(gltfx_mouse_button button) const noexcept {
    return m_impl->step->button_is_down(button);
}

std::uint32_t
gltfx_input::mouse_button_presses_this_step(gltfx_mouse_button button) const noexcept {
    return m_impl->step->button_presses(button);
}

std::uint32_t
gltfx_input::mouse_button_releases_this_step(gltfx_mouse_button button) const noexcept {
    return m_impl->step->button_releases(button);
}

std::uint32_t
gltfx_input::mouse_button_canceled_releases_this_step(gltfx_mouse_button button) const noexcept {
    return m_impl->step->button_canceled_releases(button);
}

gltfx_rslt<std::uint32_t> gltfx_input::mouse_button_count() const noexcept {
    return m_impl->button_count();
}

bool gltfx_input::mouse_is_inside_window() const noexcept {
    return m_impl->step->mouse_is_inside_window();
}

gltfx_vec2_screen gltfx_input::mouse_pixel_position() const noexcept {
    return m_impl->step->mouse_pixel_position();
}

gltfx_vec2_screen gltfx_input::mouse_logical_position() const noexcept {
    return m_impl->step->mouse_logical_position();
}

gltfx_vec2_screen gltfx_input::wheel_notches_this_step() const noexcept {
    return m_impl->step->wheel_notches_this_step();
}

std::span<const gltfx_input_event> gltfx_input::events() const noexcept {
    return m_impl->step->events();
}

} // namespace glintfx
