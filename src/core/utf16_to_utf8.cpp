// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "core/utf16_to_utf8.hpp"

#include <cstdint>
#include <memory>
#include <optional>
#include <utility>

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

// Reads the scalar value that starts at index and moves index past it. False on a lone surrogate.
[[nodiscard]] bool next_scalar(std::u16string_view text, std::size_t &index,
                               char32_t &scalar) noexcept {
    const char16_t unit = text[index];
    if (is_low_surrogate(unit)) {
        return false;
    }
    if (!is_high_surrogate(unit)) {
        scalar = static_cast<char32_t>(unit);
        ++index;
        return true;
    }
    if (index + 1 >= text.size() || !is_low_surrogate(text[index + 1])) {
        return false;
    }
    // RFC 3629 / UTF-16: the pair spells 0x10000 + (high - D800) * 0x400 + (low - DC00).
    const auto high_bits = static_cast<std::uint32_t>(unit - k_high_surrogate_first);
    const auto low_bits = static_cast<std::uint32_t>(text[index + 1] - k_low_surrogate_first);
    scalar = static_cast<char32_t>(0x10000U + (high_bits << 10U) + low_bits);
    index += 2;
    return true;
}

// The UTF-8 bytes of one scalar value: 1 to 4.
[[nodiscard]] std::size_t utf8_size(char32_t scalar) noexcept {
    if (scalar < 0x80) {
        return 1;
    }
    if (scalar < 0x800) {
        return 2;
    }
    if (scalar < 0x10000) {
        return 3;
    }
    return 4;
}

// Writes the UTF-8 bytes of one scalar value at out and returns the position after them.
char *encode_scalar(char *out, char32_t scalar) noexcept {
    if (scalar < 0x80) {
        *out++ = static_cast<char>(scalar);
    } else if (scalar < 0x800) {
        *out++ = static_cast<char>(0xC0U | (scalar >> 6U));
        *out++ = static_cast<char>(0x80U | (scalar & 0x3FU));
    } else if (scalar < 0x10000) {
        *out++ = static_cast<char>(0xE0U | (scalar >> 12U));
        *out++ = static_cast<char>(0x80U | ((scalar >> 6U) & 0x3FU));
        *out++ = static_cast<char>(0x80U | (scalar & 0x3FU));
    } else {
        *out++ = static_cast<char>(0xF0U | (scalar >> 18U));
        *out++ = static_cast<char>(0x80U | ((scalar >> 12U) & 0x3FU));
        *out++ = static_cast<char>(0x80U | ((scalar >> 6U) & 0x3FU));
        *out++ = static_cast<char>(0x80U | (scalar & 0x3FU));
    }
    return out;
}

enum class measure : std::uint8_t { ok, lone_surrogate, too_large };

// UTF-8 size of one argument, checked before any memory is reserved.
[[nodiscard]] measure measure_argument(std::u16string_view text, std::size_t &bytes) noexcept {
    bytes = 0;
    std::size_t index = 0;
    char32_t scalar = 0;
    while (index < text.size()) {
        if (!next_scalar(text, index, scalar)) {
            return measure::lone_surrogate;
        }
        if (!detail::add_checked(bytes, utf8_size(scalar))) {
            return measure::too_large;
        }
    }
    return measure::ok;
}

gltfx_rslt<argument_list> refused(gltfx_err_code code) noexcept {
    return gltfx_rslt<argument_list>::err(gltfx_err(code));
}

// First pass: validates every argument and adds up the text, zero bytes included. Returns the
// refusal of the first argument that cannot be sent, or nothing when every argument fits.
std::optional<gltfx_err_code> size_arguments(std::size_t count, utf16_argument_source source,
                                             std::size_t &text_bytes) noexcept {
    text_bytes = 0;
    for (std::size_t index = 0; index < count; ++index) {
        std::size_t bytes = 0;
        switch (measure_argument(source.at(source.context, index), bytes)) {
        case measure::lone_surrogate:
            return gltfx_err_code::invalid_argument;
        case measure::too_large:
            return gltfx_err_code::out_of_memory;
        case measure::ok:
            break;
        }
        // The +1 is the zero byte that closes the argument.
        if (!detail::add_checked(text_bytes, bytes) || !detail::add_checked(text_bytes, 1U)) {
            return gltfx_err_code::out_of_memory;
        }
    }
    return std::nullopt;
}

// Second pass: encodes each argument into the block, then its zero, and points a view at it. False
// only if the first pass was wrong, which cannot happen; the caller then refuses instead of keeping
// a corrupt list.
bool encode_arguments(std::byte *block, std::size_t count, utf16_argument_source source) noexcept {
    auto *const views = reinterpret_cast<std::string_view *>(block);
    char *out = reinterpret_cast<char *>(block + count * sizeof(std::string_view));
    for (std::size_t index = 0; index < count; ++index) {
        const std::u16string_view text = source.at(source.context, index);
        char *const start = out;
        std::size_t cursor = 0;
        char32_t scalar = 0;
        while (cursor < text.size()) {
            if (!next_scalar(text, cursor, scalar)) {
                return false;
            }
            out = encode_scalar(out, scalar);
        }
        *out++ = '\0';
        std::construct_at(views + index, static_cast<const char *>(start),
                          static_cast<std::size_t>(out - start - 1));
    }
    return true;
}

} // namespace

gltfx_rslt<argument_list> argument_list_from_utf16(std::size_t count,
                                                   utf16_argument_source source) noexcept {
    if (count == 0) {
        return gltfx_rslt<argument_list>::ok(argument_list{});
    }
    // Everything is proved before any memory is reserved: the sizes, then the block, then the copy.
    std::size_t text_bytes = 0;
    if (const std::optional<gltfx_err_code> refusal = size_arguments(count, source, text_bytes)) {
        return refused(*refusal);
    }
    std::size_t total = 0;
    if (!detail::block_bytes(count, text_bytes, total)) {
        return refused(gltfx_err_code::out_of_memory);
    }
    std::byte *const block = detail::reserve_block(total);
    if (block == nullptr) {
        return refused(gltfx_err_code::out_of_memory);
    }
    argument_list owned(block, count);
    if (!encode_arguments(block, count, source)) {
        return refused(gltfx_err_code::invalid_argument);
    }
    return gltfx_rslt<argument_list>::ok(std::move(owned));
}

} // namespace glintfx::core
