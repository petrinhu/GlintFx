// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "glintfx/image/png_decode.hpp"

#include <cstdint>
#include <limits>

#include "image/png_decode_core.hpp"
#include "image/png_read_options.hpp"
#include "image/png_read_refusal.hpp"
#include "image/png_scratch.hpp"

// image/png_decode_api.cpp - the public decode of PNG into rgba8 (IMG-PNG, image/png_decode.hpp).
// Every function here is a thin wrapper: the work and the refusals are in image/png_decode_core,
// and each refusal is converted by refusal_to_err, so no exception leaves the library (GL-22).

namespace glintfx::image {
namespace {

gltfx_rslt<gltfx_png_sizes> sizes_refusal(const detail::png_refusal &refusal) noexcept {
    return gltfx_rslt<gltfx_png_sizes>::err(detail::refusal_to_err(refusal));
}

gltfx_png_sizes sizes_of(const detail::png_decode_geometry &geometry) noexcept {
    gltfx_png_sizes sizes{};
    sizes.width = geometry.width;
    sizes.height = geometry.height;
    sizes.min_bytes_per_row = static_cast<std::size_t>(geometry.min_bytes_per_row);
    sizes.min_pixels_bytes = static_cast<std::size_t>(geometry.min_pixels_bytes);
    sizes.min_scratch_bytes =
        static_cast<std::size_t>(detail::png_scratch_bytes(geometry.raw_row_bytes));
    return sizes;
}

detail::png_decode_destination
internal_destination(const gltfx_png_destination &destination) noexcept {
    detail::png_decode_destination internal{};
    internal.output_format = static_cast<std::uint8_t>(destination.output_format);
    internal.pixels = destination.pixels;
    internal.bytes_per_row = destination.bytes_per_row;
    internal.scratch = destination.scratch;
    return internal;
}

gltfx_pixel_format label_of(bool linear_label) noexcept {
    return linear_label ? gltfx_pixel_format::rgba8_linear_straight
                        : gltfx_pixel_format::rgba8_srgb_straight;
}

gltfx_png_decoded decoded_of(const gltfx_png_destination &destination,
                             const detail::png_decode_outcome &outcome) noexcept {
    gltfx_png_decoded decoded{};
    decoded.width = outcome.geometry.width;
    decoded.height = outcome.geometry.height;
    decoded.bytes_per_row = destination.bytes_per_row;
    decoded.output_format = destination.output_format;
    decoded.pixel_format = label_of(outcome.linear_label);
    decoded.zlib_checksum_checked = outcome.checksum_checked;
    return decoded;
}

gltfx_rslt<gltfx_image_view> view_refusal(const char *token) noexcept {
    return gltfx_rslt<gltfx_image_view>::err(detail::refusal_to_err(
        detail::png_refusal{detail::png_refusal_code::invalid_argument, token, 0}));
}

// The known labels of a texture: every rgba8 label, and nothing else (unspecified is refused).
bool known_label(gltfx_pixel_format format) noexcept {
    return format == gltfx_pixel_format::rgba8_srgb_straight ||
           format == gltfx_pixel_format::rgba8_srgb_premultiplied ||
           format == gltfx_pixel_format::rgba8_linear_straight ||
           format == gltfx_pixel_format::rgba8_linear_premultiplied;
}

// True when height * bytes_per_row, counted in size_t, would wrap. The product is never formed.
bool product_wraps(std::uint64_t height, std::uint64_t bytes_per_row) noexcept {
    return bytes_per_row != 0 && height > std::numeric_limits<std::uint64_t>::max() / bytes_per_row;
}

} // namespace

gltfx_rslt<gltfx_png_sizes> gltfx_png_decode_sizes(std::span<const std::byte> file,
                                                   gltfx_png_output_format output_format,
                                                   const gltfx_png_read_options &options) noexcept {
    const auto geometry = detail::png_sizes_of_file(file, static_cast<std::uint8_t>(output_format),
                                                    detail::to_walk_options(options));
    if (!geometry) {
        return sizes_refusal(geometry.error());
    }
    return gltfx_rslt<gltfx_png_sizes>::ok(sizes_of(*geometry));
}

gltfx_rslt<gltfx_png_decoded> gltfx_png_decode(std::span<const std::byte> file,
                                               const gltfx_png_destination &destination,
                                               const gltfx_png_read_options &options) noexcept {
    const detail::png_decode_request request{file, detail::to_walk_options(options),
                                             internal_destination(destination)};
    const auto outcome = detail::png_decode_file(request);
    if (!outcome) {
        return gltfx_rslt<gltfx_png_decoded>::err(detail::refusal_to_err(outcome.error()));
    }
    return gltfx_rslt<gltfx_png_decoded>::ok(decoded_of(destination, *outcome));
}

gltfx_rslt<gltfx_image_view> gltfx_png_texture_view(const gltfx_png_decoded &decoded,
                                                    std::span<const std::byte> pixels) noexcept {
    if (decoded.width == 0) {
        return view_refusal("width");
    }
    if (decoded.height == 0) {
        return view_refusal("height");
    }
    if (decoded.output_format != gltfx_png_output_format::rgba8) {
        return view_refusal("output_format");
    }
    if (!known_label(decoded.pixel_format)) {
        return view_refusal("pixel_format");
    }
    const std::uint64_t row_min = static_cast<std::uint64_t>(decoded.width) * 4;
    if (decoded.bytes_per_row < row_min) {
        return view_refusal("bytes_per_row");
    }
    if (product_wraps(decoded.height, decoded.bytes_per_row)) {
        return view_refusal("pixels");
    }
    const std::size_t needed = static_cast<std::size_t>(decoded.height) * decoded.bytes_per_row;
    if (pixels.size() < needed) {
        return view_refusal("pixels");
    }
    gltfx_image_view view{};
    view.pixels = pixels.first(needed);
    view.width = decoded.width;
    view.height = decoded.height;
    view.bytes_per_row = decoded.bytes_per_row;
    view.pixel_format = decoded.pixel_format;
    return gltfx_rslt<gltfx_image_view>::ok(view);
}

} // namespace glintfx::image
