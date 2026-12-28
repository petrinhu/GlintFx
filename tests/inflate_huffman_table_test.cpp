// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "compression/huffman_decode.hpp"
#include "compression/huffman_table.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// inflate_huffman_table_test.cpp - IMG-INFLATE, commit 1 (TODO.md; GODS_LAWS.md GL-20, the red
// first). Canonical Huffman codes of RFC 1951 section 3.2.2: the table is built from code
// lengths alone, the fit of a set is classified (complete, empty, the single 1-bit code,
// incomplete, oversubscribed), and a code is read bit by bit, most significant bit first.

namespace {

using glintfx::compression::detail::build_huffman_table;
using glintfx::compression::detail::decode_flow;
using glintfx::compression::detail::feed_huffman_bit;
using glintfx::compression::detail::huffman_cursor;
using glintfx::compression::detail::huffman_table;
using glintfx::compression::detail::table_fit;

// Decodes `bits` (a string of '0'/'1' in code order) and returns the symbol, or -1.
int decode_string(const huffman_table &table, const char *bits) {
    huffman_cursor cursor;
    std::uint16_t symbol = 0;
    for (const char *cell = bits; *cell != '\0'; ++cell) {
        const decode_flow flow = feed_huffman_bit(cursor, table, *cell - '0', symbol);
        if (flow == decode_flow::symbol) {
            return symbol;
        }
    }
    return -1;
}

} // namespace

// RFC 1951 3.2.2 example: A..H = (3,3,3,3,3,2,4,4) gives A=010 B=011 C=100 D=101 E=110 F=00 G=1110
// H=1111. The 8 symbols are 0..7.
GLINTFX_TEST(rfc_example_lengths_build_a_complete_table) {
    const std::uint8_t lengths[] = {3, 3, 3, 3, 3, 2, 4, 4};
    huffman_table table;
    GLINTFX_CHECK(build_huffman_table(table, lengths) == table_fit::complete);
    GLINTFX_CHECK_EQ(table.counts[2], std::uint16_t{1});
    GLINTFX_CHECK_EQ(table.counts[3], std::uint16_t{5});
    GLINTFX_CHECK_EQ(table.counts[4], std::uint16_t{2});
}

GLINTFX_TEST(rfc_example_codes_decode_to_their_symbols) {
    const std::uint8_t lengths[] = {3, 3, 3, 3, 3, 2, 4, 4};
    huffman_table table;
    static_cast<void>(build_huffman_table(table, lengths));
    GLINTFX_CHECK_EQ(decode_string(table, "010"), 0);
    GLINTFX_CHECK_EQ(decode_string(table, "011"), 1);
    GLINTFX_CHECK_EQ(decode_string(table, "100"), 2);
    GLINTFX_CHECK_EQ(decode_string(table, "101"), 3);
    GLINTFX_CHECK_EQ(decode_string(table, "110"), 4);
    GLINTFX_CHECK_EQ(decode_string(table, "00"), 5);
    GLINTFX_CHECK_EQ(decode_string(table, "1110"), 6);
    GLINTFX_CHECK_EQ(decode_string(table, "1111"), 7);
}

// Oversubscribed: three codes of length 1 cannot exist (Kraft sum above 1).
GLINTFX_TEST(three_one_bit_codes_are_oversubscribed) {
    const std::uint8_t lengths[] = {1, 1, 1};
    huffman_table table;
    GLINTFX_CHECK(build_huffman_table(table, lengths) == table_fit::oversubscribed);
}

// Incomplete: three codes of length 2 leave a quarter of the code space unused.
GLINTFX_TEST(three_two_bit_codes_are_incomplete) {
    const std::uint8_t lengths[] = {2, 2, 2};
    huffman_table table;
    GLINTFX_CHECK(build_huffman_table(table, lengths) == table_fit::incomplete);
}

GLINTFX_TEST(all_zero_lengths_are_empty) {
    const std::uint8_t lengths[] = {0, 0, 0};
    huffman_table table;
    GLINTFX_CHECK(build_huffman_table(table, lengths) == table_fit::empty);
}

// Exactly one code, of length 1: the only incomplete set a stream may use (RFC 1951 3.2.7 and the
// zlib rule that accepts it).
GLINTFX_TEST(one_code_of_one_bit_is_the_single_bit_fit) {
    const std::uint8_t lengths[] = {1, 0, 0};
    huffman_table table;
    GLINTFX_CHECK(build_huffman_table(table, lengths) == table_fit::single_bit_code);
}

GLINTFX_TEST(two_one_bit_codes_are_complete) {
    const std::uint8_t lengths[] = {1, 1};
    huffman_table table;
    GLINTFX_CHECK(build_huffman_table(table, lengths) == table_fit::complete);
}

// A single 1-bit code: bit 0 is its symbol; bit 1 walks past length 15 with no symbol, which is
// the undefined flow (the caller turns it into a refusal).
GLINTFX_TEST(bit_with_no_code_walks_to_undefined_after_fifteen_bits) {
    const std::uint8_t lengths[] = {1, 0, 0};
    huffman_table table;
    static_cast<void>(build_huffman_table(table, lengths));
    huffman_cursor cursor;
    std::uint16_t symbol = 0;
    GLINTFX_CHECK(feed_huffman_bit(cursor, table, 1, symbol) == decode_flow::more);
    for (int index = 1; index < 14; ++index) {
        GLINTFX_CHECK(feed_huffman_bit(cursor, table, 1, symbol) == decode_flow::more);
    }
    GLINTFX_CHECK(feed_huffman_bit(cursor, table, 1, symbol) == decode_flow::undefined);
}

namespace {

bool table_is_untouched(const huffman_table &table) {
    for (const std::uint16_t count : table.counts) {
        if (count != 0) {
            return false;
        }
    }
    for (const std::uint16_t symbol : table.symbols) {
        if (symbol != 0) {
            return false;
        }
    }
    return true;
}

} // namespace

// Hostile input: a code length is a byte, so 16..255 is possible in a span the caller did not
// bound. The counts array has 16 slots, so a length above 15 must be refused BEFORE any counting
// or placing writes, and the table must stay untouched.
GLINTFX_TEST(length_sixteen_is_refused_without_touching_the_table) {
    const std::uint8_t lengths[] = {1, 16, 1};
    huffman_table table;
    GLINTFX_CHECK(build_huffman_table(table, lengths) == table_fit::invalid_length);
    GLINTFX_CHECK(table_is_untouched(table));
}

GLINTFX_TEST(length_two_hundred_fifty_five_is_refused_without_touching_the_table) {
    const std::uint8_t lengths[] = {255};
    huffman_table table;
    GLINTFX_CHECK(build_huffman_table(table, lengths) == table_fit::invalid_length);
    GLINTFX_CHECK(table_is_untouched(table));
}
