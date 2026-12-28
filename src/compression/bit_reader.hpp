// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "compression/byte_source.hpp"

// bit_reader.hpp - the bit reader of the inflate (IMG-INFLATE, RFC 1951 section 3.1.1).
//
// Bits are read from each source byte least significant bit first. A byte is taken from the
// source only when the bits of the current one run out, and it is advanced at that moment, so
// the reader never holds a byte the source has not already released. When the source has no
// byte now, the reader answers k_bit_need_input and consumes nothing, which is what makes every
// step of the inflate resumable at any bit (D-W8-1883: bytes after the end of the stream are not
// read).

namespace glintfx::compression::detail {

inline constexpr int k_bit_need_input = -1;

struct bit_reader {
    std::uint8_t current = 0;      // the byte whose bits are being read
    std::uint8_t remaining = 0;    // bits of `current` not read yet
    std::uint64_t bytes_taken = 0; // work counter (D-WP1-0061): bytes taken from the source
};

// Moves the next source byte into the reader. False when the source has none now.
template <inflate_byte_source Source>
[[nodiscard]] bool take_source_byte(bit_reader &reader, Source &source) noexcept {
    const std::span<const std::byte> chunk = source.peek();
    if (chunk.empty()) {
        return false;
    }
    reader.current = std::to_integer<std::uint8_t>(chunk.front());
    reader.remaining = 8;
    ++reader.bytes_taken;
    source.advance(1);
    return true;
}

// The next bit (0 or 1), or k_bit_need_input when a new byte is needed and the source has none.
template <inflate_byte_source Source>
[[nodiscard]] int pull_bit(bit_reader &reader, Source &source) noexcept {
    if (reader.remaining == 0 && !take_source_byte(reader, source)) {
        return k_bit_need_input;
    }
    const int bit = reader.current & 1;
    reader.current = static_cast<std::uint8_t>(reader.current >> 1);
    --reader.remaining;
    return bit;
}

// The next whole source byte, for stored blocks. The caller must have discarded the bits of the
// current byte first (remaining == 0); the byte is then read as is, with no bit juggling.
template <inflate_byte_source Source>
[[nodiscard]] int pull_whole_byte(bit_reader &reader, Source &source) noexcept {
    const std::span<const std::byte> chunk = source.peek();
    if (chunk.empty()) {
        return k_bit_need_input;
    }
    const int value = std::to_integer<int>(chunk.front());
    ++reader.bytes_taken;
    source.advance(1);
    return value;
}

} // namespace glintfx::compression::detail
