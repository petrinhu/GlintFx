// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

#include "compression/adler32.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// adler32_test.cpp - IMG-INFLATE, commit 3 (TODO.md; GODS_LAWS.md GL-20 red first). The Adler-32 of
// RFC 1950 section 2.2: two sums modulo 65521, the empty string is 1, and a sum in pieces equals
// the sum of one pass, including inputs longer than the 5552 bytes that may pass before the sums
// are reduced.

using glintfx::compression::detail::adler32_sums;
using glintfx::compression::detail::adler32_update;
using glintfx::compression::detail::adler32_update_byte;
using glintfx::compression::detail::adler32_value;

namespace {

std::span<const std::byte> as_bytes_of(std::string_view text) {
    return std::as_bytes(std::span<const char>(text.data(), text.size()));
}

std::vector<std::byte> pattern(std::size_t length) {
    std::vector<std::byte> bytes(length);
    for (std::size_t index = 0; index < length; ++index) {
        bytes[index] = static_cast<std::byte>((index * 131U + 17U) & 0xFFU);
    }
    return bytes;
}

} // namespace

// RFC 1950 section 2.2: an empty input leaves A = 1 and B = 0, so the value is 1.
GLINTFX_TEST(adler32_of_the_empty_input_is_one) {
    const adler32_sums sums;
    GLINTFX_CHECK_EQ(adler32_value(sums), std::uint32_t{1});
}

// The standard worked example: "Wikipedia" gives 0x11E60398.
GLINTFX_TEST(adler32_of_wikipedia_is_0x11e60398) {
    adler32_sums sums;
    adler32_update(sums, as_bytes_of("Wikipedia"));
    GLINTFX_CHECK_EQ(adler32_value(sums), std::uint32_t{0x11E60398});
}

// Byte by byte and the span update agree.
GLINTFX_TEST(adler32_byte_update_matches_the_span_update) {
    adler32_sums byte_wise;
    for (const char symbol : std::string_view("Wikipedia")) {
        adler32_update_byte(byte_wise, static_cast<std::uint8_t>(symbol));
    }
    GLINTFX_CHECK_EQ(adler32_value(byte_wise), std::uint32_t{0x11E60398});
}

// Pieces of any size give the same sum as one pass, over more than 5552 bytes.
GLINTFX_TEST(adler32_in_pieces_equals_one_pass_past_the_reduction_bound) {
    const std::vector<std::byte> data = pattern(20000);
    adler32_sums whole;
    adler32_update(whole, data);
    for (const std::size_t piece :
         {std::size_t{1}, std::size_t{999}, std::size_t{5552}, std::size_t{5553}}) {
        adler32_sums pieces;
        for (std::size_t start = 0; start < data.size(); start += piece) {
            const std::size_t count = std::min(piece, data.size() - start);
            adler32_update(pieces, std::span<const std::byte>(data).subspan(start, count));
        }
        GLINTFX_CHECK_EQ(adler32_value(pieces), adler32_value(whole));
    }
}
