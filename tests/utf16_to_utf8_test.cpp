// SPDX-License-Identifier: AGPL-3.0-or-later
#include <optional>
#include <string>

#include "core/utf16_to_utf8.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// utf16_to_utf8_test.cpp - APP-MAIN 1 (criterio 10 do plano w9): the pure atom that turns the
// command line Windows hands over in UTF-16 into the UTF-8 bytes the library carries. Pure, so
// it runs on Linux too: the same accented and non-system text ("ação", "日本") is checked here,
// on the machine where the suite runs, not only on the Windows job.
//
// Expected bytes are written out by hand (RFC 3629), never taken from the code under test
// (D-P1-5 rule: a test that copies the implementation's output proves nothing).
//
// RED, SEEN: before src/core/utf16_to_utf8.{hpp,cpp} existed, this file failed to compile on its
// own #include line.

using glintfx::core::utf8_from_utf16;

GLINTFX_TEST(ascii_passes_through_unchanged) {
    const std::optional<std::string> out = utf8_from_utf16(u"glintfx --verbose");
    GLINTFX_CHECK(out.has_value());
    GLINTFX_CHECK(*out == "glintfx --verbose");
}

GLINTFX_TEST(empty_text_gives_empty_text) {
    const std::optional<std::string> out = utf8_from_utf16(u"");
    GLINTFX_CHECK(out.has_value());
    GLINTFX_CHECK(out->empty());
}

GLINTFX_TEST(accented_latin_becomes_two_byte_sequences) {
    // u+00E7 (c cedilha) -> C3 A7, u+00E3 (a tilde) -> C3 A3.
    const std::optional<std::string> out = utf8_from_utf16(u"ação");
    GLINTFX_CHECK(out.has_value());
    GLINTFX_CHECK(*out == "a\xc3\xa7\xc3\xa3o");
}

GLINTFX_TEST(cjk_becomes_three_byte_sequences) {
    // u+65E5 -> E6 97 A5, u+672C -> E6 9C AC.
    const std::optional<std::string> out = utf8_from_utf16(u"日本");
    GLINTFX_CHECK(out.has_value());
    GLINTFX_CHECK(*out == "\xe6\x97\xa5\xe6\x9c\xac");
}

GLINTFX_TEST(surrogate_pair_becomes_four_byte_sequence) {
    // u+1F600 is the UTF-16 pair D83D DE00 and the UTF-8 bytes F0 9F 98 80.
    const std::optional<std::string> out = utf8_from_utf16(u"\U0001F600");
    GLINTFX_CHECK(out.has_value());
    GLINTFX_CHECK(*out == "\xf0\x9f\x98\x80");
}

GLINTFX_TEST(lone_high_surrogate_is_refused) {
    // A high surrogate with nothing after it cannot be a scalar value: refuse, do not guess.
    const std::u16string text = {u'a', char16_t{0xD83D}, u'b'};
    const std::optional<std::string> out = utf8_from_utf16(text);
    GLINTFX_CHECK(!out.has_value());
}

GLINTFX_TEST(lone_low_surrogate_is_refused) {
    const std::u16string text = {u'a', char16_t{0xDE00}, u'b'};
    const std::optional<std::string> out = utf8_from_utf16(text);
    GLINTFX_CHECK(!out.has_value());
}
