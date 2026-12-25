// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

// image/png_sample_mask.hpp - the mask that sets to 0 the bits of a sample above the bit depth,
// used by tRNS and bKGD (PNG 3 sections 11.3.1.1 and 11.3.4.1). Internal to the library.

namespace glintfx::image::detail {

constexpr std::uint16_t png_sample_mask(std::uint8_t depth) noexcept {
    return depth >= 16U ? std::uint16_t{0xFFFFU} : static_cast<std::uint16_t>((1U << depth) - 1U);
}

} // namespace glintfx::image::detail
