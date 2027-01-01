// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <span>
#include <string_view>

#include <glintfx/core/diag/id.hpp>
#include <glintfx/core/err_code.hpp>

// core/diag/table.hpp - internal: the shape of the diagnostic table that table.cpp (generated)
// fills and lookup.cpp searches.

namespace glintfx::core {

struct diag_entry {
    gltfx_diag_id id = gltfx_diag_id::unknown;
    // The error code that travels with this identifier; the pair is fixed once published.
    gltfx_err_code code = gltfx_err_code::unknown;
    std::string_view name{};
    std::string_view number{};
    std::string_view message{};
    std::string_view help{};
    std::string_view url{};
};

[[nodiscard]] std::span<const diag_entry> diag_table() noexcept;

} // namespace glintfx::core
