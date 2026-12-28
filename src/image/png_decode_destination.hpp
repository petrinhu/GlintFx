// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include "image/png_decode_geometry.hpp"
#include "image/png_refusal.hpp"

// image/png_decode_destination.hpp - the caller's destination of one decode, checked before any
// byte is written (IMG-PNG, image/png_decode.hpp, THE REFUSALS, argument refusals in their order):
// bytes_per_row, then pixels (its size, counted so the product never wraps, and not shared with the
// file), then scratch (its size, and not shared with the file or the pixels). Internal to the
// library.

namespace glintfx::image::detail {

// The destination as the internal decode sees it. The form is the public gltfx_png_output_format
// value: 1 is rgba8, 0 is unspecified, anything else is unknown.
struct png_decode_destination {
    std::uint8_t output_format = 0;
    std::span<std::byte> pixels{};
    std::size_t bytes_per_row = 0;
    std::span<std::byte> scratch{};
};

// The first argument refusal that applies, or nothing when the destination is valid for `geometry`.
[[nodiscard]] std::optional<png_refusal>
png_check_destination(const png_decode_destination &destination, std::span<const std::byte> file,
                      const png_decode_geometry &geometry) noexcept;

} // namespace glintfx::image::detail
