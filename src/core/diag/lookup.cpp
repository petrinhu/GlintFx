// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <glintfx/core/diag/lookup.hpp>

#include "table.hpp"

// core/diag/lookup.cpp - the search over the generated table (table.cpp). A linear search, like
// err_code.cpp's: nothing here runs on a hot path. An identifier the table does not have gets the
// fallback of lookup.hpp, never undefined behavior.

namespace glintfx {

namespace {

const core::diag_entry *find_entry(gltfx_diag_id id) noexcept {
    for (const core::diag_entry &entry : core::diag_table()) {
        if (entry.id == id) {
            return &entry;
        }
    }
    return nullptr;
}

} // namespace

std::string_view gltfx_diag_name(gltfx_diag_id id) noexcept {
    const core::diag_entry *entry = find_entry(id);
    return entry != nullptr ? entry->name : std::string_view{"unknown"};
}

std::string_view gltfx_diag_number(gltfx_diag_id id) noexcept {
    const core::diag_entry *entry = find_entry(id);
    return entry != nullptr ? entry->number : std::string_view{};
}

std::string_view gltfx_diag_message(gltfx_diag_id id) noexcept {
    const core::diag_entry *entry = find_entry(id);
    return entry != nullptr ? entry->message : std::string_view{};
}

std::string_view gltfx_diag_help(gltfx_diag_id id) noexcept {
    const core::diag_entry *entry = find_entry(id);
    return entry != nullptr ? entry->help : std::string_view{};
}

std::string_view gltfx_diag_url(gltfx_diag_id id) noexcept {
    const core::diag_entry *entry = find_entry(id);
    return entry != nullptr ? entry->url : std::string_view{};
}

} // namespace glintfx
