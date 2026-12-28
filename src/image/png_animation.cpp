// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_animation.hpp"

#include <cstddef>
#include <cstdint>

#include "image/png_be32.hpp"

namespace glintfx::image::detail {
namespace {

constexpr std::size_t k_actl_length = 8;
constexpr std::size_t k_fctl_length = 26;
constexpr std::size_t k_fdat_min_length = 4;
constexpr std::uint8_t k_max_dispose = 2;
constexpr std::uint8_t k_max_blend = 1;

// Offsets inside fcTL (PNG 3 section 11.3.6.2).
constexpr std::size_t k_width_at = 4;
constexpr std::size_t k_height_at = 8;
constexpr std::size_t k_x_at = 12;
constexpr std::size_t k_y_at = 16;
constexpr std::size_t k_dispose_at = 24;
constexpr std::size_t k_blend_at = 25;

bool fctl_operations_ok(std::span<const std::byte> data) noexcept {
    const auto dispose = std::to_integer<std::uint8_t>(data[k_dispose_at]);
    const auto blend = std::to_integer<std::uint8_t>(data[k_blend_at]);
    return dispose <= k_max_dispose && blend <= k_max_blend;
}

// Before the first IDAT the frame is the whole image: sequence 0, IHDR size, offsets 0.
bool first_frame_matches(const png_frame &frame, const png_walk_state &state) noexcept {
    const auto data = frame.data;
    return png_be32(data, 0) == 0 && png_be32(data, k_width_at) == state.header.width &&
           png_be32(data, k_height_at) == state.header.height && png_be32(data, k_x_at) == 0 &&
           png_be32(data, k_y_at) == 0;
}

// After the first IDAT the frame must lie inside IHDR; summed in 64 bits so the sum cannot wrap
// (I-4).
bool frame_inside_image(const png_frame &frame, const png_walk_state &state) noexcept {
    const auto data = frame.data;
    const std::uint64_t right = std::uint64_t{png_be32(data, k_x_at)} + png_be32(data, k_width_at);
    const std::uint64_t bottom =
        std::uint64_t{png_be32(data, k_y_at)} + png_be32(data, k_height_at);
    return right <= state.header.width && bottom <= state.header.height;
}

png_ancillary_result apply_fctl_before_idat(const png_frame &frame,
                                            png_walk_state &state) noexcept {
    if (!state.collected.is_animated || state.fctl_before_idat_seen ||
        !first_frame_matches(frame, state)) {
        return png_ancillary_result::malformed;
    }
    state.fctl_before_idat_seen = true;
    state.collected.static_image_is_first_frame = true;
    return png_ancillary_result::kept;
}

} // namespace

png_ancillary_result png_apply_actl(const png_frame &frame, png_walk_state &state) noexcept {
    if (state.idat_seen || state.collected.is_animated || frame.data.size() != k_actl_length) {
        return png_ancillary_result::malformed;
    }
    const auto frames = png_be32(frame.data, 0);
    if (frames == 0) {
        return png_ancillary_result::malformed;
    }
    state.collected.is_animated = true;
    state.collected.animation_frame_count = frames;
    return png_ancillary_result::kept;
}

png_ancillary_result png_apply_fctl(const png_frame &frame, png_walk_state &state) noexcept {
    if (frame.data.size() != k_fctl_length || !fctl_operations_ok(frame.data)) {
        return png_ancillary_result::malformed;
    }
    if (!state.idat_seen) {
        return apply_fctl_before_idat(frame, state);
    }
    if (!state.collected.is_animated || !frame_inside_image(frame, state)) {
        return png_ancillary_result::malformed;
    }
    return png_ancillary_result::not_read;
}

png_ancillary_result png_apply_fdat(const png_frame &frame, const png_walk_state &state) noexcept {
    if (!state.idat_seen || !state.collected.is_animated || frame.data.size() < k_fdat_min_length) {
        return png_ancillary_result::malformed;
    }
    return png_ancillary_result::not_read;
}

} // namespace glintfx::image::detail
