// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include "image/png_collected.hpp"

// image/png_colour_decide.hpp - which colour chunk decides the colour of the image, and what it
// says (PNG 3 section 4.3 priority; the interpretation table of image/png_color.hpp). Internal to
// the library. The codes are the numbers the colour tests use: deciding 0 none, 1 cICP, 2 iCCP, 3
// sRGB, 4 cHRM and gAMA; the interpretation 0 assumed sRGB, 1 declared sRGB, 2 linear, 3 other.

namespace glintfx::image::detail {

struct png_colour_decision {
    std::uint8_t deciding = 0;
    std::uint8_t interpretation = 0;
};

// Pure: reads the kept colour chunks and returns the decision. Stub until the green step of
// commit 2.
png_colour_decision png_decide_colour(const png_colour_fields &colour) noexcept;

} // namespace glintfx::image::detail
