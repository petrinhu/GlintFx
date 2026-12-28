// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <print>
#include <string_view>

#include "platform/port/power_saver.hpp"
#include "platform/wayland/power_profile_rule.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// power_profile_rule_test.cpp - GFX-POWER-SAVER, P1 (D-WP1-0258, D-WP1-0287): the CLOSED
// enumeration of the Linux text rule. Every case is listed; the count is
// printed and checked against the table size, so zero cases swept reproves
// (GL-40).
using glintfx::platform::classify_power_profile;
using glintfx::platform::gltfx_power_saver;

namespace {

struct text_case {
    std::string_view text;
    gltfx_power_saver expected = gltfx_power_saver::unknown;
};

// The kernel's own standard names, and every edge the rule must refuse.
constexpr std::array<text_case, 23> k_cases{{
    {"low-power\n", gltfx_power_saver::on},
    {"low-power", gltfx_power_saver::on},
    {"cool\n", gltfx_power_saver::off},
    {"quiet\n", gltfx_power_saver::on},
    {"balanced\n", gltfx_power_saver::off},
    {"balanced-performance\n", gltfx_power_saver::off},
    {"performance\n", gltfx_power_saver::off},
    {"custom\n", gltfx_power_saver::unknown},
    {"", gltfx_power_saver::unknown},
    {"\n", gltfx_power_saver::unknown},
    {"low-power \n", gltfx_power_saver::unknown},
    {"low-power ", gltfx_power_saver::unknown},
    {"LOW-POWER\n", gltfx_power_saver::unknown},
    {"low-power\n\n", gltfx_power_saver::unknown},
    {"low-power\n garbage", gltfx_power_saver::unknown},
    {"quiet", gltfx_power_saver::on},
    {"cool ", gltfx_power_saver::unknown},
    {"performanc\n", gltfx_power_saver::unknown},
    {"balanced-performanc\n", gltfx_power_saver::unknown},
    {std::string_view{"low-power\0", 10}, gltfx_power_saver::unknown},
    {"abcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyz0123456789", gltfx_power_saver::unknown},
    {"abcdefghijklmnopqrstuvwxyz01234", gltfx_power_saver::unknown},
    {"abcdefghijklmnopqrstuvwxyz012345", gltfx_power_saver::unknown},
}};

} // namespace

GLINTFX_TEST(power_profile_rule_closed_enumeration) {
    std::size_t analyzed = 0;
    for (const text_case &c : k_cases) {
        GLINTFX_CHECK(classify_power_profile(c.text) == c.expected);
        ++analyzed;
    }
    GLINTFX_CHECK_EQ(analyzed, k_cases.size());
    std::println("power_profile_rule_test: {} caso(s) conferido(s) de {}", analyzed,
                 k_cases.size());
}
