// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <glintfx/core/diag/lookup.hpp>

// RED STUB (DIAG-D1): no search yet.

namespace glintfx {

std::string_view gltfx_diag_name(gltfx_diag_id /*id*/) noexcept { return "unknown"; }

std::string_view gltfx_diag_number(gltfx_diag_id /*id*/) noexcept { return {}; }

std::string_view gltfx_diag_message(gltfx_diag_id /*id*/) noexcept { return {}; }

std::string_view gltfx_diag_help(gltfx_diag_id /*id*/) noexcept { return {}; }

std::string_view gltfx_diag_url(gltfx_diag_id /*id*/) noexcept { return {}; }

} // namespace glintfx
