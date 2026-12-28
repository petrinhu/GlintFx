// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <string_view>

#include "glintfx/image/png_color.hpp"
#include "image/png_colour_decide.hpp"

#include "harness/check.hpp"
#include "harness/png_chunk_builder.hpp"
#include "harness/png_walk_run.hpp"
#include "harness/test_registry.hpp"

// png_color_test.cpp - IMG-PNG-CHUNKS, the colour chunks (image/png_color.hpp, PNG 3 section 11.3.2
// and section 4.3). Expected values are written here from the rules and the tables, never read back
// from the walk. The deciding-chunk codes and the interpretation codes are the internal numbers of
// image/png_colour_decide.hpp: 0 none, 1 cICP, 2 iCCP, 3 sRGB, 4 cHRM and gAMA; interpretation 0
// assumed sRGB, 1 declared sRGB, 2 linear, 3 other.

namespace {

using glintfx::image::detail::png_decide_colour;
using glintfx::test_support::check_counters;
using glintfx::test_support::k_walk_defaults;
using glintfx::test_support::png_builder_append_chunk;
using glintfx::test_support::png_builder_put_be32;
using glintfx::test_support::png_bytes;
using glintfx::test_support::run_walk;
using glintfx::test_support::walk_close_file;
using glintfx::test_support::walk_ihdr_file;

constexpr std::uint8_t k_cicp = 1;
constexpr std::uint8_t k_iccp = 2;
constexpr std::uint8_t k_srgb = 3;
constexpr std::uint8_t k_chrm_gama = 4;

constexpr std::uint8_t k_assumed = 0;
constexpr std::uint8_t k_declared = 1;
constexpr std::uint8_t k_linear = 2;
constexpr std::uint8_t k_other = 3;

png_bytes cicp(std::uint8_t primaries, std::uint8_t transfer, std::uint8_t matrix,
               std::uint8_t range) {
    return png_bytes{std::byte{primaries}, std::byte{transfer}, std::byte{matrix},
                     std::byte{range}};
}

png_bytes gama(std::uint32_t value) {
    png_bytes data;
    png_builder_put_be32(data, value);
    return data;
}

png_bytes chrm(std::uint32_t first) {
    png_bytes data;
    for (std::uint32_t index = 0; index < 8; ++index) {
        png_builder_put_be32(data, first + index);
    }
    return data;
}

// An iCCP: the name, a zero byte, compression method 0, then the profile bytes.
png_bytes iccp(std::string_view name, std::size_t profile_bytes) {
    png_bytes data;
    for (const char letter : name) {
        data.push_back(std::byte{static_cast<std::uint8_t>(letter)});
    }
    data.push_back(std::byte{0});
    data.push_back(std::byte{0});
    data.insert(data.end(), profile_bytes, std::byte{0x78});
    return data;
}

// A file with an IHDR of `color_type` and `depth`, then the chunks, then the IDAT and IEND.
struct chunk {
    const char *type{nullptr};
    png_bytes data;
};

png_bytes colour_file(std::uint8_t color_type, std::uint8_t depth,
                      std::initializer_list<chunk> chunks) {
    auto file = walk_ihdr_file(color_type, depth);
    for (const chunk &item : chunks) {
        png_builder_append_chunk(file, item.type, item.data);
    }
    walk_close_file(file);
    return file;
}

// A big-endian 16-bit value, the way the file stores the mastering primaries.
void put_be16(png_bytes &out, std::uint16_t value) {
    out.push_back(std::byte{static_cast<std::uint8_t>(value >> 8)});
    out.push_back(std::byte{static_cast<std::uint8_t>(value & 0xFFU)});
}

// An mDCV as the file writes it (PNG 3 section 11.3.2.7): red, green, blue and white point, each
// x then y times 50000, then the maximum and minimum luminance times 10000. Values from the
// generator's bytes, not from the decoder.
png_bytes mdcv_bytes() {
    png_bytes data;
    for (const std::uint16_t value :
         {std::uint16_t{35400}, std::uint16_t{14600}, std::uint16_t{8500}, std::uint16_t{39850},
          std::uint16_t{6550}, std::uint16_t{2300}, std::uint16_t{15635}, std::uint16_t{16450}}) {
        put_be16(data, value);
    }
    png_builder_put_be32(data, 10000000U);
    png_builder_put_be32(data, 50U);
    return data;
}

// A cLLI as the file writes it: the maximum and the frame-average light level times 10000.
png_bytes clli_bytes() {
    png_bytes data;
    png_builder_put_be32(data, 10000000U);
    png_builder_put_be32(data, 4000000U);
    return data;
}

} // namespace

// The layout of gltfx_png_color is the contract (image/png_color.hpp): fields are only added at the
// end. These offsets are derived by hand from the alignment rules (x86-64, the C.1 method), not
// read back from the build. The premise is a 64-bit target, as in the header.
static_assert(sizeof(void *) == 8, "the layout pins of gltfx_png_color assume a 64-bit target");

// P-60: the layout of gltfx_png_color, field by field, and of the nested structs it holds.
GLINTFX_TEST(colour_layout_pinned) {
    using color = glintfx::image::gltfx_png_color;
    GLINTFX_CHECK_EQ(offsetof(color, deciding_chunk), std::size_t{0});
    GLINTFX_CHECK_EQ(offsetof(color, interpretation), std::size_t{1});
    GLINTFX_CHECK_EQ(offsetof(color, has_cicp), std::size_t{2});
    GLINTFX_CHECK_EQ(offsetof(color, cicp), std::size_t{3});
    GLINTFX_CHECK_EQ(offsetof(color, has_iccp), std::size_t{7});
    GLINTFX_CHECK_EQ(offsetof(color, iccp), std::size_t{8});
    GLINTFX_CHECK_EQ(offsetof(color, has_srgb), std::size_t{40});
    GLINTFX_CHECK_EQ(offsetof(color, srgb_rendering_intent), std::size_t{41});
    GLINTFX_CHECK_EQ(offsetof(color, has_gama), std::size_t{42});
    GLINTFX_CHECK_EQ(offsetof(color, gamma_times_100000), std::size_t{44});
    GLINTFX_CHECK_EQ(offsetof(color, has_chrm), std::size_t{48});
    GLINTFX_CHECK_EQ(offsetof(color, chromaticities), std::size_t{52});
    GLINTFX_CHECK_EQ(offsetof(color, has_sbit), std::size_t{84});
    GLINTFX_CHECK_EQ(offsetof(color, significant_bits), std::size_t{85});
    GLINTFX_CHECK_EQ(offsetof(color, has_mdcv), std::size_t{90});
    GLINTFX_CHECK_EQ(offsetof(color, mastering_display), std::size_t{92});
    GLINTFX_CHECK_EQ(offsetof(color, has_clli), std::size_t{116});
    GLINTFX_CHECK_EQ(offsetof(color, content_light_level), std::size_t{120});
    GLINTFX_CHECK_EQ(sizeof(color), std::size_t{128});
    GLINTFX_CHECK_EQ(sizeof(glintfx::image::gltfx_png_cicp), std::size_t{4});
    GLINTFX_CHECK_EQ(sizeof(glintfx::image::gltfx_png_iccp), std::size_t{32});
    GLINTFX_CHECK_EQ(sizeof(glintfx::image::gltfx_png_chromaticities), std::size_t{32});
    GLINTFX_CHECK_EQ(sizeof(glintfx::image::gltfx_png_significant_bits), std::size_t{5});
    GLINTFX_CHECK_EQ(sizeof(glintfx::image::gltfx_png_mastering_display), std::size_t{24});
    GLINTFX_CHECK_EQ(sizeof(glintfx::image::gltfx_png_content_light_level), std::size_t{8});
}

// P-81: an mDCV with no cICP kept before the first IDAT is dropped, and a cICP dropped by its own
// rule takes the mDCV with it. Read through the public reader.
GLINTFX_TEST(mdcv_without_kept_cicp_dropped) {
    const auto alone =
        glintfx::image::gltfx_png_read_color(colour_file(2, 8, {{"mDCV", mdcv_bytes()}}));
    GLINTFX_CHECK(alone.has_value());
    GLINTFX_CHECK(!alone.value().has_mdcv);

    const auto with_cicp = glintfx::image::gltfx_png_read_color(
        colour_file(2, 8, {{"cICP", cicp(1, 13, 0, 1)}, {"mDCV", mdcv_bytes()}}));
    GLINTFX_CHECK(with_cicp.has_value());
    GLINTFX_CHECK(with_cicp.value().has_mdcv);

    const auto cicp_broken = glintfx::image::gltfx_png_read_color(
        colour_file(2, 8, {{"cICP", cicp(1, 13, 1, 1)}, {"mDCV", mdcv_bytes()}}));
    GLINTFX_CHECK(cicp_broken.has_value());
    GLINTFX_CHECK(!cicp_broken.value().has_cicp);
    GLINTFX_CHECK(!cicp_broken.value().has_mdcv);
}

// P-83: sBIT, mDCV and cLLI are read back as stored, and an absent one reads as zero. Through the
// public reader: the values are the ones the generator wrote.
GLINTFX_TEST(sbit_mdcv_clli_read_back) {
    const auto result = glintfx::image::gltfx_png_read_color(
        colour_file(2, 8,
                    {{"cICP", cicp(1, 13, 0, 1)},
                     {"sBIT", png_bytes{std::byte{8}, std::byte{7}, std::byte{6}}},
                     {"mDCV", mdcv_bytes()},
                     {"cLLI", clli_bytes()}}));
    GLINTFX_CHECK(result.has_value());
    if (!result.has_value()) {
        return;
    }
    const auto &color = result.value();
    GLINTFX_CHECK(color.has_sbit);
    GLINTFX_CHECK_EQ(color.significant_bits.red, std::uint8_t{8});
    GLINTFX_CHECK_EQ(color.significant_bits.green, std::uint8_t{7});
    GLINTFX_CHECK_EQ(color.significant_bits.blue, std::uint8_t{6});
    GLINTFX_CHECK_EQ(color.significant_bits.alpha, std::uint8_t{0});
    GLINTFX_CHECK(color.has_mdcv);
    GLINTFX_CHECK_EQ(color.mastering_display.red_x_times_50000, std::uint16_t{35400});
    GLINTFX_CHECK_EQ(color.mastering_display.white_point_y_times_50000, std::uint16_t{16450});
    GLINTFX_CHECK_EQ(color.mastering_display.max_luminance_times_10000, std::uint32_t{10000000});
    GLINTFX_CHECK_EQ(color.mastering_display.min_luminance_times_10000, std::uint32_t{50});
    GLINTFX_CHECK(color.has_clli);
    GLINTFX_CHECK_EQ(color.content_light_level.max_content_light_level_times_10000,
                     std::uint32_t{10000000});
    GLINTFX_CHECK_EQ(color.content_light_level.max_frame_average_light_level_times_10000,
                     std::uint32_t{4000000});

    const auto bare = glintfx::image::gltfx_png_read_color(colour_file(2, 8, {}));
    GLINTFX_CHECK(bare.has_value());
    GLINTFX_CHECK(!bare.value().has_sbit);
    GLINTFX_CHECK_EQ(bare.value().significant_bits.red, std::uint8_t{0});
    GLINTFX_CHECK_EQ(bare.value().mastering_display.max_luminance_times_10000, std::uint32_t{0});
}

// P-56: the colour chunk of lower priority number decides (PNG 3 section 4.3): cICP 1, iCCP 2, sRGB
// 3, then cHRM and gAMA together 4. The others stay readable and decide nothing.
GLINTFX_TEST(deciding_chunk_by_priority) {
    const auto all = colour_file(2, 8,
                                 {{"cICP", cicp(1, 13, 0, 1)},
                                  {"iCCP", iccp("ICC", 4)},
                                  {"sRGB", png_bytes{std::byte{0}}},
                                  {"gAMA", gama(45455)},
                                  {"cHRM", chrm(1)}});
    const auto a = run_walk(all, k_walk_defaults);
    check_counters(a, 0, 0, 0);
    GLINTFX_CHECK_EQ(png_decide_colour(a.state.collected.colour).deciding, k_cicp);

    const auto no_cicp =
        colour_file(2, 8, {{"iCCP", iccp("ICC", 4)}, {"sRGB", png_bytes{std::byte{0}}}});
    GLINTFX_CHECK_EQ(
        png_decide_colour(run_walk(no_cicp, k_walk_defaults).state.collected.colour).deciding,
        k_iccp);

    const auto srgb_gama =
        colour_file(2, 8, {{"sRGB", png_bytes{std::byte{0}}}, {"gAMA", gama(45455)}});
    GLINTFX_CHECK_EQ(
        png_decide_colour(run_walk(srgb_gama, k_walk_defaults).state.collected.colour).deciding,
        k_srgb);

    const auto chrm_only = colour_file(2, 8, {{"cHRM", chrm(1)}});
    GLINTFX_CHECK_EQ(
        png_decide_colour(run_walk(chrm_only, k_walk_defaults).state.collected.colour).deciding,
        k_chrm_gama);
}

// P-59: the interpretation of each deciding chunk, from the table of the decision D-W8-1880 and
// D-WP1-0037.
GLINTFX_TEST(interpretation_of_each_deciding_chunk) {
    // sRGB decides: declared sRGB.
    const auto srgb = colour_file(2, 8, {{"sRGB", png_bytes{std::byte{0}}}});
    GLINTFX_CHECK_EQ(
        png_decide_colour(run_walk(srgb, k_walk_defaults).state.collected.colour).interpretation,
        k_declared);

    // cICP with the sRGB code points (primaries 1, transfer 13, matrix 0, full range 1): declared
    // sRGB.
    const auto cicp_srgb = colour_file(2, 8, {{"cICP", cicp(1, 13, 0, 1)}});
    GLINTFX_CHECK_EQ(png_decide_colour(run_walk(cicp_srgb, k_walk_defaults).state.collected.colour)
                         .interpretation,
                     k_declared);

    // cICP with transfer 8 (linear): linear.
    const auto cicp_linear = colour_file(2, 8, {{"cICP", cicp(9, 8, 0, 1)}});
    GLINTFX_CHECK_EQ(
        png_decide_colour(run_walk(cicp_linear, k_walk_defaults).state.collected.colour)
            .interpretation,
        k_linear);

    // cICP with other code points: other.
    const auto cicp_other = colour_file(2, 8, {{"cICP", cicp(9, 16, 0, 1)}});
    GLINTFX_CHECK_EQ(png_decide_colour(run_walk(cicp_other, k_walk_defaults).state.collected.colour)
                         .interpretation,
                     k_other);

    // cHRM and gAMA 100000 decide together: linear. cHRM alone: other. gAMA with another value:
    // other.
    const auto linear = colour_file(2, 8, {{"cHRM", chrm(1)}, {"gAMA", gama(100000)}});
    GLINTFX_CHECK_EQ(
        png_decide_colour(run_walk(linear, k_walk_defaults).state.collected.colour).interpretation,
        k_linear);
    const auto chrm_alone = colour_file(2, 8, {{"cHRM", chrm(1)}});
    GLINTFX_CHECK_EQ(png_decide_colour(run_walk(chrm_alone, k_walk_defaults).state.collected.colour)
                         .interpretation,
                     k_other);
    const auto gama_other = colour_file(2, 8, {{"cHRM", chrm(1)}, {"gAMA", gama(45455)}});
    GLINTFX_CHECK_EQ(png_decide_colour(run_walk(gama_other, k_walk_defaults).state.collected.colour)
                         .interpretation,
                     k_other);

    // No colour chunk: sRGB is assumed (PNG 3 section 6.1 names no default; this library reads it
    // as sRGB).
    const auto none = colour_file(2, 8, {});
    GLINTFX_CHECK_EQ(
        png_decide_colour(run_walk(none, k_walk_defaults).state.collected.colour).interpretation,
        k_assumed);
}

// P-57: each rule of the colour chunks, broken once, dropped and counted; the file without the
// defect is the same file with the defect removed.
GLINTFX_TEST(each_colour_rule_broken_once) {
    // cICP matrix coefficients other than 0: malformed.
    check_counters(run_walk(colour_file(2, 8, {{"cICP", cicp(1, 13, 1, 1)}}), k_walk_defaults), 0,
                   1, 0);
    // cICP video full range flag 2: malformed.
    check_counters(run_walk(colour_file(2, 8, {{"cICP", cicp(1, 13, 0, 2)}}), k_walk_defaults), 0,
                   1, 0);
    // sRGB rendering intent 4: malformed.
    check_counters(
        run_walk(colour_file(2, 8, {{"sRGB", png_bytes{std::byte{4}}}}), k_walk_defaults), 0, 1, 0);
    // A colour chunk after the PLTE, even in truecolour: dropped.
    auto after_plte = walk_ihdr_file(2, 8);
    png_builder_append_chunk(after_plte, "PLTE", png_bytes(3, std::byte{0}));
    png_builder_append_chunk(after_plte, "gAMA", gama(45455));
    walk_close_file(after_plte);
    check_counters(run_walk(after_plte, k_walk_defaults), 0, 1, 0);
    // gAMA kept, a second gAMA: malformed (once only).
    check_counters(
        run_walk(colour_file(2, 8, {{"gAMA", gama(1)}, {"gAMA", gama(2)}}), k_walk_defaults), 0, 1,
        0);
    // iCCP name with a leading space: malformed.
    check_counters(run_walk(colour_file(2, 8, {{"iCCP", iccp(" ICC", 1)}}), k_walk_defaults), 0, 1,
                   0);
    // cLLI of zero is kept as stored (the lower side).
    check_counters(
        run_walk(colour_file(2, 8, {{"cLLI", png_bytes(8, std::byte{0})}}), k_walk_defaults), 0, 0,
        0);
}

// P-58: the iCCP name and the profile are views into the file (no decompression); a name of 80
// bytes is refused.
GLINTFX_TEST(iccp_views_point_into_the_file) {
    const auto file = colour_file(2, 8, {{"iCCP", iccp("ICC", 6)}});
    const auto result = run_walk(file, k_walk_defaults);
    check_counters(result, 0, 0, 0);
    const auto &iccp_data = result.state.collected.colour.iccp;
    GLINTFX_CHECK(result.state.collected.colour.has_iccp);
    GLINTFX_CHECK(iccp_data.profile_name == "ICC");
    GLINTFX_CHECK_EQ(iccp_data.compressed_profile.size(), std::size_t{6});
    // Exact places, from the layout: signature 8 bytes, IHDR 25 bytes, so iCCP starts at 33 and its
    // data at 41 (the name), with the zero byte at 44, the method at 45 and the profile at 46.
    GLINTFX_CHECK(iccp_data.profile_name.data() ==
                  reinterpret_cast<const char *>(file.data() + 41));
    GLINTFX_CHECK(iccp_data.compressed_profile.data() == file.data() + 46);

    // A name of 80 bytes: refused as malformed (the name is 1 to 79 bytes).
    const std::string long_name(80, 'A');
    check_counters(run_walk(colour_file(2, 8, {{"iCCP", iccp(long_name, 1)}}), k_walk_defaults), 0,
                   1, 0);
}

// P-60 and P-83: the fields of each colour chunk as the file stores them, and zero when absent.
GLINTFX_TEST(colour_fields_as_stored_and_zero_when_absent) {
    const auto file = colour_file(2, 8, {{"cHRM", chrm(100)}, {"gAMA", gama(45455)}});
    const auto result = run_walk(file, k_walk_defaults);
    check_counters(result, 0, 0, 0);
    const auto &colour = result.state.collected.colour;
    GLINTFX_CHECK(colour.has_chrm);
    GLINTFX_CHECK_EQ(colour.chrm.white_point_x, 100U);
    GLINTFX_CHECK_EQ(colour.chrm.blue_y, 107U);
    GLINTFX_CHECK_EQ(colour.gamma, 45455U);
    GLINTFX_CHECK(!colour.has_cicp);
    GLINTFX_CHECK_EQ(colour.cicp.color_primaries, 0);
}

// P-80 and P-83: the sBIT rules and its values as stored, the mDCV and cLLI values read back.
GLINTFX_TEST(sbit_mdcv_clli_rules_broken_once) {
    // sBIT of truecolour: 3 bytes, each from 1 to the depth 8. Zero is malformed, depth plus one is
    // malformed.
    const auto good =
        colour_file(2, 8, {{"sBIT", png_bytes{std::byte{8}, std::byte{5}, std::byte{1}}}});
    const auto kept = run_walk(good, k_walk_defaults);
    check_counters(kept, 0, 0, 0);
    GLINTFX_CHECK(kept.state.collected.colour.has_sbit);
    // The bytes are red, green and blue, in that order (PNG 3 section 11.3.2.4).
    GLINTFX_CHECK_EQ(kept.state.collected.colour.sbit.red, 8);
    GLINTFX_CHECK_EQ(kept.state.collected.colour.sbit.green, 5);
    GLINTFX_CHECK_EQ(kept.state.collected.colour.sbit.blue, 1);
    check_counters(
        run_walk(colour_file(2, 8, {{"sBIT", png_bytes{std::byte{0}, std::byte{5}, std::byte{1}}}}),
                 k_walk_defaults),
        0, 1, 0);
    check_counters(
        run_walk(colour_file(2, 8, {{"sBIT", png_bytes{std::byte{9}, std::byte{5}, std::byte{1}}}}),
                 k_walk_defaults),
        0, 1, 0);
    // Indexed at bit depth 4: the sample depth is still 8 (PNG 3 section 11.3.2.4), so 8 is kept
    // and 9 is malformed. A rule that used the bit depth would refuse the 8 instead. sBIT is a
    // colour chunk: it must come before PLTE (image/png_color.hpp), so it goes first here.
    check_counters(
        run_walk(colour_file(3, 4,
                             {{"sBIT", png_bytes{std::byte{8}, std::byte{8}, std::byte{8}}},
                              {"PLTE", png_bytes(3, std::byte{0})}}),
                 k_walk_defaults),
        0, 0, 0);
    check_counters(
        run_walk(colour_file(3, 4,
                             {{"sBIT", png_bytes{std::byte{9}, std::byte{8}, std::byte{8}}},
                              {"PLTE", png_bytes(3, std::byte{0})}}),
                 k_walk_defaults),
        0, 1, 0);

    // mDCV with no cICP kept before the first IDAT is dropped (PNG 3 section 11.3.2.7).
    const auto mdcv_alone = colour_file(2, 8, {{"mDCV", png_bytes(24, std::byte{0})}});
    const auto dropped = run_walk(mdcv_alone, k_walk_defaults);
    check_counters(dropped, 0, 1, 0);
    GLINTFX_CHECK(!dropped.state.collected.colour.has_mdcv);

    // With a valid cICP kept, the same mDCV is kept.
    const auto with_cicp =
        colour_file(2, 8, {{"cICP", cicp(1, 13, 0, 1)}, {"mDCV", png_bytes(24, std::byte{0})}});
    const auto kept_mdcv = run_walk(with_cicp, k_walk_defaults);
    check_counters(kept_mdcv, 0, 0, 0);
    GLINTFX_CHECK(kept_mdcv.state.collected.colour.has_mdcv);

    // A cICP dropped by its own rule takes the mDCV with it: two drops, one for each chunk.
    const auto cicp_broken =
        colour_file(2, 8, {{"cICP", cicp(1, 13, 1, 1)}, {"mDCV", png_bytes(24, std::byte{0})}});
    check_counters(run_walk(cicp_broken, k_walk_defaults), 0, 2, 0);

    // cLLI of zero is kept as stored (PNG 3 section 11.3.2.8: zero means unknown, and is still a
    // value).
    const auto clli_zero = colour_file(2, 8, {{"cLLI", png_bytes(8, std::byte{0})}});
    const auto zero_result = run_walk(clli_zero, k_walk_defaults);
    check_counters(zero_result, 0, 0, 0);
    GLINTFX_CHECK(zero_result.state.collected.colour.has_clli);
    GLINTFX_CHECK_EQ(zero_result.state.collected.colour.clli.max_content_light_level, 0U);
}

// P-82: sBIT, mDCV and cLLI decide nothing: the same deciding chunk and interpretation with and
// without them.
GLINTFX_TEST(sbit_mdcv_clli_decide_nothing) {
    const auto plain = colour_file(2, 8, {{"sRGB", png_bytes{std::byte{0}}}});
    const auto dressed = colour_file(2, 8,
                                     {{"sBIT", png_bytes{std::byte{8}, std::byte{8}, std::byte{8}}},
                                      {"sRGB", png_bytes{std::byte{0}}},
                                      {"cLLI", png_bytes(8, std::byte{0})}});
    const auto a = png_decide_colour(run_walk(plain, k_walk_defaults).state.collected.colour);
    const auto b = png_decide_colour(run_walk(dressed, k_walk_defaults).state.collected.colour);
    GLINTFX_CHECK_EQ(a.deciding, b.deciding);
    GLINTFX_CHECK_EQ(a.interpretation, b.interpretation);
}
