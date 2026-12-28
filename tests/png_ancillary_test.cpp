// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>

#include "harness/check.hpp"
#include "harness/png_chunk_builder.hpp"
#include "harness/png_walk_run.hpp"
#include "harness/test_registry.hpp"

// png_ancillary_test.cpp - IMG-PNG-CHUNKS, the ancillary chunks (image/png_info.hpp, ANCILLARY
// CHUNKS): each rule broken once, dropped and counted in the right counter (R5). Every expected
// counter is written here from the rule, never read from the walk. The file with the defect sits
// next to the same file without it, so a reader that counts two things at once cannot pass.

namespace {

using glintfx::test_support::check_counters;
using glintfx::test_support::k_walk_defaults;
using glintfx::test_support::png_builder_append_chunk;
using glintfx::test_support::png_bytes;
using glintfx::test_support::run_walk;
using glintfx::test_support::walk_actl_data;
using glintfx::test_support::walk_close_file;
using glintfx::test_support::walk_fctl_data;
using glintfx::test_support::walk_ihdr_file;

const std::array<std::byte, 1> k_one{std::byte{0}};

// A chunk of `bytes` zero bytes, with `type` (no defect).
void add(png_bytes &file, const char *type, std::size_t bytes) {
    png_builder_append_chunk(file, type, png_bytes(bytes, std::byte{0}));
}

} // namespace

// P-47: an ancillary chunk never refuses. Each one is kept, dropped, or not read, and a dropped or
// not read one counts once in one counter; a dropped one is read as absent.
GLINTFX_TEST(each_ancillary_chunk_counts_once) {
    auto not_read = walk_ihdr_file(2, 8);
    add(not_read, "tIME", 7);
    walk_close_file(not_read);
    check_counters(run_walk(not_read, k_walk_defaults), 0, 0, 1);

    // The same unknown chunk with a wrong checksum: counted as dropped for the checksum, not also
    // as read.
    auto bad_crc = walk_ihdr_file(2, 8);
    png_builder_append_chunk(bad_crc, "tIME", png_bytes(7, std::byte{0}), 0x00000001U);
    walk_close_file(bad_crc);
    check_counters(run_walk(bad_crc, k_walk_defaults), 1, 0, 0);

    // With the checksum not checked, the same chunk is read as not read.
    auto unchecked = k_walk_defaults;
    unchecked.verify_checksums = false;
    check_counters(run_walk(bad_crc, unchecked), 0, 0, 1);
}

// P-48: the tRNS rules, one at a time (PNG 3 section 11.3.1.1), with the CVE-2004-0597 family.
GLINTFX_TEST(trns_rules_by_family) {
    // Truecolour, 6 bytes, before IDAT: kept, nothing counted.
    auto kept = walk_ihdr_file(2, 8);
    add(kept, "tRNS", 6);
    walk_close_file(kept);
    const auto kept_result = run_walk(kept, k_walk_defaults);
    check_counters(kept_result, 0, 0, 0);
    GLINTFX_CHECK(kept_result.state.collected.has_transparency);

    // The same tRNS with 5 bytes is malformed and is not kept: the flag stays down.
    auto dropped = walk_ihdr_file(2, 8);
    add(dropped, "tRNS", 5);
    walk_close_file(dropped);
    const auto dropped_result = run_walk(dropped, k_walk_defaults);
    check_counters(dropped_result, 0, 1, 0);
    GLINTFX_CHECK(!dropped_result.state.collected.has_transparency);

    // Truecolour with 5 bytes: malformed.
    auto truecolour_short = walk_ihdr_file(2, 8);
    add(truecolour_short, "tRNS", 5);
    walk_close_file(truecolour_short);
    check_counters(run_walk(truecolour_short, k_walk_defaults), 0, 1, 0);

    // Greyscale: 2 bytes kept, 3 bytes malformed.
    auto grey_ok = walk_ihdr_file(0, 8);
    add(grey_ok, "tRNS", 2);
    walk_close_file(grey_ok);
    check_counters(run_walk(grey_ok, k_walk_defaults), 0, 0, 0);
    auto grey_long = walk_ihdr_file(0, 8);
    add(grey_long, "tRNS", 3);
    walk_close_file(grey_long);
    check_counters(run_walk(grey_long, k_walk_defaults), 0, 1, 0);

    // An image with an alpha channel never has tRNS: malformed.
    auto alpha = walk_ihdr_file(6, 8);
    add(alpha, "tRNS", 6);
    walk_close_file(alpha);
    check_counters(run_walk(alpha, k_walk_defaults), 0, 1, 0);

    // CVE-2004-0597: indexed with a 256-entry PLTE, a tRNS of 257 bytes: more than the palette
    // holds.
    auto overlong = walk_ihdr_file(3, 8);
    png_builder_append_chunk(overlong, "PLTE", png_bytes(std::size_t{256} * 3U, std::byte{0}));
    add(overlong, "tRNS", 257);
    walk_close_file(overlong);
    check_counters(run_walk(overlong, k_walk_defaults), 0, 1, 0);

    // Once only: a second tRNS is malformed, the first one stays.
    auto twice = walk_ihdr_file(2, 8);
    add(twice, "tRNS", 6);
    add(twice, "tRNS", 6);
    walk_close_file(twice);
    check_counters(run_walk(twice, k_walk_defaults), 0, 1, 0);

    // After the first IDAT: malformed.
    auto after_idat = walk_ihdr_file(2, 8);
    png_builder_append_chunk(after_idat, "IDAT", std::array<std::byte, 1>{std::byte{0}});
    add(after_idat, "tRNS", 6);
    png_builder_append_chunk(after_idat, "IEND", {});
    check_counters(run_walk(after_idat, k_walk_defaults), 0, 1, 0);

    // Q12: tRNS before the PLTE is ignored and counted, the file has a palette (PNG 3
    // section 11.3.1.1).
    auto before_plte = walk_ihdr_file(3, 8);
    add(before_plte, "tRNS", 2);
    png_builder_append_chunk(before_plte, "PLTE", png_bytes(std::size_t{2} * 3U, std::byte{0}));
    walk_close_file(before_plte);
    check_counters(run_walk(before_plte, k_walk_defaults), 0, 1, 0);
}

// P-49: the acTL and fcTL rules before the first IDAT (PNG 3 section 11.3.6).
GLINTFX_TEST(apng_chunk_rules) {
    auto animated = walk_ihdr_file(2, 8);
    png_builder_append_chunk(animated, "acTL", walk_actl_data(2));
    walk_close_file(animated);
    const auto ok = run_walk(animated, k_walk_defaults);
    check_counters(ok, 0, 0, 0);
    GLINTFX_CHECK(ok.state.collected.is_animated);
    GLINTFX_CHECK_EQ(ok.state.collected.animation_frame_count, 2U);

    // acTL declaring no frame: malformed, and the file is not animated.
    auto no_frames = walk_ihdr_file(2, 8);
    png_builder_append_chunk(no_frames, "acTL", walk_actl_data(0));
    walk_close_file(no_frames);
    const auto zero = run_walk(no_frames, k_walk_defaults);
    check_counters(zero, 0, 1, 0);
    GLINTFX_CHECK(!zero.state.collected.is_animated);

    // acTL of 7 bytes: malformed.
    auto short_actl = walk_ihdr_file(2, 8);
    add(short_actl, "acTL", 7);
    walk_close_file(short_actl);
    check_counters(run_walk(short_actl, k_walk_defaults), 0, 1, 0);

    // fcTL before the first IDAT after a kept acTL: the static image is the first frame.
    auto first_frame = walk_ihdr_file(2, 8);
    png_builder_append_chunk(first_frame, "acTL", walk_actl_data(2));
    png_builder_append_chunk(first_frame, "fcTL", walk_fctl_data(0, 1, 1, 0, 0, 0, 0));
    walk_close_file(first_frame);
    const auto frame_ok = run_walk(first_frame, k_walk_defaults);
    check_counters(frame_ok, 0, 0, 0);
    GLINTFX_CHECK(frame_ok.state.collected.static_image_is_first_frame);

    // fcTL of 25 bytes after a kept acTL: malformed.
    auto short_fctl = walk_ihdr_file(2, 8);
    png_builder_append_chunk(short_fctl, "acTL", walk_actl_data(2));
    add(short_fctl, "fcTL", 25);
    walk_close_file(short_fctl);
    check_counters(run_walk(short_fctl, k_walk_defaults), 0, 1, 0);
}

// P-77: the bKGD rules (PNG 3 section 11.3.4.1), and the bits above the depth set to 0.
GLINTFX_TEST(bkgd_rules_broken_once) {
    // Truecolour, 6 bytes: kept.
    auto truecolour = walk_ihdr_file(2, 8);
    png_builder_append_chunk(truecolour, "bKGD", png_bytes(6, std::byte{0}));
    walk_close_file(truecolour);
    const auto kept = run_walk(truecolour, k_walk_defaults);
    check_counters(kept, 0, 0, 0);
    GLINTFX_CHECK(kept.state.collected.has_background);

    // Greyscale of depth 4, with a value above the depth: the bits above 4 are set to 0 (0x00FF ->
    // 0x000F).
    auto grey = walk_ihdr_file(0, 4);
    png_builder_append_chunk(grey, "bKGD",
                             std::array<std::byte, 2>{std::byte{0x00}, std::byte{0xFF}});
    walk_close_file(grey);
    const auto masked = run_walk(grey, k_walk_defaults);
    check_counters(masked, 0, 0, 0);
    GLINTFX_CHECK_EQ(masked.state.collected.background.gray, 0x000FU);

    // Wrong length for truecolour: malformed.
    auto wrong_length = walk_ihdr_file(2, 8);
    add(wrong_length, "bKGD", 5);
    walk_close_file(wrong_length);
    check_counters(run_walk(wrong_length, k_walk_defaults), 0, 1, 0);

    // After the first IDAT: malformed.
    auto after_idat = walk_ihdr_file(2, 8);
    png_builder_append_chunk(after_idat, "IDAT", k_one);
    add(after_idat, "bKGD", 6);
    png_builder_append_chunk(after_idat, "IEND", {});
    check_counters(run_walk(after_idat, k_walk_defaults), 0, 1, 0);

    // Once only: the second one is malformed.
    auto twice = walk_ihdr_file(2, 8);
    add(twice, "bKGD", 6);
    add(twice, "bKGD", 6);
    walk_close_file(twice);
    check_counters(run_walk(twice, k_walk_defaults), 0, 1, 0);

    // Indexed: 1 byte, an index below the entries of the PLTE. With 2 entries, index 1 is kept,
    // index 2 is not.
    auto index_inside = walk_ihdr_file(3, 8);
    png_builder_append_chunk(index_inside, "PLTE", png_bytes(std::size_t{2} * 3U, std::byte{0}));
    png_builder_append_chunk(index_inside, "bKGD", std::array<std::byte, 1>{std::byte{1}});
    walk_close_file(index_inside);
    check_counters(run_walk(index_inside, k_walk_defaults), 0, 0, 0);

    auto index_past = walk_ihdr_file(3, 8);
    png_builder_append_chunk(index_past, "PLTE", png_bytes(std::size_t{2} * 3U, std::byte{0}));
    png_builder_append_chunk(index_past, "bKGD", std::array<std::byte, 1>{std::byte{2}});
    walk_close_file(index_past);
    check_counters(run_walk(index_past, k_walk_defaults), 0, 1, 0);

    // Indexed with bKGD before the PLTE: the file has a palette, so the bKGD belongs after it, and
    // is dropped.
    auto before_plte = walk_ihdr_file(3, 8);
    png_builder_append_chunk(before_plte, "bKGD", std::array<std::byte, 1>{std::byte{0}});
    png_builder_append_chunk(before_plte, "PLTE", png_bytes(std::size_t{2} * 3U, std::byte{0}));
    walk_close_file(before_plte);
    check_counters(run_walk(before_plte, k_walk_defaults), 0, 1, 0);
}

// P-78: the pHYs rules (PNG 3 section 11.3.4.3): before the IDAT, once, 9 bytes, unit 0 or 1.
GLINTFX_TEST(phys_rules_broken_once) {
    auto metre = walk_ihdr_file(2, 8);
    png_bytes phys(9, std::byte{0});
    phys[8] = std::byte{1};
    png_builder_append_chunk(metre, "pHYs", phys);
    walk_close_file(metre);
    const auto ok = run_walk(metre, k_walk_defaults);
    check_counters(ok, 0, 0, 0);
    GLINTFX_CHECK(ok.state.collected.has_physical_dimensions);

    // Unit 2: malformed, and the pHYs is not kept.
    auto unit_two = walk_ihdr_file(2, 8);
    png_bytes bad_unit(9, std::byte{0});
    bad_unit[8] = std::byte{2};
    png_builder_append_chunk(unit_two, "pHYs", bad_unit);
    walk_close_file(unit_two);
    const auto dropped = run_walk(unit_two, k_walk_defaults);
    check_counters(dropped, 0, 1, 0);
    GLINTFX_CHECK(!dropped.state.collected.has_physical_dimensions);

    // 8 bytes: malformed.
    auto short_phys = walk_ihdr_file(2, 8);
    add(short_phys, "pHYs", 8);
    walk_close_file(short_phys);
    check_counters(run_walk(short_phys, k_walk_defaults), 0, 1, 0);

    // After the first IDAT: malformed (before the IDAT only, PNG 3 section 11.3.4.3).
    auto after_idat = walk_ihdr_file(2, 8);
    png_builder_append_chunk(after_idat, "IDAT", k_one);
    png_builder_append_chunk(after_idat, "pHYs", png_bytes(9, std::byte{0}));
    png_builder_append_chunk(after_idat, "IEND", {});
    check_counters(run_walk(after_idat, k_walk_defaults), 0, 1, 0);

    // Twice: the second one is malformed, the first one stays kept.
    auto twice = walk_ihdr_file(2, 8);
    png_builder_append_chunk(twice, "pHYs", png_bytes(9, std::byte{0}));
    png_builder_append_chunk(twice, "pHYs", png_bytes(9, std::byte{0}));
    walk_close_file(twice);
    const auto twice_result = run_walk(twice, k_walk_defaults);
    check_counters(twice_result, 0, 1, 0);
    GLINTFX_CHECK(twice_result.state.collected.has_physical_dimensions);

    // Unit 0 with zero pixels: kept as stored, 0 included (no rule against it).
    auto zero_unknown = walk_ihdr_file(2, 8);
    png_builder_append_chunk(zero_unknown, "pHYs", png_bytes(9, std::byte{0}));
    walk_close_file(zero_unknown);
    const auto zero_ok = run_walk(zero_unknown, k_walk_defaults);
    check_counters(zero_ok, 0, 0, 0);
    GLINTFX_CHECK(zero_ok.state.collected.has_physical_dimensions);
    GLINTFX_CHECK_EQ(zero_ok.state.collected.physical_dimensions.pixels_per_unit_x, 0U);
}

// P-85: the fcTL after the first IDAT, only after a kept acTL: 26 bytes, dispose 0 to 2, blend 0 or
// 1, and the frame inside the IHDR, summed without wrapping (I-4).
GLINTFX_TEST(fctl_after_first_idat_rules_broken_once) {
    const auto with_actl = [] {
        auto file = walk_ihdr_file(2, 8, 4, 4);
        png_builder_append_chunk(file, "acTL", walk_actl_data(2));
        png_builder_append_chunk(file, "IDAT", k_one);
        return file;
    };

    auto valid = with_actl();
    png_builder_append_chunk(valid, "fcTL", walk_fctl_data(1, 4, 4, 0, 0, 0, 0));
    png_builder_append_chunk(valid, "IEND", {});
    check_counters(run_walk(valid, k_walk_defaults), 0, 0, 1);

    auto too_wide = with_actl();
    png_builder_append_chunk(too_wide, "fcTL", walk_fctl_data(1, 4, 4, 1, 0, 0, 0));
    png_builder_append_chunk(too_wide, "IEND", {});
    check_counters(run_walk(too_wide, k_walk_defaults), 0, 1, 0);

    // A frame offset near 2^32 that would wrap when added to the width: malformed (I-4).
    auto wraps = with_actl();
    png_builder_append_chunk(wraps, "fcTL", walk_fctl_data(1, 1, 1, 0xFFFFFFFFU, 0, 0, 0));
    png_builder_append_chunk(wraps, "IEND", {});
    check_counters(run_walk(wraps, k_walk_defaults), 0, 1, 0);

    auto bad_dispose = with_actl();
    png_builder_append_chunk(bad_dispose, "fcTL", walk_fctl_data(1, 4, 4, 0, 0, 3, 0));
    png_builder_append_chunk(bad_dispose, "IEND", {});
    check_counters(run_walk(bad_dispose, k_walk_defaults), 0, 1, 0);

    auto bad_blend = with_actl();
    png_builder_append_chunk(bad_blend, "fcTL", walk_fctl_data(1, 4, 4, 0, 0, 0, 2));
    png_builder_append_chunk(bad_blend, "IEND", {});
    check_counters(run_walk(bad_blend, k_walk_defaults), 0, 1, 0);

    // Without a kept acTL, an fcTL after the first IDAT is malformed.
    auto no_actl = walk_ihdr_file(2, 8, 4, 4);
    png_builder_append_chunk(no_actl, "IDAT", k_one);
    png_builder_append_chunk(no_actl, "fcTL", walk_fctl_data(1, 4, 4, 0, 0, 0, 0));
    png_builder_append_chunk(no_actl, "IEND", {});
    check_counters(run_walk(no_actl, k_walk_defaults), 0, 1, 0);
}

// P-86: the fdAT rules: only after the first IDAT and after a kept acTL, at least 4 bytes.
GLINTFX_TEST(fdat_rules_broken_once) {
    const auto with_actl = [] {
        auto file = walk_ihdr_file(2, 8);
        png_builder_append_chunk(file, "acTL", walk_actl_data(2));
        png_builder_append_chunk(file, "IDAT", k_one);
        return file;
    };

    auto valid = with_actl();
    add(valid, "fdAT", 4);
    png_builder_append_chunk(valid, "IEND", {});
    check_counters(run_walk(valid, k_walk_defaults), 0, 0, 1);

    auto three = with_actl();
    add(three, "fdAT", 3);
    png_builder_append_chunk(three, "IEND", {});
    check_counters(run_walk(three, k_walk_defaults), 0, 1, 0);

    auto before_idat = walk_ihdr_file(2, 8);
    png_builder_append_chunk(before_idat, "acTL", walk_actl_data(2));
    add(before_idat, "fdAT", 4);
    walk_close_file(before_idat);
    check_counters(run_walk(before_idat, k_walk_defaults), 0, 1, 0);

    auto no_actl = walk_ihdr_file(2, 8);
    png_builder_append_chunk(no_actl, "IDAT", k_one);
    add(no_actl, "fdAT", 4);
    png_builder_append_chunk(no_actl, "IEND", {});
    check_counters(run_walk(no_actl, k_walk_defaults), 0, 1, 0);
}

// P-87: a valid fcTL and a valid fdAT after the first IDAT count in not-read; a broken one counts
// in malformed.
GLINTFX_TEST(valid_frame_chunks_counted_as_not_read) {
    auto file = walk_ihdr_file(2, 8, 4, 4);
    png_builder_append_chunk(file, "acTL", walk_actl_data(2));
    png_builder_append_chunk(file, "IDAT", k_one);
    png_builder_append_chunk(file, "fcTL", walk_fctl_data(1, 4, 4, 0, 0, 0, 0));
    add(file, "fdAT", 8);
    png_builder_append_chunk(file, "IEND", {});
    check_counters(run_walk(file, k_walk_defaults), 0, 0, 2);

    // The same file with a 3-byte fdAT in place of the valid one: it is malformed, and not counted
    // as read.
    auto broken = walk_ihdr_file(2, 8, 4, 4);
    png_builder_append_chunk(broken, "acTL", walk_actl_data(2));
    png_builder_append_chunk(broken, "IDAT", k_one);
    png_builder_append_chunk(broken, "fcTL", walk_fctl_data(1, 4, 4, 0, 0, 0, 0));
    add(broken, "fdAT", 3);
    png_builder_append_chunk(broken, "IEND", {});
    check_counters(run_walk(broken, k_walk_defaults), 0, 1, 1);
}

// P-88: the sequence numbers of fcTL and fdAT, and the frame count of acTL, are NOT checked (a
// declared limit).
GLINTFX_TEST(frame_sequence_and_count_not_checked) {
    auto right = walk_ihdr_file(2, 8, 4, 4);
    png_builder_append_chunk(right, "acTL", walk_actl_data(2));
    png_builder_append_chunk(right, "IDAT", k_one);
    png_builder_append_chunk(right, "fcTL", walk_fctl_data(1, 4, 4, 0, 0, 0, 0));
    png_builder_append_chunk(right, "IEND", {});

    // Wrong sequence numbers and a frame count that the frames do not match: the same answer.
    auto wrong = walk_ihdr_file(2, 8, 4, 4);
    png_builder_append_chunk(wrong, "acTL", walk_actl_data(7));
    png_builder_append_chunk(wrong, "IDAT", k_one);
    png_builder_append_chunk(wrong, "fcTL", walk_fctl_data(99, 4, 4, 0, 0, 0, 0));
    png_builder_append_chunk(wrong, "IEND", {});

    const auto a = run_walk(right, k_walk_defaults);
    const auto b = run_walk(wrong, k_walk_defaults);
    check_counters(a, 0, 0, 1);
    check_counters(b, 0, 0, 1);
    GLINTFX_CHECK_EQ(a.state.collected.animation_frame_count, 2U);
    GLINTFX_CHECK_EQ(b.state.collected.animation_frame_count, 7U);
}
