// SPDX-License-Identifier: AGPL-3.0-or-later
#include "platform/input/input_target_table.hpp"

// platform/input/input_target_table.cpp - atom 11 of INPUT-SEQUENCE-CORE. Linear scan over a fixed
// table: no allocation, no exception, and a few entries at most in practice.

namespace glintfx {

input_target_table::entry *input_target_table::find(std::uintptr_t surface) noexcept {
    for (entry &candidate : m_entries) {
        if (candidate.used && candidate.surface == surface) {
            return &candidate;
        }
    }
    return nullptr;
}

const input_target_table::entry *input_target_table::find(std::uintptr_t surface) const noexcept {
    for (const entry &candidate : m_entries) {
        if (candidate.used && candidate.surface == surface) {
            return &candidate;
        }
    }
    return nullptr;
}

// A surface already bound is rebound in place; a new one takes the first free entry.
void input_target_table::bind(std::uintptr_t surface, std::uint32_t window) noexcept {
    if (entry *existing = find(surface)) {
        existing->window = window;
        return;
    }
    for (entry &candidate : m_entries) {
        if (!candidate.used) {
            candidate = entry{surface, window, true};
            return;
        }
    }
}

void input_target_table::unbind(std::uintptr_t surface) noexcept {
    if (entry *existing = find(surface)) {
        existing->used = false;
    }
}

std::optional<std::uint32_t> input_target_table::target_of(std::uintptr_t surface) const noexcept {
    const entry *existing = find(surface);
    if (existing == nullptr) {
        return std::nullopt;
    }
    return existing->window;
}

} // namespace glintfx
