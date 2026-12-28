// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

#include "image/png_decode_destination.hpp"
#include "image/png_decode_geometry.hpp"
#include "image/png_refusal.hpp"
#include "image/png_walk_options.hpp"

// image/png_decode_core.hpp - the whole of one decode, internal (IMG-PNG, image/png_decode.hpp):
// the chunk walk once, then the output form, the interlace, the memory the image needs, the
// destination, and the row loop, each refusal in the order of the text. The public functions of
// image/png_decode.hpp are thin wrappers over these two entry points.

namespace glintfx::image::detail {

// The output form of rgba8, the only form this version writes (gltfx_png_output_format::rgba8).
inline constexpr std::uint8_t k_form_rgba8 = 1;

// What a successful decode tells its caller, besides the pixels it wrote.
struct png_decode_request {
    std::span<const std::byte> file{};
    png_walk_options walk{};
    png_decode_destination destination{};
};

struct png_decode_outcome {
    png_decode_geometry geometry{};
    bool linear_label = false;
    bool checksum_checked = false;
    std::uint64_t work = 0;
};

// The memory one decode of `file` needs, in rgba8, or the refusal of the file or of the form.
[[nodiscard]] std::expected<png_decode_geometry, png_refusal>
png_sizes_of_file(std::span<const std::byte> file, std::uint8_t output_format,
                  const png_walk_options &options) noexcept;

// Decodes the file into the destination of `request`.
[[nodiscard]] std::expected<png_decode_outcome, png_refusal>
png_decode_file(const png_decode_request &request) noexcept;

} // namespace glintfx::image::detail
