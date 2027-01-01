// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <string_view>

#include <glintfx/core/diag/id.hpp>
#include <glintfx/export.hpp>

// core/diag/lookup.hpp - what the diagnostic registry says about one identifier.
//
// Every view returned here points at read-only data of the library: nothing is copied or
// allocated, nothing has to be freed, and the view stays valid while the library is loaded.
//
// An identifier this build does not know (for example one produced by a newer glintfx, or
// gltfx_diag_id::unknown) has the name "unknown", and the other four queries return an empty view.
//
// In this version no error carries an identifier yet: these queries take the enumerator.

namespace glintfx {

// The name token, for example "gfss_color_bad_hex". Part of the contract.
[[nodiscard]] GLINTFX_API std::string_view gltfx_diag_name(gltfx_diag_id id) noexcept;

// The number as a person searches it, for example "GF3012". Part of the contract.
[[nodiscard]] GLINTFX_API std::string_view gltfx_diag_number(gltfx_diag_id id) noexcept;

// One short English sentence saying what happened. Not part of the contract: it may be reworded.
[[nodiscard]] GLINTFX_API std::string_view gltfx_diag_message(gltfx_diag_id id) noexcept;

// How to fix it, in English. Not part of the contract.
[[nodiscard]] GLINTFX_API std::string_view gltfx_diag_help(gltfx_diag_id id) noexcept;

// The address of the page that explains the identifier. Not part of the contract.
[[nodiscard]] GLINTFX_API std::string_view gltfx_diag_url(gltfx_diag_id id) noexcept;

} // namespace glintfx
