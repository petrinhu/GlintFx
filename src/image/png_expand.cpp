// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_expand.hpp"

#include <array>

#include "image/png_sample_mask.hpp"

namespace glintfx::image::detail {

namespace {

constexpr std::uint8_t k_grey = 0;
constexpr std::uint8_t k_truecolour = 2;
constexpr std::uint8_t k_indexed = 3;
constexpr std::uint8_t k_grey_alpha = 4;
constexpr std::uint8_t k_truecolour_alpha = 6;
constexpr std::uint8_t k_opaque = 255;

using pixel = std::array<std::uint8_t, 4>;

// The sample at `index` of a row of `depth` bits: 1, 2, 4, 8 or 16 bits, big-endian when 16.
std::uint16_t sample_at(std::span<const std::byte> row, std::size_t index,
                        std::uint8_t depth) noexcept {
    if (depth == 16) {
        // Unsigned 32-bit operands: the shifts and the mask never see a promoted signed int.
        const auto high = std::to_integer<std::uint32_t>(row[2 * index]);
        const auto low = std::to_integer<std::uint32_t>(row[2 * index + 1]);
        return static_cast<std::uint16_t>((high << 8) | low);
    }
    if (depth == 8) {
        return std::to_integer<std::uint16_t>(row[index]);
    }
    const std::size_t bit = index * depth;
    const auto byte = std::to_integer<std::uint32_t>(row[bit / 8]);
    const unsigned shift = 8U - depth - static_cast<unsigned>(bit % 8);
    return static_cast<std::uint16_t>((byte >> shift) & ((1U << depth) - 1U));
}

// The 8-bit value of a sample: 16 bits by floor(v * 255 / 65535 + 0.5) (PNG 3, section 13.12), 1, 2
// and 4 bits scaled exactly by 255, 85 and 17.
std::uint8_t to_eight_bits(std::uint16_t value, std::uint8_t depth) noexcept {
    if (depth == 16) {
        return static_cast<std::uint8_t>((2U * value * 255U + 65535U) / 131070U);
    }
    if (depth == 8) {
        return static_cast<std::uint8_t>(value);
    }
    const unsigned factor = 255U / ((1U << depth) - 1U);
    return static_cast<std::uint8_t>(value * factor);
}

// The tRNS key component `component` (2 bytes each), with the bits above the depth cleared.
std::uint16_t key_component(std::span<const std::byte> trns, std::size_t component,
                            std::uint8_t depth) noexcept {
    const auto high = std::to_integer<std::uint32_t>(trns[2 * component]);
    const auto low = std::to_integer<std::uint32_t>(trns[2 * component + 1]);
    return static_cast<std::uint16_t>(((high << 8) | low) &
                                      static_cast<std::uint32_t>(png_sample_mask(depth)));
}

// Alpha of a grey or truecolour sample set: 0 when it equals the tRNS key, 255 otherwise.
std::uint8_t key_alpha(const png_expand_source &source, const std::array<std::uint16_t, 3> &raw,
                       std::size_t components) noexcept {
    if (source.trns.size() != 2 * components) {
        return k_opaque;
    }
    for (std::size_t component = 0; component < components; ++component) {
        if (raw[component] != key_component(source.trns, component, source.depth)) {
            return k_opaque;
        }
    }
    return 0;
}

pixel expand_grey(const png_expand_source &source, std::span<const std::byte> row,
                  std::size_t index) noexcept {
    const std::uint16_t raw = sample_at(row, index, source.depth);
    const std::uint8_t grey = to_eight_bits(raw, source.depth);
    const std::uint8_t alpha = key_alpha(source, {raw, 0, 0}, 1);
    return pixel{grey, grey, grey, alpha};
}

pixel expand_truecolour(const png_expand_source &source, std::span<const std::byte> row,
                        std::size_t index) noexcept {
    std::array<std::uint16_t, 3> raw{};
    for (std::size_t channel = 0; channel < 3; ++channel) {
        raw[channel] = sample_at(row, 3 * index + channel, source.depth);
    }
    const std::uint8_t alpha = key_alpha(source, raw, 3);
    return pixel{to_eight_bits(raw[0], source.depth), to_eight_bits(raw[1], source.depth),
                 to_eight_bits(raw[2], source.depth), alpha};
}

pixel expand_grey_alpha(const png_expand_source &source, std::span<const std::byte> row,
                        std::size_t index) noexcept {
    const std::uint8_t grey = to_eight_bits(sample_at(row, 2 * index, source.depth), source.depth);
    const std::uint8_t alpha =
        to_eight_bits(sample_at(row, 2 * index + 1, source.depth), source.depth);
    return pixel{grey, grey, grey, alpha};
}

pixel expand_rgba(const png_expand_source &source, std::span<const std::byte> row,
                  std::size_t index) noexcept {
    pixel out{};
    for (std::size_t channel = 0; channel < 4; ++channel) {
        out[channel] =
            to_eight_bits(sample_at(row, 4 * index + channel, source.depth), source.depth);
    }
    return out;
}

// The palette entry the index names, with its alpha from tRNS (255 past the list of alphas). An
// index at or past the number of entries is refused by returning false.
bool expand_indexed(const png_expand_source &source, std::span<const std::byte> row,
                    std::size_t index, pixel &out) noexcept {
    const std::size_t entries = source.palette.size() / 3;
    const std::size_t entry = sample_at(row, index, source.depth);
    if (entry >= entries) {
        return false;
    }
    const std::size_t at = 3 * entry;
    const std::uint8_t alpha =
        entry < source.trns.size() ? std::to_integer<std::uint8_t>(source.trns[entry]) : k_opaque;
    out = pixel{std::to_integer<std::uint8_t>(source.palette[at]),
                std::to_integer<std::uint8_t>(source.palette[at + 1]),
                std::to_integer<std::uint8_t>(source.palette[at + 2]), alpha};
    return true;
}

bool expand_pixel(const png_expand_source &source, std::span<const std::byte> row,
                  std::size_t index, pixel &out) noexcept {
    switch (source.color_type) {
    case k_grey:
        out = expand_grey(source, row, index);
        return true;
    case k_truecolour:
        out = expand_truecolour(source, row, index);
        return true;
    case k_indexed:
        return expand_indexed(source, row, index, out);
    case k_grey_alpha:
        out = expand_grey_alpha(source, row, index);
        return true;
    case k_truecolour_alpha:
        out = expand_rgba(source, row, index);
        return true;
    default:
        return false;
    }
}

} // namespace

bool png_expand_row(const png_expand_source &source, std::span<const std::byte> row,
                    std::uint32_t width, std::span<std::byte> out) noexcept {
    for (std::size_t index = 0; index < width; ++index) {
        pixel value{};
        if (!expand_pixel(source, row, index, value)) {
            return false;
        }
        for (std::size_t channel = 0; channel < 4; ++channel) {
            out[4 * index + channel] = std::byte{value[channel]};
        }
    }
    return true;
}

} // namespace glintfx::image::detail
