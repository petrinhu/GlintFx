// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/input/focus_transition.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

#include <glintfx/platform/input/physical_key.hpp>

// platform/input/focus_transition.cpp - atom 7 of INPUT-SEQUENCE-CORE. The scans run in the fixed
// order of the header; a slot is released only when there is room in out for its fact.

namespace glintfx {

namespace {

constexpr std::uint32_t kKnownKeySpace = 256;
constexpr std::uint32_t kNativeLimit = 1024;
constexpr std::uint32_t kNumberedButtonCount = 32;

// The eight modifier keys, in the bit order of held_modifier_keys.
constexpr std::array<gltfx_physical_key, 8> kModifierKeys = {
    gltfx_physical_key::left_control,  gltfx_physical_key::left_shift,
    gltfx_physical_key::left_alt,      gltfx_physical_key::left_super,
    gltfx_physical_key::right_control, gltfx_physical_key::right_shift,
    gltfx_physical_key::right_alt,     gltfx_physical_key::right_super,
};

input_fact key_fact(key_slot slot, std::uint8_t modifiers, gltfx_time_point when) noexcept {
    input_fact fact{};
    fact.kind = input_fact_kind::key_released;
    fact.key = slot.key;
    fact.native_code = slot.native_code;
    fact.modifier_bits = modifiers;
    fact.received_at = when;
    fact.canceled = true;
    return fact;
}

input_fact button_fact(button_slot slot, std::uint8_t modifiers, gltfx_time_point when) noexcept {
    input_fact fact{};
    fact.kind = input_fact_kind::mouse_button_released;
    fact.button = slot.button;
    fact.native_code = slot.native_code;
    fact.modifier_bits = modifiers;
    fact.received_at = when;
    fact.canceled = true;
    return fact;
}

// Releases one key if it is down and there is room; answers how many facts it wrote (0 or 1).
std::size_t release_key(held_inputs &held, key_slot slot, gltfx_time_point when,
                        std::span<input_fact> out) noexcept {
    if (out.empty() || !held.is_down(slot)) {
        return 0;
    }
    if (!held.release(slot)) {
        return 0; // unreachable: the slot was down a moment ago
    }
    out[0] = key_fact(slot, held.modifier_bits(), when);
    return 1;
}

std::size_t release_button(held_inputs &held, button_slot slot, gltfx_time_point when,
                           std::span<input_fact> out) noexcept {
    if (out.empty() || !held.is_down(slot)) {
        return 0;
    }
    if (!held.release(slot)) {
        return 0; // unreachable: the slot was down a moment ago
    }
    out[0] = button_fact(slot, held.modifier_bits(), when);
    return 1;
}

std::size_t release_known_keys(held_inputs &held, gltfx_time_point when,
                               std::span<input_fact> out) noexcept {
    std::size_t written = 0;
    for (std::uint32_t value = 0; value < kKnownKeySpace && written < out.size(); ++value) {
        // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: every value
        const key_slot slot{static_cast<gltfx_physical_key>(value), 0};
        written += release_key(held, slot, when, out.subspan(written));
    }
    return written;
}

std::size_t release_unknown_keys(held_inputs &held, gltfx_time_point when,
                                 std::span<input_fact> out) noexcept {
    std::size_t written = 0;
    for (std::uint32_t code = 0; code < kNativeLimit && written < out.size(); ++code) {
        const key_slot slot{gltfx_physical_key::unknown, code};
        written += release_key(held, slot, when, out.subspan(written));
    }
    return written;
}

std::size_t release_numbered_buttons(held_inputs &held, gltfx_time_point when,
                                     std::span<input_fact> out) noexcept {
    std::size_t written = 0;
    for (std::uint32_t number = 1; number <= kNumberedButtonCount && written < out.size();
         ++number) {
        const button_slot slot{static_cast<gltfx_mouse_button>(number), 0};
        written += release_button(held, slot, when, out.subspan(written));
    }
    return written;
}

std::size_t release_unnumbered_buttons(held_inputs &held, gltfx_time_point when,
                                       std::span<input_fact> out) noexcept {
    std::size_t written = 0;
    for (std::uint32_t code = 0; code < kNativeLimit && written < out.size(); ++code) {
        const button_slot slot{gltfx_mouse_button::none, code};
        written += release_button(held, slot, when, out.subspan(written));
    }
    return written;
}

} // namespace

std::size_t cancel_keys(held_inputs &held, gltfx_time_point when,
                        std::span<input_fact> out) noexcept {
    const std::size_t known = release_known_keys(held, when, out);
    return known + release_unknown_keys(held, when, out.subspan(known));
}

std::size_t cancel_buttons(held_inputs &held, gltfx_time_point when,
                           std::span<input_fact> out) noexcept {
    const std::size_t numbered = release_numbered_buttons(held, when, out);
    return numbered + release_unnumbered_buttons(held, when, out.subspan(numbered));
}

void gain_focus(held_inputs &held, std::uint8_t modifier_bits) noexcept {
    const auto bits = static_cast<std::uint32_t>(modifier_bits);
    for (std::size_t bit = 0; bit < kModifierKeys.size(); ++bit) {
        if (((bits >> bit) & 1U) != 0U) {
            // Answers false when the key was already down: the bits are the same either way.
            static_cast<void>(held.press(key_slot{kModifierKeys[bit], 0}));
        }
    }
}

} // namespace glintfx
