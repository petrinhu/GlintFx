// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <optional>

// image/png_byte_count.hpp - the byte count of an image in one output form, the one count both
// decode calls use (IMG-PNG, P-71). A count that does not fit the limit is refused by the caller as
// limit_exceeded "pixels". Internal to the library.

namespace glintfx::image::detail {

// width * height * bytes_per_pixel, or nothing when the product does not fit `size_limit`. Each
// multiplication is checked before it is done, so the count never wraps.
[[nodiscard]] std::optional<std::uint64_t> png_byte_count(std::uint64_t width, std::uint64_t height,
                                                          std::uint64_t bytes_per_pixel,
                                                          std::uint64_t size_limit) noexcept;

} // namespace glintfx::image::detail
