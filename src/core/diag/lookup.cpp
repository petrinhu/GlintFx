// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <glintfx/core/diag/lookup.hpp>

#include "table.hpp"

// core/diag/lookup.cpp - the search over the generated table (table.cpp). A linear search, like
// err_code.cpp's: nothing here runs on a hot path. An identifier the table does not have gets the
// fallback of lookup.hpp, never undefined behavior.

namespace glintfx {

namespace {

// A copy, not a pointer: an entry is a handful of views of static data.
core::diag_entry entry_of(gltfx_diag_id id) noexcept {
    for (const core::diag_entry &entry : core::diag_table()) {
        if (entry.id == id) {
            return entry;
        }
    }
    return core::diag_entry{.name = "unknown"};
}

} // namespace

std::string_view gltfx_diag_name(gltfx_diag_id id) noexcept { return entry_of(id).name; }

std::string_view gltfx_diag_number(gltfx_diag_id id) noexcept { return entry_of(id).number; }

std::string_view gltfx_diag_message(gltfx_diag_id id) noexcept { return entry_of(id).message; }

std::string_view gltfx_diag_help(gltfx_diag_id id) noexcept { return entry_of(id).help; }

std::string_view gltfx_diag_url(gltfx_diag_id id) noexcept { return entry_of(id).url; }

} // namespace glintfx
