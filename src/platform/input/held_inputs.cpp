// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/input/held_inputs.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "platform/input/physical_key_modifiers.hpp"

// platform/input/held_inputs.cpp - atom 6 of INPUT-SEQUENCE-CORE. Each set is a bit field; the
// unknown ones answer only below the native-code limit of 1024 (I11), beyond it nothing is kept.

namespace glintfx {

namespace {

constexpr std::uint32_t kTrackedNativeLimit = 1024;
// The known sets are bit fields of 4 words (256 keys) and 1 word (64 buttons). A value past them is
// refused: it is never down and changes nothing (I12), and no shift is ever past 63.
constexpr std::uint32_t kKnownKeyLimit = 256;
constexpr std::uint32_t kKnownButtonLimit = 64;

// Sets or clears one bit of one word; answers whether the bit changed.
bool set_bit(std::uint64_t &word, std::uint32_t bit, bool on) noexcept {
    const std::uint64_t mask = std::uint64_t{1} << bit;
    const bool was_on = (word & mask) != 0;
    if (on) {
        word |= mask;
    } else {
        word &= ~mask;
    }
    return was_on != on;
}

template <std::size_t Words>
bool set_in(std::array<std::uint64_t, Words> &bits, std::uint32_t index, bool on) noexcept {
    return set_bit(bits[index / 64U], index % 64U, on);
}

template <std::size_t Words>
bool bit_of(const std::array<std::uint64_t, Words> &bits, std::uint32_t index) noexcept {
    return ((bits[index / 64U] >> (index % 64U)) & 1U) != 0U;
}

} // namespace

bool held_inputs::press(key_slot slot) noexcept { return change_key(slot, true); }

bool held_inputs::release(key_slot slot) noexcept { return change_key(slot, false); }

bool held_inputs::press(button_slot slot) noexcept { return change_button(slot, true); }

bool held_inputs::release(button_slot slot) noexcept { return change_button(slot, false); }

bool held_inputs::is_down(key_slot slot) const noexcept {
    if (slot.key != gltfx_physical_key::unknown) {
        const auto index = static_cast<std::uint32_t>(slot.key);
        return index < kKnownKeyLimit && bit_of(m_known_keys, index);
    }
    if (slot.native_code >= kTrackedNativeLimit) {
        return false;
    }
    return bit_of(m_unknown_keys, slot.native_code);
}

bool held_inputs::is_down(button_slot slot) const noexcept {
    if (slot.button != gltfx_mouse_button::none) {
        const auto index = static_cast<std::uint32_t>(slot.button);
        return index < kKnownButtonLimit && ((m_known_buttons >> index) & 1U) != 0U;
    }
    if (slot.native_code >= kTrackedNativeLimit) {
        return false;
    }
    return bit_of(m_unknown_buttons, slot.native_code);
}

std::uint8_t held_inputs::modifier_bits() const noexcept { return m_modifier_bits; }

bool held_inputs::change_key(key_slot slot, bool on) noexcept {
    if (slot.key != gltfx_physical_key::unknown) {
        return change_known_key(slot.key, on);
    }
    if (slot.native_code >= kTrackedNativeLimit) {
        return false;
    }
    return set_in(m_unknown_keys, slot.native_code, on);
}

bool held_inputs::change_known_key(gltfx_physical_key key, bool on) noexcept {
    if (static_cast<std::uint32_t>(key) >= kKnownKeyLimit) {
        return false;
    }
    const bool changed = set_in(m_known_keys, static_cast<std::uint32_t>(key), on);
    const std::optional<std::uint8_t> bit = modifier_bit(key);
    if (changed && bit.has_value()) {
        if (on) {
            m_modifier_bits = static_cast<std::uint8_t>(m_modifier_bits | *bit);
        } else {
            m_modifier_bits =
                static_cast<std::uint8_t>(m_modifier_bits & static_cast<std::uint8_t>(~*bit));
        }
    }
    return changed;
}

bool held_inputs::change_button(button_slot slot, bool on) noexcept {
    if (slot.button != gltfx_mouse_button::none) {
        const auto index = static_cast<std::uint32_t>(slot.button);
        return index < kKnownButtonLimit && set_bit(m_known_buttons, index, on);
    }
    if (slot.native_code >= kTrackedNativeLimit) {
        return false;
    }
    return set_in(m_unknown_buttons, slot.native_code, on);
}

} // namespace glintfx
