// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cstddef>
#include <string>
#include <string_view>

#include "core/argument_list.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// argv_from_raw_test.cpp - APP-MAIN 1 (criterion 10 of the w9 plan), the Linux half: argv arrives
// as bytes and must reach the framework exactly as the shell gave it, accented and non-system text
// included. No conversion happens here by design: the bytes are the contract.
//
// The expected bytes are written out by hand (RFC 3629), not taken from the code under test.
//
// RED, SEEN: before argument_list_from_raw() existed, this file failed to compile at its
// argument_list.hpp include.

using glintfx::core::argument_list_from_raw;

GLINTFX_TEST(argc_zero_gives_no_arguments) {
    const auto out = argument_list_from_raw(0, nullptr);
    GLINTFX_CHECK(out.has_value());
    GLINTFX_CHECK(out.value().views().empty());
}

GLINTFX_TEST(program_name_alone_is_kept) {
    const char *const args[] = {"glintfx_prog"};
    const auto out = argument_list_from_raw(1, args);
    GLINTFX_CHECK(out.has_value());
    GLINTFX_CHECK(out.value().views().size() == 1);
    GLINTFX_CHECK(out.value().views()[0] == std::string_view("glintfx_prog"));
}

GLINTFX_TEST(accented_and_non_latin_arguments_arrive_byte_for_byte) {
    // "ação" as UTF-8: 61 C3 A7 C3 A3 6F. "日本" as UTF-8: E6 97 A5 E6 9C AC.
    const char *const args[] = {"prog", "a\xc3\xa7\xc3\xa3o", "\xe6\x97\xa5\xe6\x9c\xac"};
    const auto out = argument_list_from_raw(3, args);
    GLINTFX_CHECK(out.has_value());
    const auto views = out.value().views();
    GLINTFX_CHECK(views.size() == 3);
    GLINTFX_CHECK(views[1] == std::string_view("a\xc3\xa7\xc3\xa3o"));
    GLINTFX_CHECK(views[2] == std::string_view("\xe6\x97\xa5\xe6\x9c\xac"));
}

GLINTFX_TEST(empty_argument_is_kept_as_empty_text) {
    const char *const args[] = {"prog", ""};
    const auto out = argument_list_from_raw(2, args);
    GLINTFX_CHECK(out.has_value());
    GLINTFX_CHECK(out.value().views().size() == 2);
    GLINTFX_CHECK(out.value().views()[1].empty());
}

// No limit on the size of one argument: a megabyte passes whole, byte for byte.
GLINTFX_TEST(one_mebibyte_argument_passes_whole) {
    const std::string big(std::size_t{1} << 20, 'x');
    const char *const args[] = {"prog", big.c_str()};
    const auto out = argument_list_from_raw(2, args);
    GLINTFX_CHECK(out.has_value());
    GLINTFX_CHECK(out.value().views()[1] == std::string_view(big));
}
