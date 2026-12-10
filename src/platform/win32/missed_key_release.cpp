// SPDX-License-Identifier: AGPL-3.0-or-later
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

void missed_key_release::key_pressed(key_slot slot, int virtual_key) noexcept {
    if (!in_table(slot.key)) {
        return;
    }
    m_entries[static_cast<std::size_t>(slot.key)] =
        entry{true, false, slot.key, virtual_key, slot.native_code};
}

void missed_key_release::key_released(key_slot slot) noexcept {
    if (in_table(slot.key)) {
        m_entries[static_cast<std::size_t>(slot.key)] = entry{};
    }
}

void missed_key_release::inherit_modifiers(std::uint8_t bits) noexcept {
    for (const gltfx_physical_key modifier : k_modifiers) {
        const auto bit = modifier_bit(modifier);
        if (bit.has_value() && (bits & *bit) != 0) {
            m_entries[static_cast<std::size_t>(modifier)] =
                entry{true, true, modifier, virtual_key_of(modifier), 0};
        }
    }
}

bool missed_key_release::is_held(key_slot slot) const noexcept {
    return in_table(slot.key) && m_entries[static_cast<std::size_t>(slot.key)].held;
}

std::size_t missed_key_release::take(const key_state_reader &keys, missed_key_scope scope,
                                     std::span<key_slot> out) noexcept {
    std::size_t count = 0;
    for (std::size_t index = 0; index < m_entries.size(); ++index) {
        entry &held = m_entries[index];
        if (!held.held || count >= out.size()) {
            continue;
        }
        const bool in_scope =
            scope == missed_key_scope::every_key || is_silent(held.key) || held.inherited;
        if (!in_scope || keys.is_down(held.virtual_key)) {
            continue;
        }
        out[count] = key_slot{held.key, held.native_code};
        ++count;
        held = entry{};
    }
    return count;
}

void missed_key_release::clear() noexcept { m_entries = {}; }

} // namespace glintfx::platform

#endif // defined(_WIN32)
