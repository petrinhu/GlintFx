// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/win32/missed_key_release.hpp"

#if defined(_WIN32)

#include "platform/input/physical_key_modifiers.hpp"
#include "platform/win32/modifier_virtual_key.hpp"

namespace glintfx::platform {

namespace {

constexpr gltfx_physical_key k_modifiers[] = {
    gltfx_physical_key::left_control,  gltfx_physical_key::left_shift,
    gltfx_physical_key::left_alt,      gltfx_physical_key::left_super,
    gltfx_physical_key::right_control, gltfx_physical_key::right_shift,
    gltfx_physical_key::right_alt,     gltfx_physical_key::right_super,
};

bool is_silent(gltfx_physical_key key) noexcept {
    return key == gltfx_physical_key::left_shift || key == gltfx_physical_key::right_shift ||
           key == gltfx_physical_key::left_super || key == gltfx_physical_key::right_super;
}

// Physical keys index the table; every key this layer names is below 256.
bool in_table(gltfx_physical_key key) noexcept { return static_cast<std::size_t>(key) < 256; }

} // namespace

const missed_key_release::entry *missed_key_release::find(key_slot slot) const noexcept {
    if (slot.key == gltfx_physical_key::unknown) {
        return slot.native_code < m_unnamed.size() ? &m_unnamed[slot.native_code] : nullptr;
    }
    return in_table(slot.key) ? &m_named[static_cast<std::size_t>(slot.key)] : nullptr;
}

missed_key_release::entry *missed_key_release::find_mutable(key_slot slot) noexcept {
    return const_cast<entry *>(static_cast<const missed_key_release *>(this)->find(slot));
}

void missed_key_release::key_pressed(key_slot slot, int virtual_key) noexcept {
    if (entry *held = find_mutable(slot)) {
        *held = entry{true, false, slot.key, virtual_key, slot.native_code};
    }
}

void missed_key_release::key_released(key_slot slot) noexcept {
    if (entry *held = find_mutable(slot)) {
        *held = entry{};
    }
}

void missed_key_release::inherit_modifiers(std::uint8_t bits) noexcept {
    for (const gltfx_physical_key modifier : k_modifiers) {
        const auto bit = modifier_bit(modifier);
        if (bit.has_value() && (bits & *bit) != 0) {
            m_named[static_cast<std::size_t>(modifier)] =
                entry{true, true, modifier, virtual_key_of(modifier), 0};
        }
    }
}

bool missed_key_release::is_held(key_slot slot) const noexcept {
    const entry *found = find(slot);
    return found != nullptr && found->held;
}

std::size_t missed_key_release::take(const key_state_reader &keys, missed_key_scope scope,
                                     std::span<key_slot> out) noexcept {
    std::size_t count = 0;
    const auto recover = [&](entry &held) noexcept {
        if (!held.held || count >= out.size()) {
            return;
        }
        const bool in_scope =
            scope == missed_key_scope::every_key || is_silent(held.key) || held.inherited;
        if (!in_scope || keys.is_down(held.virtual_key)) {
            return;
        }
        out[count] = key_slot{held.key, held.native_code};
        ++count;
        held = entry{};
    };
    for (entry &held : m_named) {
        recover(held);
    }
    for (entry &held : m_unnamed) {
        recover(held);
    }
    return count;
}

void missed_key_release::clear() noexcept {
    m_named = {};
    m_unnamed = {};
}

} // namespace glintfx::platform

#endif // defined(_WIN32)
