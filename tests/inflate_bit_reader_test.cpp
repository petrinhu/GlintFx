// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdint>
#include <span>

#include "compression/bit_reader.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// inflate_bit_reader_test.cpp - IMG-INFLATE, commit 1 (TODO.md; GODS_LAWS.md GL-20, the red
// first). The bit reader reads each source byte least significant bit first (RFC 1951 section
// 3.1.1), takes a byte from the source only when its bits run out, and reports "need input"
// without consuming anything when the source has no byte now.

namespace {

using glintfx::compression::detail::bit_reader;
using glintfx::compression::detail::k_bit_need_input;
using glintfx::compression::detail::pull_bit;
using glintfx::compression::detail::pull_whole_byte;

// The source of the tests: a fixed input whose unread part is peek(); advance() moves it.
struct span_source {
    std::span<const std::byte> data;
    std::size_t taken = 0;

    [[nodiscard]] std::span<const std::byte> peek() const noexcept { return data.subspan(taken); }
    void advance(std::size_t count) noexcept { taken += count; }
};

} // namespace

// 0xA5 = 1010 0101: read from the least significant bit, the bits are 1,0,1,0,0,1,0,1.
GLINTFX_TEST(bits_come_out_least_significant_first) {
    const std::byte bytes[] = {std::byte{0xA5}};
    span_source source{bytes};
    bit_reader reader;
    const int expected[] = {1, 0, 1, 0, 0, 1, 0, 1};
    for (const int bit : expected) {
        GLINTFX_CHECK_EQ(pull_bit(reader, source), bit);
    }
}

// Empty source: the reader asks for input and does not move the cursor.
GLINTFX_TEST(empty_source_asks_for_input_without_consuming) {
    span_source source{};
    bit_reader reader;
    GLINTFX_CHECK_EQ(pull_bit(reader, source), k_bit_need_input);
    GLINTFX_CHECK_EQ(source.taken, std::size_t{0});
    GLINTFX_CHECK_EQ(reader.bytes_taken, std::uint64_t{0});
}

// Each byte is taken from the source exactly once, advanced once, and counted once.
GLINTFX_TEST(each_source_byte_is_taken_advanced_and_counted_once) {
    const std::byte bytes[] = {std::byte{0x01}, std::byte{0x02}};
    span_source source{bytes};
    bit_reader reader;
    for (int index = 0; index < 16; ++index) {
        static_cast<void>(pull_bit(reader, source));
    }
    GLINTFX_CHECK_EQ(source.taken, std::size_t{2});
    GLINTFX_CHECK_EQ(reader.bytes_taken, std::uint64_t{2});
    GLINTFX_CHECK_EQ(pull_bit(reader, source), k_bit_need_input);
}

// Discarding the rest of a byte (stored blocks align to a byte): the next whole byte is the next
// source byte, not the bits left over.
GLINTFX_TEST(aligned_whole_byte_follows_the_discarded_partial_byte) {
    const std::byte bytes[] = {std::byte{0xFF}, std::byte{0x0F}};
    span_source source{bytes};
    bit_reader reader;
    for (int index = 0; index < 3; ++index) {
        static_cast<void>(pull_bit(reader, source));
    }
    reader.remaining = 0;
    GLINTFX_CHECK_EQ(pull_whole_byte(reader, source), 0x0F);
    GLINTFX_CHECK_EQ(pull_whole_byte(reader, source), k_bit_need_input);
}
