// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "image/png_text_chunks.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

#include "glintfx/image/png_text.hpp"
#include "image/png_text_keyword.hpp"

namespace glintfx::image::detail {
namespace {

// tEXt encoding 1, zTXt 2, uncompressed iTXt 3, compressed iTXt 4 (image/png_text.hpp).
constexpr gltfx_png_text_encoding k_text_encoding = gltfx_png_text_encoding::latin1;
constexpr gltfx_png_text_encoding k_ztxt_encoding = gltfx_png_text_encoding::latin1_compressed;
constexpr gltfx_png_text_encoding k_itxt_encoding = gltfx_png_text_encoding::utf8;
constexpr gltfx_png_text_encoding k_itxt_compressed_encoding =
    gltfx_png_text_encoding::utf8_compressed;

std::string_view as_text(std::span<const std::byte> bytes) noexcept {
    return std::string_view(reinterpret_cast<const char *>(bytes.data()), bytes.size());
}

std::optional<std::size_t> find_zero(std::span<const std::byte> data, std::size_t from) noexcept {
    for (std::size_t index = from; index < data.size(); ++index) {
        if (data[index] == std::byte{0}) {
            return index;
        }
    }
    return std::nullopt;
}

// The keyword at the start of the data, and the index of the zero after it, when the keyword is
// valid.
std::optional<std::size_t> keyword_end(std::span<const std::byte> data) noexcept {
    const auto zero = find_zero(data, 0);
    if (!zero || !png_keyword_is_valid(data.first(*zero))) {
        return std::nullopt;
    }
    return zero;
}

bool parse_text(std::span<const std::byte> data, png_text_item &item) noexcept {
    const auto zero = keyword_end(data);
    if (!zero) {
        return false;
    }
    item.encoding = k_text_encoding;
    item.keyword = as_text(data.first(*zero));
    item.text = data.subspan(*zero + 1);
    return true;
}

bool parse_ztxt(std::span<const std::byte> data, png_text_item &item) noexcept {
    const auto zero = keyword_end(data);
    if (!zero || *zero + 1 >= data.size() || std::to_integer<std::uint8_t>(data[*zero + 1]) != 0) {
        return false;
    }
    item.encoding = k_ztxt_encoding;
    item.keyword = as_text(data.first(*zero));
    item.text = data.subspan(*zero + 2);
    return true;
}

// iTXt: keyword, zero, compression flag (0 or 1), method (0), language tag, zero, translated
// keyword, zero, then the text as stored.
bool parse_itxt_fields(std::span<const std::byte> data, std::size_t zero,
                       png_text_item &item) noexcept {
    const auto language_end = find_zero(data, zero + 3);
    if (!language_end) {
        return false;
    }
    const auto translated_end = find_zero(data, *language_end + 1);
    if (!translated_end) {
        return false;
    }
    item.language_tag = as_text(data.subspan(zero + 3, *language_end - (zero + 3)));
    item.translated_keyword =
        as_text(data.subspan(*language_end + 1, *translated_end - (*language_end + 1)));
    item.text = data.subspan(*translated_end + 1);
    return true;
}

bool parse_itxt(std::span<const std::byte> data, png_text_item &item) noexcept {
    const auto zero = keyword_end(data);
    if (!zero || *zero + 2 >= data.size()) {
        return false;
    }
    const auto flag = std::to_integer<std::uint8_t>(data[*zero + 1]);
    const auto method = std::to_integer<std::uint8_t>(data[*zero + 2]);
    if (flag > 1U || method != 0) {
        return false;
    }
    item.encoding = flag == 0 ? k_itxt_encoding : k_itxt_compressed_encoding;
    item.keyword = as_text(data.first(*zero));
    return parse_itxt_fields(data, *zero, item);
}

// A kept text chunk goes to the caller's span while it has room; the count always goes up.
void keep_text(png_walk_state &state, const png_text_item &item) noexcept {
    if (state.text_count < state.text_out.size()) {
        state.text_out[state.text_count] = item;
    }
    ++state.text_count;
}

} // namespace

bool png_is_text_chunk(const png_chunk_type &type) noexcept {
    return png_type_equals(type, "tEXt") || png_type_equals(type, "zTXt") ||
           png_type_equals(type, "iTXt");
}

png_ancillary_result png_apply_text(const png_frame &frame, png_walk_state &state) noexcept {
    png_text_item item{};
    item.chunk_offset = frame.offset;
    bool parsed = false;
    if (png_type_equals(frame.type, "tEXt")) {
        parsed = parse_text(frame.data, item);
    } else if (png_type_equals(frame.type, "zTXt")) {
        parsed = parse_ztxt(frame.data, item);
    } else {
        parsed = parse_itxt(frame.data, item);
    }
    if (!parsed) {
        return png_ancillary_result::malformed;
    }
    keep_text(state, item);
    return png_ancillary_result::kept;
}

} // namespace glintfx::image::detail
