// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_byte_count.hpp"

#include <limits>

namespace glintfx::image::detail {

namespace {

// a * b when it is at most `limit`, checked before the multiplication so nothing wraps.
std::optional<std::uint64_t> product_within(std::uint64_t left, std::uint64_t right,
                                            std::uint64_t limit) noexcept {
    if (left != 0 && right > limit / left) {
        return std::nullopt;
    }
    return left * right;
}

} // namespace

std::optional<std::uint64_t> png_byte_count(std::uint64_t width, std::uint64_t height,
                                            std::uint64_t bytes_per_pixel,
                                            std::uint64_t size_limit) noexcept {
    const auto pixels = product_within(width, height, std::numeric_limits<std::uint64_t>::max());
    if (!pixels) {
        return std::nullopt;
    }
    return product_within(*pixels, bytes_per_pixel, size_limit);
}

} // namespace glintfx::image::detail
