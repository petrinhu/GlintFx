// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <span>
#include <string>
#include <string_view>

#include <glintfx/app/command_line.hpp>

#include "core/argument_list.hpp"
#include "core/utf16_to_utf8.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// argument_list_zero_test.cpp - the promise of glintfx/app/command_line.hpp: every argument is
// followed in memory by a zero byte, so data() + size() points at '\0' and the argument can go to
// a C function that expects a zero-terminated string. Checked after the last byte of each
// argument: the empty one, the accented one, a megabyte one, on both paths the framework uses
// (argv on Linux, and the UTF-16 block of the Windows system command line, here through a fake
// source).
//
// RED, SEEN: before core/argument_list.hpp existed, this file failed to compile at its include.

namespace {

bool each_followed_by_zero(std::span<const std::string_view> views) {
    for (const std::string_view view : views) {
        if (view.data()[view.size()] != '\0') {
            return false;
        }
    }
    return true;
}

struct fixed_arguments {
    std::u16string_view items[3];
    std::size_t count = 0;
};

std::u16string_view fixed_at(const void *context, std::size_t index) noexcept {
    return static_cast<const fixed_arguments *>(context)->items[index];
}

} // namespace

GLINTFX_TEST(raw_path_puts_a_zero_after_each_argument) {
    const char *const args[] = {"prog", "", "a\xc3\xa7\xc3\xa3o"};
    const auto out = glintfx::core::argument_list_from_raw(3, args);
    GLINTFX_CHECK(out.has_value());
    // The public alias is the same type the list hands out, so the promise reaches the consumer.
    // The program name is not in the list: two typed arguments, and the zero after each.
    const glintfx::gltfx_command_line given = out.value().views();
    GLINTFX_CHECK(given.size() == 2);
    GLINTFX_CHECK(each_followed_by_zero(given));
}

GLINTFX_TEST(raw_path_puts_a_zero_after_a_megabyte_argument) {
    const std::string big(std::size_t{1} << 20, 'x');
    const char *const args[] = {"prog", big.c_str()};
    const auto out = glintfx::core::argument_list_from_raw(2, args);
    GLINTFX_CHECK(out.has_value());
    GLINTFX_CHECK(each_followed_by_zero(out.value().views()));
}

GLINTFX_TEST(utf16_path_puts_a_zero_after_each_argument) {
    const fixed_arguments list{{u"", u"a\u00E7\u00E3o", u"\u65E5\u672C"}, 3};
    const glintfx::core::utf16_argument_source source{&list, &fixed_at};
    const auto out = glintfx::core::argument_list_from_utf16(list.count, source);
    GLINTFX_CHECK(out.has_value());
    GLINTFX_CHECK(out.value().views().size() == 3);
    GLINTFX_CHECK(each_followed_by_zero(out.value().views()));
}
