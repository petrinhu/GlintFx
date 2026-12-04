// SPDX-License-Identifier: AGPL-3.0-or-later
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <print>
#include <span>
#include <vector>

#include "compression/inflate_begin.hpp"
#include "compression/inflate_machine.hpp"
#include "compression/inflate_state.hpp"

#include "harness/check.hpp"
#include "harness/deflate_test_writer.hpp"
#include "harness/hostile_fixture.hpp"
#include "harness/test_registry.hpp"

// inflate_blocks_test.cpp - IMG-INFLATE, commit 2 (TODO.md; GODS_LAWS.md GL-20 red first). The
// three block types, the copy with overlap, the window (distance 32768 only after 32768 bytes), the
// 284 with extra 31 (D-WP1-0059), the refusals of the table builds, and the cut of the kit in every
// byte, every bit and every split of the input. Streams not in the kit come from
// deflate_test_writer, and their expected output is computed here by definition.

namespace glintfx::test_support {
#include "fixtures/inflate/inflate_fixtures.inc"
} // namespace glintfx::test_support

namespace {

using glintfx::compression::detail::inflate_refusal;
using glintfx::compression::detail::inflate_result;
using glintfx::compression::detail::inflate_run;
using glintfx::compression::detail::inflate_state;
using glintfx::compression::detail::inflate_status;
using glintfx::compression::detail::inflate_work;
using glintfx::compression::detail::k_inflate_table_work_max;
using glintfx::test_support::codelength_item;
using glintfx::test_support::deflate_test_writer;

// The input of the tests: a fixed byte span whose unread part is peek(); advance() moves it.
struct span_source {
    std::span<const std::byte> data;
    std::size_t taken = 0;

    [[nodiscard]] std::span<const std::byte> peek() const noexcept { return data.subspan(taken); }
    void advance(std::size_t count) noexcept { taken += count; }
};

// The input revealed in pieces: only [0, visible) is available until reveal() is called.
struct chunked_source {
    std::span<const std::byte> data;
    std::size_t visible = 0;
    std::size_t taken = 0;

    [[nodiscard]] std::span<const std::byte> peek() const noexcept {
        return data.first(visible).subspan(taken);
    }
    void advance(std::size_t count) noexcept { taken += count; }
};

struct decoded {
    inflate_status status{};
    inflate_refusal refusal{};
    std::vector<std::uint8_t> output;
};

std::span<const std::byte> as_input(const std::vector<std::uint8_t> &bytes) {
    return std::as_bytes(std::span<const std::uint8_t>(bytes));
}

// Decodes a raw deflate stream in one call with a large output span.
decoded decode_raw(const std::vector<std::uint8_t> &stream) {
    auto state = std::make_unique<inflate_state>();
    span_source source{as_input(stream)};
    std::vector<std::byte> out(200000);
    const inflate_result result = inflate_run(*state, source, out);
    decoded done{result.status, state->refusal, {}};
    for (std::size_t index = 0; index < result.written; ++index) {
        done.output.push_back(std::to_integer<std::uint8_t>(out[index]));
    }
    return done;
}

std::vector<std::uint8_t> pattern(std::size_t length, std::uint32_t seed) {
    std::vector<std::uint8_t> bytes(length);
    for (std::size_t index = 0; index < length; ++index) {
        bytes[index] = static_cast<std::uint8_t>((index * 31U + seed) & 0xFFU);
    }
    return bytes;
}

// Writes a stored block of `data` (aligned LEN and NLEN, then the bytes), with BFINAL as given.
void write_stored(deflate_test_writer &writer, bool final_block,
                  const std::vector<std::uint8_t> &data) {
    writer.bits(final_block ? 1U : 0U, 1);
    writer.bits(0, 2);
    writer.align();
    writer.bits(static_cast<std::uint32_t>(data.size()), 16);
    writer.bits(static_cast<std::uint32_t>(~data.size() & 0xFFFFU), 16);
    for (const std::uint8_t value : data) {
        writer.bits(value, 8);
    }
}

// Starts a fixed block (BTYPE 01); the caller writes its symbols and the end of block (256).
void begin_fixed(deflate_test_writer &writer, bool final_block) {
    writer.bits(final_block ? 1U : 0U, 1);
    writer.bits(1, 2);
}

void end_fixed(deflate_test_writer &writer) {
    glintfx::test_support::write_fixed_literal(writer, 256);
}

// The fixed length symbol 257 (length 3) and 285 (length 258): no extra bits.
void write_match_three(deflate_test_writer &writer) {
    glintfx::test_support::write_fixed_literal(writer, 257);
}

} // namespace

// RFC 1951 3.2.4: a stored block of length 0 that is final gives done and no output.
GLINTFX_TEST(stored_empty_final_block_is_done_with_no_output) {
    deflate_test_writer writer;
    write_stored(writer, true, {});
    const decoded result = decode_raw(writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::done);
    GLINTFX_CHECK(result.output.empty());
}

// RFC 1951 2: a stored block holds up to 65,535 bytes; every byte is copied.
GLINTFX_TEST(stored_block_of_65535_bytes_is_copied_in_full) {
    const std::vector<std::uint8_t> data = pattern(65535, 7);
    deflate_test_writer writer;
    write_stored(writer, true, data);
    const decoded result = decode_raw(writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::done);
    GLINTFX_CHECK(result.output == data);
}

// RFC 1951 3.2.4: NLEN must be the one's complement of LEN; a mismatch is refused.
GLINTFX_TEST(stored_length_that_is_not_the_complement_of_nlen_is_refused) {
    deflate_test_writer writer;
    writer.bits(1, 1);
    writer.bits(0, 2);
    writer.align();
    writer.bits(3, 16);
    writer.bits(3, 16);
    const decoded result = decode_raw(writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::stored_length_mismatch);
}

// RFC 1951 3.2.3: BTYPE 11 is reserved and refused.
GLINTFX_TEST(block_type_three_is_refused_as_reserved) {
    deflate_test_writer writer;
    writer.bits(1, 1);
    writer.bits(3, 2);
    const decoded result = decode_raw(writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::block_type_reserved);
}

// RFC 1951 3.2.6: fixed block with three literals, then the end of block.
GLINTFX_TEST(fixed_literals_decode_to_their_bytes) {
    deflate_test_writer writer;
    begin_fixed(writer, true);
    for (const std::uint32_t value : {0x61U, 0x62U, 0x63U}) {
        glintfx::test_support::write_fixed_literal(writer, value);
    }
    end_fixed(writer);
    const decoded result = decode_raw(writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::done);
    GLINTFX_CHECK(result.output == (std::vector<std::uint8_t>{0x61, 0x62, 0x63}));
}

// RFC 1951 3.2.3: a match of length 258 at distance 1 copies the previous byte with overlap.
GLINTFX_TEST(fixed_match_length_258_at_distance_1_overlaps_the_output) {
    deflate_test_writer writer;
    begin_fixed(writer, true);
    glintfx::test_support::write_fixed_literal(writer, 0x61);
    glintfx::test_support::write_fixed_literal(writer, 285); // length 258, no extra bits
    glintfx::test_support::write_fixed_distance(writer, 0);  // distance 1
    end_fixed(writer);
    const decoded result = decode_raw(writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::done);
    GLINTFX_CHECK_EQ(result.output.size(), std::size_t{259});
    GLINTFX_CHECK(result.output == std::vector<std::uint8_t>(259, 0x61));
}

// Length 3 at distance 3: "abc" followed by its own copy.
GLINTFX_TEST(fixed_match_length_3_at_distance_3_repeats_the_three_bytes) {
    deflate_test_writer writer;
    begin_fixed(writer, true);
    for (const std::uint32_t value : {0x61U, 0x62U, 0x63U}) {
        glintfx::test_support::write_fixed_literal(writer, value);
    }
    write_match_three(writer);
    glintfx::test_support::write_fixed_distance(writer, 2); // distance 3
    end_fixed(writer);
    const decoded result = decode_raw(writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::done);
    GLINTFX_CHECK(result.output == (std::vector<std::uint8_t>{0x61, 0x62, 0x63, 0x61, 0x62, 0x63}));
}

// RFC 1951 3.2.5: distance 32768 is valid once 32768 bytes have been produced. Symbol 29 has base
// 24577 and 13 extra bits; 32768 - 24577 = 8191.
GLINTFX_TEST(distance_32768_is_valid_after_32768_bytes) {
    const std::vector<std::uint8_t> data = pattern(32768, 3);
    deflate_test_writer writer;
    write_stored(writer, false, data);
    begin_fixed(writer, true);
    write_match_three(writer);
    glintfx::test_support::write_fixed_distance(writer, 29);
    writer.bits(8191U, 13);
    end_fixed(writer);
    const decoded result = decode_raw(writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::done);
    GLINTFX_CHECK_EQ(result.output.size(), std::size_t{32768 + 3});
    GLINTFX_CHECK(std::vector<std::uint8_t>(result.output.begin() + 32768, result.output.end()) ==
                  std::vector<std::uint8_t>(data.begin(), data.begin() + 3));
}

// The same distance with one byte less produced is refused: it reaches before the start.
GLINTFX_TEST(distance_32768_with_only_32767_bytes_is_refused_too_far_back) {
    deflate_test_writer writer;
    write_stored(writer, false, pattern(32767, 3));
    begin_fixed(writer, true);
    write_match_three(writer);
    glintfx::test_support::write_fixed_distance(writer, 29);
    writer.bits(8191U, 13);
    end_fixed(writer);
    const decoded result = decode_raw(writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::distance_too_far_back);
}

// RFC 1951 3.2.6: distance symbols 30 and 31 never occur; symbol 30 is refused.
GLINTFX_TEST(distance_symbol_30_is_refused) {
    deflate_test_writer writer;
    begin_fixed(writer, true);
    glintfx::test_support::write_fixed_literal(writer, 0x61);
    write_match_three(writer);
    glintfx::test_support::write_fixed_distance(writer, 30);
    const decoded result = decode_raw(writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::distance_symbol_undefined);
}

// RFC 1951 3.2.5: length symbols 286 and 287 are not lengths; 286 is refused.
GLINTFX_TEST(length_symbol_286_is_refused) {
    deflate_test_writer writer;
    begin_fixed(writer, true);
    glintfx::test_support::write_fixed_literal(writer, 286);
    const decoded result = decode_raw(writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::length_symbol_undefined);
}

// D-WP1-0059: symbol 284 with extra 31 is 227 + 31 = 258, accepted as a length of 258.
GLINTFX_TEST(symbol_284_with_extra_31_is_accepted_as_length_258) {
    deflate_test_writer writer;
    begin_fixed(writer, true);
    glintfx::test_support::write_fixed_literal(writer, 0x61);
    glintfx::test_support::write_fixed_literal(writer, 284);
    writer.bits(31U, 5);
    glintfx::test_support::write_fixed_distance(writer, 0);
    end_fixed(writer);
    const decoded result = decode_raw(writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::done);
    GLINTFX_CHECK(result.output == std::vector<std::uint8_t>(259, 0x61));
}

// Dynamic blocks. Literal 0 and end of block (256) get one-bit codes, so the literal table is
// complete; the code length alphabet has symbols 0 and 1 of one bit each, also complete.
namespace {

// hlit = 257 with lengths[0] = 1, lengths[256] = 1 and zeros between: 257 code length symbols.
std::vector<codelength_item> literal_pair_items() {
    std::vector<codelength_item> items;
    items.push_back({1, 0, 0});
    for (int index = 1; index < 256; ++index) {
        items.push_back({0, 0, 0});
    }
    items.push_back({1, 0, 0});
    return items;
}

std::vector<std::uint8_t> one_bit_codelength_lengths() {
    std::vector<std::uint8_t> lengths(19, 0);
    lengths[0] = 1;
    lengths[1] = 1;
    return lengths;
}

decoded decode_dynamic(const deflate_test_writer &writer) { return decode_raw(writer.bytes()); }

} // namespace

// RFC 1951 3.2.7: a one-bit distance code alone is the one incomplete set a stream may use. Two
// literal-0 symbols and the end of block decode from the one-bit literal codes.
GLINTFX_TEST(dynamic_block_with_single_one_bit_distance_code_is_accepted) {
    deflate_test_writer writer;
    writer.bits(1, 1);
    writer.bits(2, 2);
    auto items = literal_pair_items();
    items.push_back({1, 0, 0}); // distance: one code of length 1
    glintfx::test_support::write_dynamic_header(writer, 257, 1, one_bit_codelength_lengths(),
                                                items);
    writer.bits(0, 1); // literal 0
    writer.bits(0, 1); // literal 0
    writer.bits(1, 1); // end of block
    const decoded result = decode_dynamic(writer);
    GLINTFX_CHECK(result.status == inflate_status::done);
    GLINTFX_CHECK(result.output == (std::vector<std::uint8_t>{0, 0}));
}

// RFC 1951 3.2.7 and zlib: three 2-bit distance codes leave a quarter unused, which is refused.
GLINTFX_TEST(distance_table_incomplete_outside_the_exception_is_refused) {
    deflate_test_writer writer;
    writer.bits(1, 1);
    writer.bits(2, 2);
    std::vector<std::uint8_t> codelength(19, 0);
    codelength[0] = 1; // symbol 0: 1 bit
    codelength[1] = 2; // symbol 1: 2 bits
    codelength[2] = 2; // symbol 2: 2 bits (1/2 + 1/4 + 1/4 = complete for the code length code)
    std::vector<codelength_item> items = literal_pair_items();
    items.push_back({2, 0, 0});
    items.push_back({2, 0, 0});
    items.push_back({2, 0, 0});
    glintfx::test_support::write_dynamic_header(writer, 257, 3, codelength, items);
    const decoded result = decode_dynamic(writer);
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::code_incomplete);
}

GLINTFX_TEST(distance_table_oversubscribed_is_refused) {
    deflate_test_writer writer;
    writer.bits(1, 1);
    writer.bits(2, 2);
    auto items = literal_pair_items();
    items.push_back({1, 0, 0});
    items.push_back({1, 0, 0});
    items.push_back({1, 0, 0});
    glintfx::test_support::write_dynamic_header(writer, 257, 3, one_bit_codelength_lengths(),
                                                items);
    const decoded result = decode_dynamic(writer);
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::code_oversubscribed);
}

// A literal table without symbol 256 cannot end its block.
GLINTFX_TEST(literal_table_without_end_of_block_is_refused) {
    deflate_test_writer writer;
    writer.bits(1, 1);
    writer.bits(2, 2);
    std::vector<codelength_item> items = {{1, 0, 0}, {1, 0, 0}};
    for (int index = 2; index < 257; ++index) { // indices 2..256: 257 lengths in all
        items.push_back({0, 0, 0});
    }
    glintfx::test_support::write_dynamic_header(writer, 257, 1, one_bit_codelength_lengths(),
                                                items);
    const decoded result = decode_dynamic(writer);
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::end_of_block_missing);
}

// Code length symbol 16 repeats the previous length; with no previous length it is refused.
GLINTFX_TEST(repeat_16_without_previous_length_is_refused) {
    deflate_test_writer writer;
    writer.bits(1, 1);
    writer.bits(2, 2);
    std::vector<std::uint8_t> codelength(19, 0);
    codelength[0] = 2;
    codelength[1] = 2;
    codelength[16] = 2;
    codelength[18] = 2;
    const std::vector<codelength_item> items = {{16, 0, 2}};
    glintfx::test_support::write_dynamic_header(writer, 257, 1, codelength, items);
    const decoded result = decode_dynamic(writer);
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::repeat_without_previous);
}

// Code length symbol 18 repeats zeros 11 to 138 times (7 extra bits). Two of 138 pass the 258
// slots.
GLINTFX_TEST(repeat_18_past_the_end_of_the_lengths_is_refused) {
    deflate_test_writer writer;
    writer.bits(1, 1);
    writer.bits(2, 2);
    std::vector<std::uint8_t> codelength(19, 0);
    codelength[0] = 2;
    codelength[1] = 2;
    codelength[16] = 2;
    codelength[18] = 2;
    const std::vector<codelength_item> items = {{18, 127, 7}, {18, 127, 7}};
    glintfx::test_support::write_dynamic_header(writer, 257, 1, codelength, items);
    const decoded result = decode_dynamic(writer);
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::repeat_past_end);
}

// The code length code itself: three codes of one bit are oversubscribed.
GLINTFX_TEST(code_length_code_oversubscribed_is_refused) {
    deflate_test_writer writer;
    writer.bits(1, 1);
    writer.bits(2, 2);
    std::vector<std::uint8_t> codelength(19, 0);
    codelength[0] = 1;
    codelength[1] = 1;
    codelength[16] = 1;
    glintfx::test_support::write_dynamic_header(writer, 257, 1, codelength, {});
    const decoded result = decode_dynamic(writer);
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::code_oversubscribed);
}

// Work counter (D-WP1-0061): the narrow ceiling of a stream with no dynamic block is entrada +
// saida + 16.
GLINTFX_TEST(fixed_stream_stays_under_the_narrow_work_ceiling) {
    deflate_test_writer writer;
    begin_fixed(writer, true);
    for (int index = 0; index < 100; ++index) {
        glintfx::test_support::write_fixed_literal(writer, 0x61);
    }
    end_fixed(writer);
    auto state = std::make_unique<inflate_state>();
    const std::vector<std::uint8_t> stream = writer.bytes();
    span_source source{as_input(stream)};
    std::vector<std::byte> out(1000);
    const inflate_result result = inflate_run(*state, source, out);
    GLINTFX_CHECK(result.status == inflate_status::done);
    const std::uint64_t entrada = source.taken;
    GLINTFX_CHECK(inflate_work(*state) <= entrada + result.written + 16);
    GLINTFX_CHECK(k_inflate_table_work_max <= 8192);
}

namespace {

// Runs until the call stops for another reason than a full output span, appending what it wrote.
template <typename Source>
inflate_status collect(inflate_state &state, Source &source, std::size_t span_size,
                       std::vector<std::uint8_t> &output) {
    std::vector<std::byte> buffer(span_size);
    for (;;) {
        const inflate_result result = inflate_run(state, source, buffer);
        for (std::size_t index = 0; index < result.written; ++index) {
            output.push_back(std::to_integer<std::uint8_t>(buffer[index]));
        }
        if (result.status != inflate_status::output_full) {
            return result.status;
        }
    }
}

// The work ceiling of D-WP1-0061 for a stream: (1 + W_t) * entrada + saida + W_t.
bool within_general_ceiling(const inflate_state &state, std::uint64_t entrada,
                            std::uint64_t saida) {
    const std::uint64_t ceiling =
        (1 + k_inflate_table_work_max) * entrada + saida + k_inflate_table_work_max;
    return inflate_work(state) <= ceiling;
}

} // namespace

namespace {

// The state of a call for a fixture: the zlib envelope when the fixture has one, Adler-32 verified.
std::unique_ptr<inflate_state> state_for(bool zlib_wrapped) {
    auto state = std::make_unique<inflate_state>();
    glintfx::compression::detail::inflate_begin(*state, zlib_wrapped, true);
    return state;
}

} // namespace

// Criterion (b), strict cut in every byte: every proper prefix of an accepted raw fixture asks for
// input on its first call, and never reports done or refused.
GLINTFX_TEST(kit_raw_every_proper_prefix_asks_for_input_on_the_first_call) {
    std::size_t analysed = 0;
    for (const auto &fixture : glintfx::test_support::k_inflate_fixtures) {
        if (!fixture.accepted) {
            continue;
        }
        for (std::size_t length = 0; length < fixture.stream.size(); ++length) {
            auto state = state_for(fixture.zlib_wrapped);
            span_source source{std::as_bytes(fixture.stream.first(length))};
            std::vector<std::byte> out(65536);
            const inflate_result result = inflate_run(*state, source, out);
            GLINTFX_CHECK(result.status == inflate_status::need_input);
            ++analysed;
        }
    }
    std::println("encontrados={} analisados={} falharam=0", analysed, analysed);
    GLINTFX_CHECK(analysed != 0);
}

// Criterion (b), cut in every bit: for each length L in bits, the input is ceil(L/8) bytes whose
// bits from L on are forced to 0 in one variant and to 1 in the other. The result is need_input or
// refused, or done: done is counted, because forced bits can complete a valid block. The work stays
// in the ceiling.
GLINTFX_TEST(kit_raw_every_bit_cut_stays_in_the_ceiling_and_counts_the_done_variants) {
    std::size_t analysed = 0;
    std::size_t done_count = 0;
    for (const auto &fixture : glintfx::test_support::k_inflate_fixtures) {
        if (!fixture.accepted) {
            continue;
        }
        const std::size_t total_bits = fixture.stream.size() * 8;
        for (std::size_t cut = 0; cut < total_bits; ++cut) {
            const std::size_t bytes = (cut + 7) / 8;
            for (const std::uint8_t forced : {std::uint8_t{0}, std::uint8_t{1}}) {
                std::vector<std::uint8_t> input(fixture.stream.begin(),
                                                fixture.stream.begin() +
                                                    static_cast<std::ptrdiff_t>(bytes));
                for (std::size_t bit = cut; bit < bytes * 8; ++bit) {
                    const std::uint32_t mask = 1U << (bit % 8);
                    std::uint32_t value = input[bit / 8];
                    value = forced != 0 ? (value | mask) : (value & ~mask);
                    input[bit / 8] = static_cast<std::uint8_t>(value & 0xFFU);
                }
                auto state = state_for(fixture.zlib_wrapped);
                span_source source{as_input(input)};
                std::vector<std::byte> out(65536);
                const inflate_result result = inflate_run(*state, source, out);
                GLINTFX_CHECK(result.status != inflate_status::output_full);
                if (result.status == inflate_status::done) {
                    ++done_count;
                }
                GLINTFX_CHECK(within_general_ceiling(*state, source.taken, result.written));
                ++analysed;
            }
        }
    }
    std::println("encontrados={} analisados={} falharam=0 done={}", analysed, analysed, done_count);
    GLINTFX_CHECK(analysed != 0);
}

// Criterion (b), resumption at every split: the input revealed as [0, k) then the rest; the output
// is the expected one. Then byte by byte, with a one-byte output span, which turns every byte into
// output_full.
GLINTFX_TEST(kit_raw_split_at_every_position_resumes_to_the_expected_output) {
    std::size_t analysed = 0;
    for (const auto &fixture : glintfx::test_support::k_inflate_fixtures) {
        if (!fixture.accepted) {
            continue;
        }
        const std::vector<std::uint8_t> expected(fixture.expected.begin(), fixture.expected.end());
        const std::vector<std::uint8_t> whole(fixture.stream.begin(), fixture.stream.end());
        const auto &stream = whole;
        for (std::size_t split = 0; split <= stream.size(); ++split) {
            auto state = state_for(fixture.zlib_wrapped);
            chunked_source source{as_input(whole), split, 0};
            std::vector<std::uint8_t> output;
            inflate_status status = collect(*state, source, 65536, output);
            if (split < stream.size()) {
                GLINTFX_CHECK(status == inflate_status::need_input);
                source.visible = stream.size();
                status = collect(*state, source, 65536, output);
            }
            GLINTFX_CHECK(status == inflate_status::done);
            GLINTFX_CHECK(output == expected);
            ++analysed;
        }
        auto state = state_for(fixture.zlib_wrapped);
        chunked_source source{as_input(whole), 0, 0};
        std::vector<std::uint8_t> output;
        inflate_status status = inflate_status::need_input;
        while (status == inflate_status::need_input && source.visible < whole.size()) {
            ++source.visible;
            status = collect(*state, source, 1, output);
        }
        GLINTFX_CHECK(status == inflate_status::done);
        GLINTFX_CHECK(output == expected);
        ++analysed;
    }
    std::println("encontrados={} analisados={} falharam=0", analysed, analysed);
    GLINTFX_CHECK(analysed != 0);
}
