// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>

#include "image/png_collected.hpp"

#include "harness/check.hpp"
#include "harness/png_chunk_builder.hpp"
#include "harness/png_walk_run.hpp"
#include "harness/test_registry.hpp"

// png_text_test.cpp - IMG-PNG-CHUNKS, the text chunks (image/png_text.hpp, PNG 3 section 11.3.3).
// The expected values are written here from the rules: a keyword of 1 to 79 printable Latin-1 bytes
// or spaces, with no space at either end and no two in a row, then a zero byte. Text is handed over
// as the file stores it; nothing is decompressed (CVE-2011-3026 family).

namespace {

using glintfx::image::detail::png_text_item;
using glintfx::test_support::check_counters;
using glintfx::test_support::k_walk_defaults;
using glintfx::test_support::png_builder_append_chunk;
using glintfx::test_support::png_bytes;
using glintfx::test_support::run_walk;
using glintfx::test_support::walk_close_file;
using glintfx::test_support::walk_ihdr_file;

png_bytes bytes_of(std::string_view text) {
    png_bytes out;
    for (const char letter : text) {
        out.push_back(std::byte{static_cast<std::uint8_t>(letter)});
    }
    return out;
}

// A tEXt: keyword, zero, text.
png_bytes text_chunk(std::string_view keyword, std::string_view text) {
    auto data = bytes_of(keyword);
    data.push_back(std::byte{0});
    const auto body = bytes_of(text);
    data.reserve(data.size() + body.size());
    for (const std::byte byte : body) {
        data.push_back(byte);
    }
    return data;
}

// A file of an IHDR, one text chunk of `type` and `data`, then IDAT and IEND.
png_bytes text_file(const char *type, const png_bytes &data) {
    auto file = walk_ihdr_file(2, 8);
    png_builder_append_chunk(file, type, data);
    walk_close_file(file);
    return file;
}

// Keyword rules on a tEXt: the same chunk kept or refused by its keyword alone.
void check_keyword_kept(std::string_view keyword) {
    check_counters(run_walk(text_file("tEXt", text_chunk(keyword, "v"))), 0, 0, 0);
}

void check_keyword_refused(std::string_view keyword) {
    check_counters(run_walk(text_file("tEXt", text_chunk(keyword, "v"))), 0, 1, 0);
}

} // namespace

// P-89: each text rule broken once, dropped and counted; the good side of each rule is kept.
GLINTFX_TEST(each_text_rule_broken_once) {
    // Latin-1 printable boundaries: 0x20 to 0x7E and 0xA1 to 0xFF are kept; 0x1F, 0x7F and 0xA0 are
    // not.
    check_keyword_kept("a b");
    check_keyword_kept("a~b");
    check_keyword_kept("\xA1"
                       "x");
    check_keyword_kept("\xFF"
                       "x");
    check_keyword_refused("\x1F"
                          "x");
    check_keyword_refused("a\x7F"
                          "b");
    check_keyword_refused("\xA0"
                          "x");

    // Length: 1 to 79 bytes kept; 0 and 80 refused.
    check_keyword_kept(std::string(79, 'k'));
    check_keyword_refused(std::string(80, 'k'));
    check_keyword_refused("");

    // No space at either end, and no two spaces in a row.
    check_keyword_refused(" lead");
    check_keyword_refused("trail ");
    check_keyword_refused("two  spaces");

    // zTXt with compression method 1: malformed (method 0 is the only one).
    png_bytes ztxt_bad = bytes_of("k");
    ztxt_bad.push_back(std::byte{0});
    ztxt_bad.push_back(std::byte{1});
    ztxt_bad.push_back(std::byte{0x78});
    check_counters(run_walk(text_file("zTXt", ztxt_bad)), 0, 1, 0);

    // iTXt with compression flag 2: malformed. With method 1 (flag 0 or 1): malformed.
    const auto itxt = [](std::uint8_t flag, std::uint8_t method) {
        png_bytes data = bytes_of("k");
        data.push_back(std::byte{0});
        data.push_back(std::byte{flag});
        data.push_back(std::byte{method});
        for (const std::byte b :
             {std::byte{'e'}, std::byte{'n'}, std::byte{0}, std::byte{0}, std::byte{'t'}}) {
            data.push_back(b);
        }
        data.push_back(std::byte{'x'});
        return data;
    };
    check_counters(run_walk(text_file("iTXt", itxt(0, 0))), 0, 0, 0);
    check_counters(run_walk(text_file("iTXt", itxt(2, 0))), 0, 1, 0);
    check_counters(run_walk(text_file("iTXt", itxt(0, 1))), 0, 1, 0);
    check_counters(run_walk(text_file("iTXt", itxt(1, 1))), 0, 1, 0);

    // iTXt without the zero that ends the language tag: malformed.
    png_bytes no_language_zero = bytes_of("k");
    no_language_zero.push_back(std::byte{0});
    for (const std::byte b : {std::byte{0}, std::byte{0}, std::byte{'e'}, std::byte{'n'}}) {
        no_language_zero.push_back(b);
    }
    check_counters(run_walk(text_file("iTXt", no_language_zero)), 0, 1, 0);

    // A text chunk after IEND is never read, so it is neither kept nor counted.
    auto after_iend = walk_ihdr_file(2, 8);
    png_builder_append_chunk(after_iend, "IDAT", std::array<std::byte, 1>{std::byte{0}});
    png_builder_append_chunk(after_iend, "IEND", {});
    png_builder_append_chunk(after_iend, "tEXt", text_chunk("k", "v"));
    check_counters(run_walk(after_iend), 0, 0, 0);
}

// P-90: the count comes out even when `out` is shorter; the chunks are written in file order.
GLINTFX_TEST(count_then_fill_in_file_order) {
    auto file = walk_ihdr_file(2, 8);
    png_builder_append_chunk(file, "tEXt", text_chunk("first", "1"));
    png_builder_append_chunk(file, "tEXt", text_chunk("second", "2"));
    png_builder_append_chunk(file, "tEXt", text_chunk("third", "3"));
    walk_close_file(file);

    // Empty out: the count alone.
    const auto counted = run_walk(file, k_walk_defaults, {});
    check_counters(counted, 0, 0, 0);
    GLINTFX_CHECK_EQ(counted.state.text_count, std::size_t{3});

    // A short out: the count is still 3, and the first entry is the first chunk of the file.
    std::array<png_text_item, 1> short_out;
    const auto short_run = run_walk(file, k_walk_defaults, short_out);
    GLINTFX_CHECK_EQ(short_run.state.text_count, std::size_t{3});
    GLINTFX_CHECK(short_out[0].keyword == "first");

    // An out of the right size: all three, in file order.
    std::array<png_text_item, 3> full_out;
    const auto full = run_walk(file, k_walk_defaults, full_out);
    GLINTFX_CHECK_EQ(full.state.text_count, std::size_t{3});
    GLINTFX_CHECK(full_out[0].keyword == "first");
    GLINTFX_CHECK(full_out[1].keyword == "second");
    GLINTFX_CHECK(full_out[2].keyword == "third");
}

// P-91: each kind read back as stored; the zTXt and iTXt compressed text are the bytes of the file,
// undecoded.
GLINTFX_TEST(each_kind_read_back_as_stored) {
    auto file = walk_ihdr_file(2, 8);
    png_builder_append_chunk(file, "tEXt", text_chunk("Title", "Latin one"));
    png_bytes ztxt = bytes_of("Comment");
    ztxt.push_back(std::byte{0});
    ztxt.push_back(std::byte{0});
    for (const std::byte b : {std::byte{0x78}, std::byte{0x9C}, std::byte{0x03}}) {
        ztxt.push_back(b);
    }
    png_builder_append_chunk(file, "zTXt", ztxt);
    png_bytes itxt = bytes_of("Note");
    for (const std::byte b : {std::byte{0}, std::byte{1}, std::byte{0}}) {
        itxt.push_back(b);
    }
    for (const char letter : std::string_view("pt-br")) {
        itxt.push_back(std::byte{static_cast<std::uint8_t>(letter)});
    }
    itxt.push_back(std::byte{0});
    for (const char letter : std::string_view("Nota")) {
        itxt.push_back(std::byte{static_cast<std::uint8_t>(letter)});
    }
    itxt.push_back(std::byte{0});
    for (const std::byte b : {std::byte{0x78}, std::byte{0x9C}}) {
        itxt.push_back(b);
    }
    png_builder_append_chunk(file, "iTXt", itxt);
    walk_close_file(file);

    std::array<png_text_item, 3> out;
    const auto result = run_walk(file, k_walk_defaults, out);
    check_counters(result, 0, 0, 0);
    GLINTFX_CHECK_EQ(result.state.text_count, std::size_t{3});

    GLINTFX_CHECK_EQ(out[0].encoding, glintfx::image::gltfx_png_text_encoding::latin1);
    GLINTFX_CHECK(out[0].keyword == "Title");
    GLINTFX_CHECK(out[0].text.size() == std::string_view("Latin one").size());

    GLINTFX_CHECK_EQ(out[1].encoding, glintfx::image::gltfx_png_text_encoding::latin1_compressed);
    GLINTFX_CHECK(out[1].keyword == "Comment");
    // The compressed bytes as stored: 0x78 0x9C 0x03, with no decompression done.
    GLINTFX_CHECK_EQ(out[1].text.size(), std::size_t{3});
    GLINTFX_CHECK_EQ(std::to_integer<std::uint8_t>(out[1].text[0]), std::uint8_t{0x78});

    GLINTFX_CHECK_EQ(out[2].encoding, glintfx::image::gltfx_png_text_encoding::utf8_compressed);
    GLINTFX_CHECK(out[2].keyword == "Note");
    GLINTFX_CHECK(out[2].language_tag == "pt-br");
    GLINTFX_CHECK(out[2].translated_keyword == "Nota");
    GLINTFX_CHECK_EQ(out[2].text.size(), std::size_t{2});
}
