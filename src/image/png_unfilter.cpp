// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_unfilter.hpp"

namespace glintfx::image::detail {

namespace {

constexpr std::uint8_t k_filter_none = 0;
constexpr std::uint8_t k_filter_sub = 1;
constexpr std::uint8_t k_filter_up = 2;
constexpr std::uint8_t k_filter_average = 3;
constexpr std::uint8_t k_filter_paeth = 4;

std::uint8_t value_of(std::byte byte) noexcept { return std::to_integer<std::uint8_t>(byte); }

std::byte byte_of(unsigned value) noexcept { return std::byte{static_cast<std::uint8_t>(value)}; }

// The byte `distance` back in the same row, zero before the row starts.
std::uint8_t left_of(std::span<const std::byte> row, std::size_t index,
                     std::size_t distance) noexcept {
    return index >= distance ? value_of(row[index - distance]) : std::uint8_t{0};
}

// PNG 3 section 9.4: the predictor closest to a + b - c, ties broken in the order a, b, c.
std::uint8_t paeth_predictor(int left, int up, int upper_left) noexcept {
    const int estimate = left + up - upper_left;
    const int distance_left = estimate > left ? estimate - left : left - estimate;
    const int distance_up = estimate > up ? estimate - up : up - estimate;
    const int distance_upper =
        estimate > upper_left ? estimate - upper_left : upper_left - estimate;
    if (distance_left <= distance_up && distance_left <= distance_upper) {
        return static_cast<std::uint8_t>(left);
    }
    if (distance_up <= distance_upper) {
        return static_cast<std::uint8_t>(up);
    }
    return static_cast<std::uint8_t>(upper_left);
}

void unfilter_sub(std::span<std::byte> row, std::size_t bpp) noexcept {
    for (std::size_t index = 0; index < row.size(); ++index) {
        row[index] = byte_of(value_of(row[index]) + left_of(row, index, bpp));
    }
}

void unfilter_up(std::span<std::byte> row, std::span<const std::byte> prior) noexcept {
    for (std::size_t index = 0; index < row.size(); ++index) {
        row[index] = byte_of(value_of(row[index]) + value_of(prior[index]));
    }
}

void unfilter_average(std::span<std::byte> row, std::span<const std::byte> prior,
                      std::size_t bpp) noexcept {
    for (std::size_t index = 0; index < row.size(); ++index) {
        const unsigned mean = (left_of(row, index, bpp) + value_of(prior[index])) / 2U;
        row[index] = byte_of(value_of(row[index]) + mean);
    }
}

void unfilter_paeth(std::span<std::byte> row, std::span<const std::byte> prior,
                    std::size_t bpp) noexcept {
    for (std::size_t index = 0; index < row.size(); ++index) {
        const int upper_left = index >= bpp ? value_of(prior[index - bpp]) : 0;
        const std::uint8_t predicted =
            paeth_predictor(left_of(row, index, bpp), value_of(prior[index]), upper_left);
        row[index] = byte_of(value_of(row[index]) + predicted);
    }
}

} // namespace

bool png_unfilter_row(std::uint8_t filter, std::size_t bytes_per_pixel, std::span<std::byte> row,
                      std::span<const std::byte> prior) noexcept {
    switch (filter) {
    case k_filter_none:
        return true;
    case k_filter_sub:
        unfilter_sub(row, bytes_per_pixel);
        return true;
    case k_filter_up:
        unfilter_up(row, prior);
        return true;
    case k_filter_average:
        unfilter_average(row, prior, bytes_per_pixel);
        return true;
    case k_filter_paeth:
        unfilter_paeth(row, prior, bytes_per_pixel);
        return true;
    default:
        return false;
    }
}

} // namespace glintfx::image::detail
