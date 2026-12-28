// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/input/input_target_table.hpp"

#include <new>
#include <utility>

// platform/input/input_target_table.cpp - atom 11 of INPUT-SEQUENCE-CORE. Storage doubles from 64
// with nothrow allocations, so no exception crosses the public API (GL-22).

namespace glintfx {

namespace {

constexpr std::size_t kStartCapacity = 64;

} // namespace

input_target_table::input_target_table(reserve_probe probe, void *context) noexcept
    : m_probe(probe), m_context(context) {}

input_target_table::entry *input_target_table::find(std::uintptr_t surface) noexcept {
    for (std::size_t i = 0; i < m_capacity; ++i) {
        if (m_entries[i].used && m_entries[i].surface == surface) {
            return &m_entries[i];
        }
    }
    return nullptr;
}

const input_target_table::entry *input_target_table::find(std::uintptr_t surface) const noexcept {
    for (std::size_t i = 0; i < m_capacity; ++i) {
        if (m_entries[i].used && m_entries[i].surface == surface) {
            return &m_entries[i];
        }
    }
    return nullptr;
}

// Takes the first free entry for the surface; answers false when every entry is in use.
bool input_target_table::place_in_free_entry(std::uintptr_t surface,
                                             std::uint32_t window) noexcept {
    for (std::size_t i = 0; i < m_capacity; ++i) {
        if (!m_entries[i].used) {
            m_entries[i] = entry{surface, window, true};
            return true;
        }
    }
    return false;
}

// A surface already bound is rebound in place; a new one takes a free entry, growing the table when
// none is free. A refused growth answers false and leaves the table as it was.
bool input_target_table::bind(std::uintptr_t surface, std::uint32_t window) noexcept {
    if (entry *existing = find(surface)) {
        existing->window = window;
        return true;
    }
    if (place_in_free_entry(surface, window)) {
        return true;
    }
    return grow() && place_in_free_entry(surface, window);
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

// Doubles the table, asking the probe first when there is one. Old entries are copied across.
bool input_target_table::grow() noexcept {
    const std::size_t wanted = m_capacity == 0 ? kStartCapacity : 2 * m_capacity;
    if (m_probe != nullptr && !m_probe(m_context, wanted)) {
        return false;
    }
    std::unique_ptr<entry[]> fresh(new (std::nothrow) entry[wanted]{});
    if (!fresh) {
        return false;
    }
    for (std::size_t i = 0; i < m_capacity; ++i) {
        fresh[i] = m_entries[i];
    }
    m_entries = std::move(fresh);
    m_capacity = wanted;
    return true;
}

} // namespace glintfx
