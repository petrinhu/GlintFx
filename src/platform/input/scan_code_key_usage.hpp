// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/platform/input/physical_key.hpp>

// platform/input/scan_code_key_usage.hpp - atom 3 of INPUT-SEQUENCE-CORE: the Windows scan code
// (the byte, and the extended bit that the E0 prefix sets) to the place of the key.
// unknown for a code the table does not list.

namespace glintfx {

[[nodiscard]] gltfx_physical_key scan_code_to_physical(std::uint8_t scan, bool extended) noexcept;

} // namespace glintfx
