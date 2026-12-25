// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include "compression/inflate_state.hpp"
#include "image/png_refusal.hpp"

// image/png_inflate_map.hpp - the internal refusals of the inflate, turned into the public fichas
// of image/png_decode.hpp (IMG-PNG, errata N4 section 4; ordem 2.3). Internal to the library.

namespace glintfx::image::detail {

// The parse_failure of a refused inflate, with its ficha and `offset` (the first IDAT chunk). The
// switch has no default on purpose: a new inflate refusal breaks the build here, never maps to a
// wrong ficha.
[[nodiscard]] png_refusal png_map_inflate_refusal(compression::detail::inflate_refusal reason,
                                                  std::uint64_t offset) noexcept;

} // namespace glintfx::image::detail
