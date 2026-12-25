// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdint>
#include <span>

#include "image/png_walk.hpp"

#include "harness/check.hpp"
#include "harness/png_chunk_builder.hpp"
#include "harness/test_registry.hpp"

// png_transparency_gate_test.cpp - IMG-PNG, the tRNS the walk keeps is the one the decoder reads
// (defect of commit 5503f965, found by the automatic security review; decision of the coordinator).
// The validator decides which tRNS is accepted; the decoder must read the bytes of THAT chunk and
// no other. So every refused tRNS (second, bad CRC, after IDAT, wrong length, before PLTE and
// dropped by the palette) must leave trns_data empty and has_transparency false at the end of the
// walk. The expectations are written from the rules of PNG 3 section 11.3 and the walk's own
// refusals, not read back from the code under test. Byte offsets are not checked here: this test is
// about the bytes kept.

namespace {

using glintfx::image::detail::png_walk_file;
using glintfx::image::detail::png_walk_options;
using glintfx::image::detail::png_walk_state;
using glintfx::test_support::png_builder_append_chunk;
using glintfx::test_support::png_builder_ihdr_data;
using glintfx::test_support::png_builder_signature;
using glintfx::test_support::png_bytes;

// The default options, written as literals: 2^24 per side, 2^28 pixels, checksums on.
constexpr png_walk_options k_defaults{16777216U, 16777216U, 268435456ULL, true};

// An IDAT with one byte: the walk does not inflate it, it only needs one before IEND.
png_bytes one_idat() { return png_bytes{std::byte{0x78}}; }

// Walks the file and asserts the walk itself accepted it (the tRNS is ancillary: the walk goes on).
void walk_accepted(const png_bytes &file, png_walk_state &state) {
    const auto walked = png_walk_file(std::span<const std::byte>(file), k_defaults, state);
    GLINTFX_CHECK(walked.has_value());
}

// The rule every refused tRNS must meet: no bytes kept, no transparency declared.
void check_no_transparency_kept(const png_bytes &file) {
    png_walk_state state{};
    walk_accepted(file, state);
    GLINTFX_CHECK(state.trns_data.empty());
    GLINTFX_CHECK(!state.collected.has_transparency);
}

} // namespace

// Positive control: the first, valid tRNS is kept, and the second one never overwrites its bytes.
GLINTFX_TEST(first_valid_trns_kept_and_second_does_not_overwrite) {
    auto file = png_builder_signature();
    png_builder_append_chunk(file, "IHDR", png_builder_ihdr_data(1, 1, 8, 0));
    png_builder_append_chunk(file, "tRNS", png_bytes{std::byte{0x00}, std::byte{0x10}});
    png_builder_append_chunk(file, "tRNS", png_bytes{std::byte{0x00}, std::byte{0x20}});
    png_builder_append_chunk(file, "IDAT", one_idat());
    png_builder_append_chunk(file, "IEND", png_bytes{});

    png_walk_state state{};
    walk_accepted(file, state);
    GLINTFX_CHECK(state.collected.has_transparency);
    GLINTFX_CHECK(state.trns_data.size() == 2);
    GLINTFX_CHECK(state.trns_data[1] == std::byte{0x10});
}

// Second tRNS: refused by the once rule, so its bytes must not reach the decoder.
GLINTFX_TEST(second_trns_refused_keeps_no_bytes_of_its_own) {
    auto file = png_builder_signature();
    png_builder_append_chunk(file, "IHDR", png_builder_ihdr_data(1, 1, 8, 0));
    png_builder_append_chunk(file, "tRNS", png_bytes{std::byte{0x00}, std::byte{0x10}});
    png_builder_append_chunk(file, "tRNS", png_bytes{std::byte{0x00}, std::byte{0x20}});
    png_builder_append_chunk(file, "IDAT", one_idat());
    png_builder_append_chunk(file, "IEND", png_bytes{});

    png_walk_state state{};
    walk_accepted(file, state);
    GLINTFX_CHECK(state.trns_data.size() == 2);
    GLINTFX_CHECK(state.trns_data[1] == std::byte{0x10});
}

// Bad CRC: the validator drops the chunk (ancillary_dropped_bad_crc), so no bytes are kept.
GLINTFX_TEST(trns_with_bad_crc_keeps_no_bytes) {
    auto file = png_builder_signature();
    png_builder_append_chunk(file, "IHDR", png_builder_ihdr_data(1, 1, 8, 0));
    png_builder_append_chunk(file, "tRNS", png_bytes{std::byte{0x00}, std::byte{0x20}},
                             0xFFFFFFFFU);
    png_builder_append_chunk(file, "IDAT", one_idat());
    png_builder_append_chunk(file, "IEND", png_bytes{});
    check_no_transparency_kept(file);
}

// After IDAT: malformed by the order rule, so no bytes are kept.
GLINTFX_TEST(trns_after_idat_keeps_no_bytes) {
    auto file = png_builder_signature();
    png_builder_append_chunk(file, "IHDR", png_builder_ihdr_data(1, 1, 8, 0));
    png_builder_append_chunk(file, "IDAT", one_idat());
    png_builder_append_chunk(file, "tRNS", png_bytes{std::byte{0x00}, std::byte{0x20}});
    png_builder_append_chunk(file, "IEND", png_bytes{});
    check_no_transparency_kept(file);
}

// Wrong length for greyscale (2 bytes required): malformed, so no bytes are kept.
GLINTFX_TEST(trns_wrong_length_keeps_no_bytes) {
    auto file = png_builder_signature();
    png_builder_append_chunk(file, "IHDR", png_builder_ihdr_data(1, 1, 8, 0));
    png_builder_append_chunk(file, "tRNS",
                             png_bytes{std::byte{0x00}, std::byte{0x20}, std::byte{0x00}});
    png_builder_append_chunk(file, "IDAT", one_idat());
    png_builder_append_chunk(file, "IEND", png_bytes{});
    check_no_transparency_kept(file);
}

// Before PLTE on an indexed image: dropped when the PLTE comes (PNG 3 section 11.3.1.1), so the
// bytes must not survive the PLTE. This is the path where remember_palette runs after the drop.
GLINTFX_TEST(trns_before_palette_dropped_keeps_no_bytes) {
    auto file = png_builder_signature();
    png_builder_append_chunk(file, "IHDR", png_builder_ihdr_data(1, 1, 8, 3));
    png_builder_append_chunk(file, "tRNS", png_bytes{std::byte{0x00}});
    png_builder_append_chunk(file, "PLTE",
                             png_bytes{std::byte{1}, std::byte{2}, std::byte{3}, std::byte{4},
                                       std::byte{5}, std::byte{6}});
    png_builder_append_chunk(file, "IDAT", one_idat());
    png_builder_append_chunk(file, "IEND", png_bytes{});
    check_no_transparency_kept(file);
}

// I4 (review N1, round 1). PNG 3 section 11.3.1.1: greyscale (colour type 0) takes exactly 2 bytes,
// truecolour (colour type 2) exactly 6, and indexed (colour type 3) at most one alpha byte per PLTE
// entry. Any other length is malformed: no bytes kept and no transparency declared. Each length
// below was chosen so that the mutant `length <= 2` (review M09) or a wrong bound would accept it.
GLINTFX_TEST(trns_grey_length_zero_or_one_keeps_no_bytes) {
    for (const std::size_t length : {std::size_t{0}, std::size_t{1}}) {
        auto file = png_builder_signature();
        png_builder_append_chunk(file, "IHDR", png_builder_ihdr_data(1, 1, 8, 0));
        png_builder_append_chunk(file, "tRNS", png_bytes(length, std::byte{0x00}));
        png_builder_append_chunk(file, "IDAT", one_idat());
        png_builder_append_chunk(file, "IEND", png_bytes{});
        check_no_transparency_kept(file);
    }
}

GLINTFX_TEST(trns_truecolour_lengths_five_and_seven_keep_no_bytes) {
    for (const std::size_t length : {std::size_t{5}, std::size_t{7}}) {
        auto file = png_builder_signature();
        png_builder_append_chunk(file, "IHDR", png_builder_ihdr_data(1, 1, 8, 2));
        png_builder_append_chunk(file, "tRNS", png_bytes(length, std::byte{0x00}));
        png_builder_append_chunk(file, "IDAT", one_idat());
        png_builder_append_chunk(file, "IEND", png_bytes{});
        check_no_transparency_kept(file);
    }
}

// Indexed: a tRNS with more alpha bytes than the PLTE has entries is refused; one with as many as
// the entries (the twin, 2 entries and 2 bytes) is kept.
GLINTFX_TEST(indexed_trns_longer_than_palette_keeps_no_bytes_and_equal_length_is_kept) {
    const png_bytes palette{std::byte{1}, std::byte{2}, std::byte{3},
                            std::byte{4}, std::byte{5}, std::byte{6}};
    auto too_long = png_builder_signature();
    png_builder_append_chunk(too_long, "IHDR", png_builder_ihdr_data(1, 1, 8, 3));
    png_builder_append_chunk(too_long, "PLTE", palette);
    png_builder_append_chunk(too_long, "tRNS", png_bytes(3, std::byte{0x00}));
    png_builder_append_chunk(too_long, "IDAT", one_idat());
    png_builder_append_chunk(too_long, "IEND", png_bytes{});
    check_no_transparency_kept(too_long);

    auto equal = png_builder_signature();
    png_builder_append_chunk(equal, "IHDR", png_builder_ihdr_data(1, 1, 8, 3));
    png_builder_append_chunk(equal, "PLTE", palette);
    png_builder_append_chunk(equal, "tRNS", png_bytes(2, std::byte{0x10}));
    png_builder_append_chunk(equal, "IDAT", one_idat());
    png_builder_append_chunk(equal, "IEND", png_bytes{});
    png_walk_state state{};
    walk_accepted(equal, state);
    GLINTFX_CHECK(state.collected.has_transparency);
    GLINTFX_CHECK(state.trns_data.size() == 2);
}
