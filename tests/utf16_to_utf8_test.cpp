// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <string>
#include <string_view>

#include "core/argument_list.hpp"
#include "core/utf16_to_utf8.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// utf16_to_utf8_test.cpp - APP-MAIN 1 (criterion 10 of the w9 plan): the pure step that turns the
// command line Windows hands over in UTF-16 into the UTF-8 bytes the framework carries. Pure, so
// it runs on Linux too: the same accented and non-system text ("ação", "日本") is checked here,
// on the machine where the suite runs, not only on the Windows job.
//
// The arguments reach argument_list_from_utf16() through a source with no container: each one is
// read by index, which is how the Windows adapter hands over the system's own block.
//
// Expected bytes are written out by hand (RFC 3629), never taken from the code under test
// (D-P1-5 rule: a test that copies the implementation's output proves nothing).
//
// RED, SEEN: before core/argument_list.hpp and argument_list_from_utf16() existed, this file
// failed to compile at its own include lines.

namespace {

// A fixed list of UTF-16 arguments, read through the source's index function.
struct fixed_arguments {
    std::u16string_view items[4];
    std::size_t count = 0;
};

std::u16string_view fixed_at(const void *context, std::size_t index) noexcept {
    return static_cast<const fixed_arguments *>(context)->items[index];
}

glintfx::core::utf16_argument_source source_of(const fixed_arguments &list) {
    return glintfx::core::utf16_argument_source{&list, &fixed_at};
}

} // namespace

using glintfx::core::argument_list_from_utf16;

GLINTFX_TEST(ascii_passes_through_unchanged) {
    const fixed_arguments list{{u"glintfx", u"--verbose"}, 2};
    const auto out = argument_list_from_utf16(list.count, source_of(list));
    GLINTFX_CHECK(out.has_value());
    GLINTFX_CHECK(out.value().views()[0] == std::string_view("glintfx"));
    GLINTFX_CHECK(out.value().views()[1] == std::string_view("--verbose"));
}

GLINTFX_TEST(empty_text_gives_empty_argument) {
    const fixed_arguments list{{u""}, 1};
    const auto out = argument_list_from_utf16(list.count, source_of(list));
    GLINTFX_CHECK(out.has_value());
    GLINTFX_CHECK(out.value().views().size() == 1);
    GLINTFX_CHECK(out.value().views()[0].empty());
}

GLINTFX_TEST(no_arguments_gives_an_empty_list) {
    const fixed_arguments list{{}, 0};
    const auto out = argument_list_from_utf16(list.count, source_of(list));
    GLINTFX_CHECK(out.has_value());
    GLINTFX_CHECK(out.value().views().empty());
}

GLINTFX_TEST(accented_latin_becomes_two_byte_sequences) {
    // u+00E7 (c cedilha) -> C3 A7, u+00E3 (a tilde) -> C3 A3.
    const fixed_arguments list{{u"a\u00E7\u00E3o"}, 1};
    const auto out = argument_list_from_utf16(list.count, source_of(list));
    GLINTFX_CHECK(out.has_value());
    GLINTFX_CHECK(out.value().views()[0] == std::string_view("a\xc3\xa7\xc3\xa3o"));
}

GLINTFX_TEST(cjk_becomes_three_byte_sequences) {
    // u+65E5 -> E6 97 A5, u+672C -> E6 9C AC.
    const fixed_arguments list{{u"\u65E5\u672C"}, 1};
    const auto out = argument_list_from_utf16(list.count, source_of(list));
    GLINTFX_CHECK(out.has_value());
    GLINTFX_CHECK(out.value().views()[0] == std::string_view("\xe6\x97\xa5\xe6\x9c\xac"));
}

GLINTFX_TEST(surrogate_pair_becomes_four_byte_sequence) {
    // u+1F600 is the UTF-16 pair D83D DE00 and the UTF-8 bytes F0 9F 98 80.
    const fixed_arguments list{{u"\U0001F600"}, 1};
    const auto out = argument_list_from_utf16(list.count, source_of(list));
    GLINTFX_CHECK(out.has_value());
    GLINTFX_CHECK(out.value().views()[0] == std::string_view("\xf0\x9f\x98\x80"));
}

GLINTFX_TEST(lone_high_surrogate_is_refused) {
    // A high surrogate with nothing after it cannot be a scalar value: refuse, do not guess.
    const fixed_arguments list{{u"a\xD83D"}, 1};
    const auto out = argument_list_from_utf16(list.count, source_of(list));
    GLINTFX_CHECK(out.has_error());
    GLINTFX_CHECK(out.err().code() == glintfx::gltfx_err_code::invalid_argument);
}

GLINTFX_TEST(lone_low_surrogate_is_refused) {
    const fixed_arguments list{{u"a\xDE00"}, 1};
    const auto out = argument_list_from_utf16(list.count, source_of(list));
    GLINTFX_CHECK(out.has_error());
    GLINTFX_CHECK(out.err().code() == glintfx::gltfx_err_code::invalid_argument);
}
