// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// tests/argument_list_nul_separated_test.cpp - APP-MAIN (arguments): the pure atom that reads a
// block of NUL-separated bytes (the /proc/self/cmdline form) into an argument list. The first
// element is the program name and is dropped. Each NUL ends one argument; a last argument with no
// NUL is kept. The expected lists below are fixed here, never read from the implementation.

#include <cstddef>
#include <span>
#include <string_view>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

#include "core/argument_list.hpp"

namespace {

using glintfx::core::argument_list_from_nul_separated;

// The bytes of a literal, without its implicit terminating zero: sizeof - 1 keeps every NUL written
// in the literal and drops only the one the compiler adds.
template <std::size_t N> std::span<const std::byte> bytes_of(const char (&literal)[N]) {
    return std::as_bytes(std::span<const char>(literal, N - 1U));
}

bool view_equals(std::string_view view, std::string_view expected) { return view == expected; }

} // namespace

// "prog" NUL "ação" NUL NUL "a b" NUL: the empty argument between two NULs is kept.
GLINTFX_TEST(nul_block_keeps_empty_and_accented_arguments) {
    const auto list = argument_list_from_nul_separated(bytes_of("prog\0ação\0\0a b\0"));
    GLINTFX_CHECK(!list.has_error());
    const auto views = list.value().views();
    GLINTFX_CHECK(views.size() == 3U);
    GLINTFX_CHECK(views.size() == 3U && view_equals(views[0], "ação"));
    GLINTFX_CHECK(views.size() == 3U && view_equals(views[1], ""));
    GLINTFX_CHECK(views.size() == 3U && view_equals(views[2], "a b"));
}

// Only the program name: no argument at all.
GLINTFX_TEST(program_name_only_gives_an_empty_list) {
    const auto list = argument_list_from_nul_separated(bytes_of("prog\0"));
    GLINTFX_CHECK(!list.has_error());
    GLINTFX_CHECK(list.value().views().empty());
}

// An empty block: the program name is missing too, and the list is empty.
GLINTFX_TEST(empty_block_gives_an_empty_list) {
    const auto list = argument_list_from_nul_separated(std::span<const std::byte>{});
    GLINTFX_CHECK(!list.has_error());
    GLINTFX_CHECK(list.value().views().empty());
}

// A block with no NUL at all is only a program name with no end: nothing after it.
GLINTFX_TEST(block_without_any_nul_gives_an_empty_list) {
    const auto list = argument_list_from_nul_separated(bytes_of("prog"));
    GLINTFX_CHECK(!list.has_error());
    GLINTFX_CHECK(list.value().views().empty());
}

// The last argument has no closing NUL: it is kept as the final element.
GLINTFX_TEST(last_argument_without_a_closing_nul_is_kept) {
    const auto list = argument_list_from_nul_separated(bytes_of("prog\0abc"));
    GLINTFX_CHECK(!list.has_error());
    const auto views = list.value().views();
    GLINTFX_CHECK(views.size() == 1U);
    GLINTFX_CHECK(views.size() == 1U && view_equals(views[0], "abc"));
}

// Every element is followed in memory by a zero byte, the promise of command_line.hpp.
GLINTFX_TEST(each_element_is_followed_by_a_zero_byte) {
    const auto list = argument_list_from_nul_separated(bytes_of("prog\0ação\0\0a b\0"));
    GLINTFX_CHECK(!list.has_error());
    const auto views = list.value().views();
    GLINTFX_CHECK(views.size() == 3U);
    for (const std::string_view view : views) {
        GLINTFX_CHECK(view.data()[view.size()] == '\0');
    }
}
