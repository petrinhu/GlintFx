// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_text_keyword.hpp"

#include <cstdint>

namespace glintfx::image::detail {
namespace {

constexpr std::size_t k_max_keyword = 79;
constexpr std::uint8_t k_space = 0x20U;

bool is_printable_latin1(std::uint8_t byte) noexcept {
    return (byte >= 0x20U && byte <= 0x7EU) || byte >= 0xA1U;
}

// A space is refused at either end and right after another space.
bool space_is_allowed(std::size_t index, std::size_t size, std::uint8_t previous) noexcept {
    return index != 0 && index + 1 != size && previous != k_space;
}

} // namespace

bool png_keyword_is_valid(std::span<const std::byte> keyword) noexcept {
    if (keyword.empty() || keyword.size() > k_max_keyword) {
        return false;
    }
    std::uint8_t previous = 0;
    for (std::size_t index = 0; index < keyword.size(); ++index) {
        const auto byte = std::to_integer<std::uint8_t>(keyword[index]);
        if (!is_printable_latin1(byte)) {
            return false;
        }
        if (byte == k_space && !space_is_allowed(index, keyword.size(), previous)) {
            return false;
        }
        previous = byte;
    }
    return true;
}

} // namespace glintfx::image::detail
