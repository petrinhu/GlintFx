// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstdint>

// image/png_chunk_type.hpp - the four-letter type of a PNG chunk, PNG 3 section 5.4. The case of
// each letter says what a reader must do (section 5.4): the first letter upper case means critical,
// lower case ancillary. This header only classifies; it reads no byte of the file.

namespace glintfx::image::detail {

using png_chunk_type = std::array<std::uint8_t, 4>;

// Every letter of a type must be an ASCII letter (PNG 3 section 5.3).
constexpr bool png_type_is_ascii_letters(const png_chunk_type &type) noexcept {
    for (const std::uint8_t letter : type) {
        const bool upper = letter >= 'A' && letter <= 'Z';
        const bool lower = letter >= 'a' && letter <= 'z';
        if (!upper && !lower) {
            return false;
        }
    }
    return true;
}

// Critical: the first letter is upper case (bit 5 clear).
constexpr bool png_type_is_critical(const png_chunk_type &type) noexcept {
    return (type[0] & 0x20U) == 0U;
}

constexpr bool png_type_equals(const png_chunk_type &type, const char (&name)[5]) noexcept {
    return type[0] == static_cast<std::uint8_t>(name[0]) &&
           type[1] == static_cast<std::uint8_t>(name[1]) &&
           type[2] == static_cast<std::uint8_t>(name[2]) &&
           type[3] == static_cast<std::uint8_t>(name[3]);
}

// The four critical chunks this version knows (PNG 3 section 11.2).
constexpr bool png_type_is_known_critical(const png_chunk_type &type) noexcept {
    return png_type_equals(type, "IHDR") || png_type_equals(type, "PLTE") ||
           png_type_equals(type, "IDAT") || png_type_equals(type, "IEND");
}

} // namespace glintfx::image::detail
