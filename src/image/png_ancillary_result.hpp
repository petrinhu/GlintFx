// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

// image/png_ancillary_result.hpp - what one ancillary chunk comes to: kept as stored, dropped
// because it breaks a rule (out of place, repeated, or malformed), or valid but not read by this
// version. Each value is counted once in one counter of image/png_info.hpp. Internal to the
// library.

namespace glintfx::image::detail {

enum class png_ancillary_result : std::uint8_t {
    kept,
    malformed,
    not_read,
};

} // namespace glintfx::image::detail
