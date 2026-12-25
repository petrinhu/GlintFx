// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_decode_destination.hpp"

#include <limits>

#include "image/png_overlap.hpp"
#include "image/png_scratch.hpp"

namespace glintfx::image::detail {

namespace {

std::optional<png_refusal> refuse_argument(const char *token) noexcept {
    return png_refusal{png_refusal_code::invalid_argument, token, 0};
}

std::optional<png_refusal> check_stride(const png_decode_destination &destination,
                                        const png_decode_geometry &geometry) noexcept {
    if (destination.bytes_per_row < geometry.min_bytes_per_row) {
        return refuse_argument("bytes_per_row");
    }
    return std::nullopt;
}

// height * bytes_per_row is counted in 64 bits, and refused when it would wrap: a row length large
// enough to wrap the product is refused too.
std::optional<png_refusal> check_pixels(const png_decode_destination &destination,
                                        std::span<const std::byte> file,
                                        const png_decode_geometry &geometry) noexcept {
    const auto stride = static_cast<std::uint64_t>(destination.bytes_per_row);
    if (stride != 0 && geometry.height > std::numeric_limits<std::uint64_t>::max() / stride) {
        return refuse_argument("pixels");
    }
    const std::uint64_t needed = geometry.height * stride;
    if (destination.pixels.size() < needed || ranges_overlap(file, destination.pixels)) {
        return refuse_argument("pixels");
    }
    return std::nullopt;
}

std::optional<png_refusal> check_scratch(const png_decode_destination &destination,
                                         std::span<const std::byte> file,
                                         const png_decode_geometry &geometry) noexcept {
    const std::uint64_t needed = png_scratch_bytes(geometry.raw_row_bytes);
    if (destination.scratch.size() < needed || ranges_overlap(file, destination.scratch) ||
        ranges_overlap(destination.pixels, destination.scratch)) {
        return refuse_argument("scratch");
    }
    return std::nullopt;
}

} // namespace

std::optional<png_refusal> png_check_destination(const png_decode_destination &destination,
                                                 std::span<const std::byte> file,
                                                 const png_decode_geometry &geometry) noexcept {
    if (auto refusal = check_stride(destination, geometry)) {
        return refusal;
    }
    if (auto refusal = check_pixels(destination, file, geometry)) {
        return refusal;
    }
    return check_scratch(destination, file, geometry);
}

} // namespace glintfx::image::detail
