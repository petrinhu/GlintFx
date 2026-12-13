// SPDX-License-Identifier: AGPL-3.0-or-later
#include "core/utf16_to_utf8.hpp"

#include <cstdint>

namespace glintfx::core {

namespace {

constexpr char16_t k_high_surrogate_first = 0xD800;
constexpr char16_t k_high_surrogate_last = 0xDBFF;
constexpr char16_t k_low_surrogate_first = 0xDC00;
constexpr char16_t k_low_surrogate_last = 0xDFFF;

[[nodiscard]] bool is_high_surrogate(char16_t unit) noexcept {
    return unit >= k_high_surrogate_first && unit <= k_high_surrogate_last;
}

[[nodiscard]] bool is_low_surrogate(char16_t unit) noexcept {
    return unit >= k_low_surrogate_first && unit <= k_low_surrogate_last;
}

// Joins a high and a low half into the one scalar value they spell (RFC 3629 / UTF-16 rules).
[[nodiscard]] char32_t join_surrogates(char16_t high, char16_t low) noexcept {
    const auto high_bits = static_cast<std::uint32_t>(high - k_high_surrogate_first);
    const auto low_bits = static_cast<std::uint32_t>(low - k_low_surrogate_first);
    return static_cast<char32_t>(0x10000U + (high_bits << 10U) + low_bits);
}

// Appends one scalar value as its 1 to 4 UTF-8 bytes.
void append_scalar_as_utf8(std::string &out, char32_t scalar) {
    if (scalar < 0x80) {
        out.push_back(static_cast<char>(scalar));
    } else if (scalar < 0x800) {
        out.push_back(static_cast<char>(0xC0U | (scalar >> 6U)));
        out.push_back(static_cast<char>(0x80U | (scalar & 0x3FU)));
    } else if (scalar < 0x10000) {
        out.push_back(static_cast<char>(0xE0U | (scalar >> 12U)));
        out.push_back(static_cast<char>(0x80U | ((scalar >> 6U) & 0x3FU)));
        out.push_back(static_cast<char>(0x80U | (scalar & 0x3FU)));
    } else {
        out.push_back(static_cast<char>(0xF0U | (scalar >> 18U)));
        out.push_back(static_cast<char>(0x80U | ((scalar >> 12U) & 0x3FU)));
        out.push_back(static_cast<char>(0x80U | ((scalar >> 6U) & 0x3FU)));
        out.push_back(static_cast<char>(0x80U | (scalar & 0x3FU)));
    }
}

} // namespace

std::optional<std::string> utf8_from_utf16(std::u16string_view text) {
    std::string out;
    out.reserve(text.size());
    for (std::size_t index = 0; index < text.size(); ++index) {
        const char16_t unit = text[index];
        if (is_low_surrogate(unit)) {
            return std::nullopt;
        }
        if (!is_high_surrogate(unit)) {
            append_scalar_as_utf8(out, static_cast<char32_t>(unit));
            continue;
        }
        if (index + 1 >= text.size() || !is_low_surrogate(text[index + 1])) {
            return std::nullopt;
        }
        append_scalar_as_utf8(out, join_surrogates(unit, text[index + 1]));
        ++index;
    }
    return out;
}

} // namespace glintfx::core
