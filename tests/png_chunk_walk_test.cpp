// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <print>
#include <span>
#include <string_view>
#include <vector>

#include "image/png_refusal.hpp"
#include "image/png_walk.hpp"

#include "harness/check.hpp"
#include "harness/png_chunk_builder.hpp"
#include "harness/test_registry.hpp"

// png_chunk_walk_test.cpp - IMG-PNG-CHUNKS, the chunk walk (image/png_info.hpp, THE CHUNK WALK),
// driven through the internal entry point png_walk_file() (decision D-WP1-0166: the public
// functions are not linked here, so this test proves the walk alone). Every expected value is
// written in this file, copied from Apendice B and from the walk's own rules; none is read back
// from the walk. Byte offsets: the first byte of the length field of the chunk at fault, as
// Apendice B says. The IHDR of every fixture here is 13 bytes at byte 8, so the first chunk after
// it starts at byte 33.

namespace {

using glintfx::image::detail::png_refusal_code;
using glintfx::image::detail::png_walk_file;
using glintfx::image::detail::png_walk_options;
using glintfx::image::detail::png_walk_state;
using glintfx::test_support::png_builder_append_chunk;
using glintfx::test_support::png_builder_ihdr_data;
using glintfx::test_support::png_builder_put_be32;
using glintfx::test_support::png_builder_signature;
using glintfx::test_support::png_bytes;

// The default options, written as literals (R1): 2^24 per side, 2^28 pixels, checksums on.
constexpr png_walk_options k_defaults{16777216U, 16777216U, 268435456ULL, true};

// The byte after a 13-byte IHDR that sits at byte 8: 8 + 12 + 13 = 33.
constexpr std::uint64_t k_after_ihdr = 33;

png_bytes ihdr_file(std::uint8_t color_type = 2, std::uint8_t depth = 8) {
    auto file = png_builder_signature();
    png_builder_append_chunk(file, "IHDR", png_builder_ihdr_data(1, 1, depth, color_type));
    return file;
}

std::span<const std::byte> view(const png_bytes &bytes) {
    return std::span<const std::byte>(bytes);
}

struct want {
    png_refusal_code code{};
    std::string_view token;
    std::uint64_t offset{};
};

// Runs the walk and checks the refusal, code, ficha and byte_offset, all three (R3).
void check_refused(const png_bytes &file, const png_walk_options &options, const want &expected) {
    png_walk_state state{};
    const auto result = png_walk_file(view(file), options, state);
    GLINTFX_CHECK(!result.has_value());
    GLINTFX_CHECK(result.error().code == expected.code);
    GLINTFX_CHECK(result.error().token == expected.token);
    GLINTFX_CHECK(result.error().offset == expected.offset);
}

void check_accepted(const png_bytes &file, const png_walk_options &options) {
    png_walk_state state{};
    const auto result = png_walk_file(view(file), options, state);
    GLINTFX_CHECK(result.has_value());
    GLINTFX_CHECK(state.iend_seen);
}

} // namespace

// THE CHUNK WALK, each refusal of its framing, by code, ficha and byte_offset, in the order the
// walk meets them. Covers B-01 through B-06 of the chunk framing and the B-02 and B-03 frame edge
// cases.
GLINTFX_TEST(each_walk_refusal_by_code_token_and_offset) {
    // B-02: length above 2147483647 at the chunk start (0x80000000, no data follows).
    auto length_high = ihdr_file();
    png_builder_append_chunk(length_high, "IDAT", {}, 0, 0x80000000U);
    check_refused(length_high, k_defaults,
                  {png_refusal_code::parse_failure, "chunk_length", k_after_ihdr});

    // B-03: a type byte that is not an ASCII letter.
    auto type_bad = ihdr_file();
    png_builder_append_chunk(type_bad, "ID1T", std::array<std::byte, 1>{std::byte{0}});
    check_refused(type_bad, k_defaults,
                  {png_refusal_code::parse_failure, "chunk_type", k_after_ihdr});

    // Same damaged type with a length that is also too high: the length is checked first.
    auto length_and_type = ihdr_file();
    png_builder_append_chunk(length_and_type, "ID1T", {}, 0, 0x80000000U);
    check_refused(length_and_type, k_defaults,
                  {png_refusal_code::parse_failure, "chunk_length", k_after_ihdr});

    // Bad type and bad checksum: the type is checked before the checksum.
    auto type_and_crc = ihdr_file();
    png_builder_append_chunk(type_and_crc, "ID1T", std::array<std::byte, 1>{std::byte{0}},
                             0x00000001U);
    check_refused(type_and_crc, k_defaults,
                  {png_refusal_code::parse_failure, "chunk_type", k_after_ihdr});

    // B-04 with a critical unknown chunk: a bad checksum is seen first while verify_checksums is
    // on.
    auto unknown_bad_crc = ihdr_file();
    png_builder_append_chunk(unknown_bad_crc, "XDAT", std::array<std::byte, 1>{std::byte{0}},
                             0x00000001U);
    check_refused(unknown_bad_crc, k_defaults,
                  {png_refusal_code::parse_failure, "chunk_crc", k_after_ihdr});

    // The same chunk with verify_checksums off: the checksum is not read, so the name decides.
    auto unchecked = k_defaults;
    unchecked.verify_checksums = false;
    check_refused(unknown_bad_crc, unchecked,
                  {png_refusal_code::unsupported, "critical_chunk", k_after_ihdr});

    // Length 1 with 2 data bytes: the chunk (12 + 2 bytes) does not fit after a remainder of 13
    // (B-02 "12 + comprimento == resto + 1" refuses). Built as length 2 with a single data byte.
    auto one_past = ihdr_file();
    const std::array<std::byte, 1> single{std::byte{0x41}};
    png_builder_append_chunk(one_past, "IDAT", single, 0, 2U);
    check_refused(one_past, k_defaults,
                  {png_refusal_code::parse_failure, "chunk_length", k_after_ihdr});

    // A remainder of 1 to 11 bytes after the last whole chunk: chunk_length at the start of the
    // remainder.
    for (std::size_t rest = 1; rest <= 11; ++rest) {
        auto short_rest = ihdr_file();
        short_rest.insert(short_rest.end(), rest, std::byte{0});
        check_refused(short_rest, k_defaults,
                      {png_refusal_code::parse_failure, "chunk_length", k_after_ihdr});
    }

    // B-02 "comprimento 0x7FFFFFFF num arquivo curto": refused without reading past the file.
    auto length_max_short = ihdr_file();
    png_builder_append_chunk(length_max_short, "IDAT", {}, 0, 0x7FFFFFFFU);
    check_refused(length_max_short, k_defaults,
                  {png_refusal_code::parse_failure, "chunk_length", k_after_ihdr});

    // A critical chunk with a bad checksum after a valid ancillary one (R4: the culprit is not at
    // byte 8).
    auto after_ancillary = ihdr_file();
    const std::array<std::byte, 3> text_data{std::byte{'k'}, std::byte{0}, std::byte{'v'}};
    png_builder_append_chunk(after_ancillary, "tEXt", text_data);
    const std::uint64_t culprit = k_after_ihdr + 12 + text_data.size();
    png_builder_append_chunk(after_ancillary, "IDAT", single, 0x00000001U);
    check_refused(after_ancillary, k_defaults,
                  {png_refusal_code::parse_failure, "chunk_crc", culprit});
}

// The pairs of defects that prove the order of the walk: the first rule that applies wins.
GLINTFX_TEST(critical_chunks_out_of_place_refused) {
    // B-06 first-block branch: the first chunk is not IHDR (R4 exception, offset 8).
    auto not_ihdr_first = png_builder_signature();
    png_builder_append_chunk(not_ihdr_first, "IDAT", std::array<std::byte, 1>{std::byte{0}});
    check_refused(not_ihdr_first, k_defaults, {png_refusal_code::parse_failure, "chunk_order", 8});

    // B-06 second IHDR.
    auto second_ihdr = ihdr_file();
    png_builder_append_chunk(second_ihdr, "IHDR", png_builder_ihdr_data(1, 1, 8, 2));
    check_refused(second_ihdr, k_defaults,
                  {png_refusal_code::parse_failure, "chunk_order", k_after_ihdr});

    // B-06 second PLTE, after one valid ancillary chunk (R4): IHDR (colour 3, depth 8), PLTE, tEXt,
    // PLTE.
    auto second_plte = png_builder_signature();
    png_builder_append_chunk(second_plte, "IHDR", png_builder_ihdr_data(1, 1, 8, 3));
    const std::array<std::byte, 3> one_entry{std::byte{1}, std::byte{2}, std::byte{3}};
    png_builder_append_chunk(second_plte, "PLTE", one_entry);
    const std::array<std::byte, 3> text_data{std::byte{'k'}, std::byte{0}, std::byte{'v'}};
    png_builder_append_chunk(second_plte, "tEXt", text_data);
    const std::uint64_t second_plte_at =
        k_after_ihdr + 12 + one_entry.size() + 12 + text_data.size();
    png_builder_append_chunk(second_plte, "PLTE", one_entry);
    check_refused(second_plte, k_defaults,
                  {png_refusal_code::parse_failure, "chunk_order", second_plte_at});

    // B-06 PLTE after IDAT, after one valid ancillary chunk (R4).
    auto plte_after_idat = ihdr_file();
    const std::array<std::byte, 1> one_byte{std::byte{0}};
    png_builder_append_chunk(plte_after_idat, "IDAT", one_byte);
    png_builder_append_chunk(plte_after_idat, "tEXt", text_data);
    const std::uint64_t plte_at = k_after_ihdr + 12 + one_byte.size() + 12 + text_data.size();
    png_builder_append_chunk(plte_after_idat, "PLTE", one_entry);
    check_refused(plte_after_idat, k_defaults,
                  {png_refusal_code::parse_failure, "chunk_order", plte_at});

    // B-06 IDAT after a run of IDAT that another chunk ended.
    auto idat_after_run = ihdr_file();
    png_builder_append_chunk(idat_after_run, "IDAT", one_byte);
    png_builder_append_chunk(idat_after_run, "tEXt", text_data);
    const std::uint64_t second_idat_at =
        k_after_ihdr + 12 + one_byte.size() + 12 + text_data.size();
    png_builder_append_chunk(idat_after_run, "IDAT", one_byte);
    check_refused(idat_after_run, k_defaults,
                  {png_refusal_code::parse_failure, "chunk_order", second_idat_at});

    // D-WP1-0173 (leader, 04/12): an optional block before IHDR REFUSES the file as chunk_order
    // at 8.
    auto ancillary_first = png_builder_signature();
    const std::array<std::byte, 3> comment{std::byte{'k'}, std::byte{0}, std::byte{'v'}};
    png_builder_append_chunk(ancillary_first, "tEXt", comment);
    check_refused(ancillary_first, k_defaults, {png_refusal_code::parse_failure, "chunk_order", 8});

    // Leader's order (plano-testes-consertos.md, E): the same optional block with a WRONG checksum
    // still refuses as chunk_order at 8. An ancillary chunk's checksum never refuses (chunk_crc is
    // critical only).
    auto ancillary_bad_crc_first = png_builder_signature();
    png_builder_append_chunk(ancillary_bad_crc_first, "tEXt", comment, 0x00000001U);
    check_refused(ancillary_bad_crc_first, k_defaults,
                  {png_refusal_code::parse_failure, "chunk_order", 8});

    // B-05 with the CgBI of Apple tools as the first chunk: critical_chunk at 8, not chunk_order.
    auto cgbi_first = png_builder_signature();
    png_builder_append_chunk(cgbi_first, "CgBI", std::array<std::byte, 4>{});
    check_refused(cgbi_first, k_defaults, {png_refusal_code::unsupported, "critical_chunk", 8});
}

// B-05: a critical chunk this version does not know, refused by name, and the CgBI in the middle.
GLINTFX_TEST(unknown_critical_and_cgbi_refused_by_name) {
    auto unknown = ihdr_file();
    png_builder_append_chunk(unknown, "XDAT", std::array<std::byte, 1>{std::byte{0}});
    check_refused(unknown, k_defaults,
                  {png_refusal_code::unsupported, "critical_chunk", k_after_ihdr});

    auto cgbi_middle = ihdr_file();
    png_builder_append_chunk(cgbi_middle, "CgBI", std::array<std::byte, 4>{});
    check_refused(cgbi_middle, k_defaults,
                  {png_refusal_code::unsupported, "critical_chunk", k_after_ihdr});
}

// B-01: a file shorter than the 8-byte signature, and a signature wrong at each of its eight bytes.
GLINTFX_TEST(signature_wrong_at_each_byte_and_short_file) {
    const auto good = png_builder_signature();
    for (std::size_t length = 0; length < 8; ++length) {
        const png_bytes shorter(good.begin(), good.begin() + static_cast<std::ptrdiff_t>(length));
        check_refused(shorter, k_defaults, {png_refusal_code::parse_failure, "signature", 0});
    }
    for (std::size_t at = 0; at < 8; ++at) {
        auto damaged = good;
        damaged[at] = damaged[at] ^ std::byte{0x01};
        png_builder_append_chunk(damaged, "IHDR", png_builder_ihdr_data(1, 1, 8, 2));
        check_refused(damaged, k_defaults, {png_refusal_code::parse_failure, "signature", 0});
    }
}

// P-45 and CVE-2015-8126, CVE-2013-6954: the PLTE rules by family (PNG 3 section 11.2.2), each
// refused with ficha "plte" at the PLTE's own offset, and the two accepted sides.
GLINTFX_TEST(plte_refusals_by_family) {
    auto empty = ihdr_file(2, 8);
    png_builder_append_chunk(empty, "PLTE", {});
    check_refused(empty, k_defaults, {png_refusal_code::parse_failure, "plte", k_after_ihdr});

    auto four_bytes = ihdr_file(2, 8);
    png_builder_append_chunk(four_bytes, "PLTE", std::array<std::byte, 4>{});
    check_refused(four_bytes, k_defaults, {png_refusal_code::parse_failure, "plte", k_after_ihdr});

    auto too_many = ihdr_file(2, 8);
    png_builder_append_chunk(too_many, "PLTE", png_bytes(std::size_t{257} * 3U));
    check_refused(too_many, k_defaults, {png_refusal_code::parse_failure, "plte", k_after_ihdr});

    auto five_at_two_bits = ihdr_file(3, 2);
    png_builder_append_chunk(five_at_two_bits, "PLTE", png_bytes(std::size_t{5} * 3U));
    check_refused(five_at_two_bits, k_defaults,
                  {png_refusal_code::parse_failure, "plte", k_after_ihdr});

    auto grey_with_plte = ihdr_file(0, 8);
    png_builder_append_chunk(grey_with_plte, "PLTE", std::array<std::byte, 3>{});
    check_refused(grey_with_plte, k_defaults,
                  {png_refusal_code::parse_failure, "plte", k_after_ihdr});

    // CVE-2015-8126: 256 entries in an indexed image of 1, 2 and 4 bits.
    for (const std::uint8_t depth : {std::uint8_t{1}, std::uint8_t{2}, std::uint8_t{4}}) {
        auto overfull = ihdr_file(3, depth);
        png_builder_append_chunk(overfull, "PLTE", png_bytes(std::size_t{256} * 3U));
        check_refused(overfull, k_defaults,
                      {png_refusal_code::parse_failure, "plte", k_after_ihdr});
    }

    // Indexed image with no PLTE before its first IDAT: byte_offset is that IDAT (B-18, last
    // branch).
    auto no_plte = ihdr_file(3, 8);
    png_builder_append_chunk(no_plte, "IDAT", std::array<std::byte, 1>{std::byte{0}});
    check_refused(no_plte, k_defaults, {png_refusal_code::parse_failure, "plte", k_after_ihdr});

    // Accepted sides: 256 entries in truecolour of 8 bits, and 4 entries in an indexed image of 2
    // bits.
    auto full_truecolour = ihdr_file(2, 8);
    png_builder_append_chunk(full_truecolour, "PLTE", png_bytes(std::size_t{256} * 3U));
    png_builder_append_chunk(full_truecolour, "IDAT", std::array<std::byte, 1>{std::byte{0}});
    png_builder_append_chunk(full_truecolour, "IEND", {});
    check_accepted(full_truecolour, k_defaults);

    auto four_at_two_bits = ihdr_file(3, 2);
    png_builder_append_chunk(four_at_two_bits, "PLTE", png_bytes(std::size_t{4} * 3U));
    png_builder_append_chunk(four_at_two_bits, "IDAT", std::array<std::byte, 1>{std::byte{0}});
    png_builder_append_chunk(four_at_two_bits, "IEND", {});
    check_accepted(four_at_two_bits, k_defaults);
}

// P-46: IEND with data, IEND before any IDAT, a file that ends after a whole chunk, and nothing
// after IEND being read. The signature-only file is NOT here: it waits for the leader
// (plano-testes.md, E).
GLINTFX_TEST(end_of_file_cases) {
    auto iend_with_data = ihdr_file();
    png_builder_append_chunk(iend_with_data, "IDAT", std::array<std::byte, 1>{std::byte{0}});
    const std::uint64_t iend_at = k_after_ihdr + 13;
    png_builder_append_chunk(iend_with_data, "IEND", std::array<std::byte, 1>{std::byte{0}});
    check_refused(iend_with_data, k_defaults, {png_refusal_code::parse_failure, "iend", iend_at});

    auto iend_first_of_data = ihdr_file();
    png_builder_append_chunk(iend_first_of_data, "IEND", {});
    check_refused(iend_first_of_data, k_defaults,
                  {png_refusal_code::parse_failure, "image_data_missing", k_after_ihdr});

    // B-21: the file ends after a whole chunk (the IDAT), no IEND: byte_offset is the size of the
    // file.
    auto no_iend = ihdr_file();
    png_builder_append_chunk(no_iend, "IDAT", std::array<std::byte, 1>{std::byte{0}});
    check_refused(no_iend, k_defaults,
                  {png_refusal_code::parse_failure, "iend_missing", no_iend.size()});

    // B-21 with one extra byte: the remainder starts a chunk it cannot hold.
    auto one_extra = no_iend;
    one_extra.push_back(std::byte{0});
    check_refused(one_extra, k_defaults,
                  {png_refusal_code::parse_failure, "chunk_length", no_iend.size()});

    // B-21 right after the IHDR, with no IDAT: also "iend_missing" at the file size.
    check_refused(ihdr_file(), k_defaults,
                  {png_refusal_code::parse_failure, "iend_missing", k_after_ihdr});

    // D-WP1-0174 (leader, 04/12): a file that is only the signature is "iend_missing" at the file
    // size (8).
    check_refused(png_builder_signature(), k_defaults,
                  {png_refusal_code::parse_failure, "iend_missing", 8});

    // Accepted: a complete file, then garbage after IEND, which is never read (P-46).
    auto complete = ihdr_file();
    png_builder_append_chunk(complete, "IDAT", std::array<std::byte, 1>{std::byte{0}});
    png_builder_append_chunk(complete, "IEND", {});
    check_accepted(complete, k_defaults);
    complete.insert(complete.end(), 100, std::byte{0xAA});
    check_accepted(complete, k_defaults);
}

// P-38: the walk runs to IEND, stops at the first refusal, and reads no image data.
GLINTFX_TEST(walk_reaches_iend_and_stops_at_first_refusal) {
    const std::array<std::byte, 1> one_byte{std::byte{0}};
    // Two defects in a row: the first one wins; swapping them swaps the answer.
    auto bad_type_first = ihdr_file();
    png_builder_append_chunk(bad_type_first, "ID1T", one_byte);
    png_builder_append_chunk(bad_type_first, "XDAT", one_byte);
    check_refused(bad_type_first, k_defaults,
                  {png_refusal_code::parse_failure, "chunk_type", k_after_ihdr});

    auto unknown_first = ihdr_file();
    png_builder_append_chunk(unknown_first, "XDAT", one_byte);
    png_builder_append_chunk(unknown_first, "ID1T", one_byte);
    check_refused(unknown_first, k_defaults,
                  {png_refusal_code::unsupported, "critical_chunk", k_after_ihdr});

    // Image data that is garbage (never decoded), with a good checksum or with the checksum not
    // checked.
    png_bytes garbage(64, std::byte{0xA5});
    auto good_crc = ihdr_file();
    png_builder_append_chunk(good_crc, "IDAT", garbage);
    png_builder_append_chunk(good_crc, "IEND", {});
    check_accepted(good_crc, k_defaults);

    auto bad_crc_unchecked = ihdr_file();
    png_builder_append_chunk(bad_crc_unchecked, "IDAT", garbage, 0x00000001U);
    png_builder_append_chunk(bad_crc_unchecked, "IEND", {});
    auto unchecked = k_defaults;
    unchecked.verify_checksums = false;
    check_accepted(bad_crc_unchecked, unchecked);
}

// P-50, the walk's work counter: linear in the bytes of the file, with thousands of empty IDAT
// chunks at 1x and 2x the number of blocks (CVE-2014-0333). The counter adds the bytes of each
// chunk it reads.
GLINTFX_TEST(walk_work_is_linear_in_file_bytes) {
    for (const std::size_t blocks : {std::size_t{2000}, std::size_t{4000}}) {
        auto file = ihdr_file();
        for (std::size_t index = 0; index < blocks; ++index) {
            png_builder_append_chunk(file, "IDAT", {});
        }
        png_builder_append_chunk(file, "IEND", {});
        png_walk_state state{};
        const auto result = png_walk_file(view(file), k_defaults, state);
        GLINTFX_CHECK(result.has_value());
        std::println("walk_work_is_linear_in_file_bytes: blocks={} bytes={} work={}", blocks,
                     file.size(), state.work);
        GLINTFX_CHECK(state.work <= 2U * file.size());
        GLINTFX_CHECK(state.work + 8U >= file.size());
    }
}

// P-12: the checksums are checked only when asked. With them on, a bad CRC on a critical chunk
// refuses as chunk_crc, and a bad CRC on an ancillary chunk counts as dropped. With them off, the
// same critical chunk is accepted and the ancillary one is kept as stored, not counted.
GLINTFX_TEST(checksums_checked_only_when_asked) {
    const png_walk_options unchecked{16777216U, 16777216U, 268435456ULL, false};

    auto critical_bad = ihdr_file();
    png_builder_append_chunk(critical_bad, "IDAT", std::array<std::byte, 1>{std::byte{0}},
                             0x00000001U);
    png_builder_append_chunk(critical_bad, "IEND", {});
    check_refused(critical_bad, k_defaults,
                  {png_refusal_code::parse_failure, "chunk_crc", k_after_ihdr});
    check_accepted(critical_bad, unchecked);

    png_bytes gamma_data;
    png_builder_put_be32(gamma_data, 45455U);
    auto ancillary_bad = ihdr_file();
    png_builder_append_chunk(ancillary_bad, "gAMA", gamma_data, 0x00000001U);
    png_builder_append_chunk(ancillary_bad, "IDAT", std::array<std::byte, 1>{std::byte{0}});
    png_builder_append_chunk(ancillary_bad, "IEND", {});

    png_walk_state checked{};
    GLINTFX_CHECK(png_walk_file(view(ancillary_bad), k_defaults, checked).has_value());
    GLINTFX_CHECK_EQ(checked.collected.ancillary_dropped_bad_crc, std::uint64_t{1});
    GLINTFX_CHECK(!checked.collected.colour.has_gama);

    png_walk_state unchecked_state{};
    GLINTFX_CHECK(png_walk_file(view(ancillary_bad), unchecked, unchecked_state).has_value());
    GLINTFX_CHECK_EQ(unchecked_state.collected.ancillary_dropped_bad_crc, std::uint64_t{0});
    GLINTFX_CHECK(unchecked_state.collected.colour.has_gama);
    GLINTFX_CHECK_EQ(unchecked_state.collected.colour.gamma, 45455U);
}
