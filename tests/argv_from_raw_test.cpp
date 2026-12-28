// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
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
// The list never carries the program name (decision "Sem o nome", D-WP1-0513): the first element
// of the list is the first argument typed after the program name, so argc counts one more than
// the list holds.
//
// The expected bytes are written out by hand (RFC 3629), not taken from the code under test.
//
// RED, SEEN: with the program name still in the list, the three cases that check the first element
// failed (see the log named in the commit that introduced this test).

using glintfx::core::argument_list_from_raw;

GLINTFX_TEST(argc_zero_gives_no_arguments) {
    const auto out = argument_list_from_raw(0, nullptr);
    GLINTFX_CHECK(out.has_value());
    GLINTFX_CHECK(out.value().views().empty());
}

GLINTFX_TEST(program_name_alone_is_not_in_the_list) {
    const char *const args[] = {"glintfx_prog"};
    const auto out = argument_list_from_raw(1, args);
    GLINTFX_CHECK(out.has_value());
    GLINTFX_CHECK(out.value().views().empty());
}

GLINTFX_TEST(first_element_is_the_first_typed_argument) {
    const char *const args[] = {"glintfx_prog", "primeiro"};
    const auto out = argument_list_from_raw(2, args);
    GLINTFX_CHECK(out.has_value());
    GLINTFX_CHECK(out.value().views().size() == 1);
    GLINTFX_CHECK(out.value().views()[0] == std::string_view("primeiro"));
}

GLINTFX_TEST(accented_and_non_latin_arguments_arrive_byte_for_byte) {
    // "ação" as UTF-8: 61 C3 A7 C3 A3 6F. "日本" as UTF-8: E6 97 A5 E6 9C AC.
    const char *const args[] = {"prog", "a\xc3\xa7\xc3\xa3o", "\xe6\x97\xa5\xe6\x9c\xac"};
    const auto out = argument_list_from_raw(3, args);
    GLINTFX_CHECK(out.has_value());
    const auto views = out.value().views();
    GLINTFX_CHECK(views.size() == 2);
    GLINTFX_CHECK(views[0] == std::string_view("a\xc3\xa7\xc3\xa3o"));
    GLINTFX_CHECK(views[1] == std::string_view("\xe6\x97\xa5\xe6\x9c\xac"));
}

GLINTFX_TEST(empty_argument_is_kept_as_empty_text) {
    const char *const args[] = {"prog", ""};
    const auto out = argument_list_from_raw(2, args);
    GLINTFX_CHECK(out.has_value());
    GLINTFX_CHECK(out.value().views().size() == 1);
    GLINTFX_CHECK(out.value().views()[0].empty());
}

// No limit on the size of one argument: a megabyte passes whole, byte for byte.
GLINTFX_TEST(one_mebibyte_argument_passes_whole) {
    const std::string big(std::size_t{1} << 20, 'x');
    const char *const args[] = {"prog", big.c_str()};
    const auto out = argument_list_from_raw(2, args);
    GLINTFX_CHECK(out.has_value());
    GLINTFX_CHECK(out.value().views()[0] == std::string_view(big));
}
