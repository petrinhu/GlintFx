// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

#include "image/png_ihdr.hpp"
#include "image/png_refusal.hpp"

// image/png_plte.hpp - the PLTE chunk, PNG 3 section 11.2.2, checked against the IHDR it follows
// (image/png_info.hpp, THE CHUNK WALK: "plte"). Internal to the library. The walk checks PLTE's
// place (chunk_order) before calling this.

namespace glintfx::image::detail {

// Returns the number of palette entries when the PLTE is valid for `header`, or the refusal "plte"
// at `offset`: empty or not a multiple of 3 bytes; more than 256 entries; a greyscale image (colour
// types 0 and 4); an indexed image with more entries than its bit depth can index.
[[nodiscard]] std::expected<std::size_t, png_refusal>
png_check_plte(std::span<const std::byte> data, const png_header &header,
               std::uint64_t offset) noexcept;

} // namespace glintfx::image::detail
