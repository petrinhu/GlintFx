// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

// png_chunk_builder.hpp - the test side's PNG builder (IMG-PNG-CHUNKS, decision D-WP1-0165). It
// only SERIALIZES bytes: the test chooses every value and writes it; nothing here reads a value
// back from the library. Its CRC is computed bit by bit with the reflected polynomial 0xEDB88320
// and NO table, so it is an algorithm different from the library's (src/compression/crc32.cpp). It
// never includes compression/crc32.hpp (rule R2 of plano-testes.md). It is anchored to the
// generator of the committed kit by builder_crc_matches_every_kit_chunk
// (png_chunk_builder_test.cpp).

namespace glintfx::test_support {

using png_bytes = std::vector<std::byte>;

// The PNG signature, PNG 3 section 5.2: 89 50 4E 47 0D 0A 1A 0A.
inline png_bytes png_builder_signature() {
    return png_bytes{std::byte{0x89}, std::byte{0x50}, std::byte{0x4E}, std::byte{0x47},
                     std::byte{0x0D}, std::byte{0x0A}, std::byte{0x1A}, std::byte{0x0A}};
}

// CRC-32 of `bytes`, bit by bit, no table (the reflected polynomial 0xEDB88320).
inline std::uint32_t png_builder_crc_bitwise(std::span<const std::byte> bytes) {
    std::uint32_t crc = 0xFFFFFFFFU;
    for (const std::byte byte : bytes) {
        crc ^= static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(byte));
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 1U) != 0U ? (crc >> 1U) ^ 0xEDB88320U : crc >> 1U;
        }
    }
    return ~crc;
}

// Appends a big-endian 32-bit value.
inline void png_builder_put_be32(png_bytes &out, std::uint32_t value) {
    out.push_back(std::byte{static_cast<std::uint8_t>(value >> 24U)});
    out.push_back(std::byte{static_cast<std::uint8_t>(value >> 16U)});
    out.push_back(std::byte{static_cast<std::uint8_t>(value >> 8U)});
    out.push_back(std::byte{static_cast<std::uint8_t>(value)});
}

// Appends one chunk: Length, Type, Data, then the CRC over Type and Data XORed with `crc_xor`
// (0 for a correct checksum, any other value for a damaged one). `length_override`, when set, is
// written as the Length instead of the real data size, for the length refusals.
inline void png_builder_append_chunk(png_bytes &out, std::string_view type,
                                     std::span<const std::byte> data, std::uint32_t crc_xor = 0,
                                     std::uint32_t length_override = 0xFFFFFFFFU) {
    const auto length =
        length_override == 0xFFFFFFFFU ? static_cast<std::uint32_t>(data.size()) : length_override;
    png_builder_put_be32(out, length);
    // The chunk is written in place, one byte at a time, after one reserve for all of it: no range
    // insert and no temporary body, so no copy whose size the optimiser must bound (GCC 14 with
    // -O3 -Werror reported such copies as stringop-overread and array-bounds on the test side).
    const std::size_t body_start = out.size();
    out.reserve(body_start + type.size() + data.size() + 4U);
    for (const char letter : type) {
        out.push_back(std::byte{static_cast<std::uint8_t>(letter)});
    }
    for (const std::byte byte : data) {
        out.push_back(byte);
    }
    const std::span<const std::byte> body(out.data() + body_start, out.size() - body_start);
    png_builder_put_be32(out, png_builder_crc_bitwise(body) ^ crc_xor);
}

// The 13 bytes of an IHDR, PNG 3 section 11.2.1, in the order the file stores them.
inline png_bytes png_builder_ihdr_data(std::uint32_t width, std::uint32_t height,
                                       std::uint8_t depth, std::uint8_t color_type,
                                       std::uint8_t interlace = 0, std::uint8_t compression = 0,
                                       std::uint8_t filter = 0) {
    png_bytes data;
    png_builder_put_be32(data, width);
    png_builder_put_be32(data, height);
    data.push_back(std::byte{depth});
    data.push_back(std::byte{color_type});
    data.push_back(std::byte{compression});
    data.push_back(std::byte{filter});
    data.push_back(std::byte{interlace});
    return data;
}

} // namespace glintfx::test_support
