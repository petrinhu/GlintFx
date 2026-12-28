// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <span>

// image/png_overlap.hpp - whether two byte ranges share a byte (IMG-PNG, ordem 2.2: the destination
// shares no byte with the file, nor the working memory with the file or the pixels). Internal to
// the library.

namespace glintfx::image::detail {

// True when `left` and `right` have at least one byte in common. An empty range shares nothing.
[[nodiscard]] bool ranges_overlap(std::span<const std::byte> left,
                                  std::span<const std::byte> right) noexcept;

} // namespace glintfx::image::detail
