// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>
#include <print>

#include "platform/port/power_saver.hpp"
#include "platform/win32/power_saver_status_rule.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// power_saver_status_rule_test.cpp - GFX-POWER-SAVER, P1 (D-WP1-0258): the
// CLOSED enumeration of the Windows rule. SystemStatusFlag 0 reads off, 1 reads
// on; every other byte value and a failed call read unknown.
using glintfx::platform::classify_power_saver_status;
using glintfx::platform::gltfx_power_saver;

GLINTFX_TEST(power_saver_status_rule_closed_enumeration) {
    int analyzed = 0;
    GLINTFX_CHECK(classify_power_saver_status(true, 0) == gltfx_power_saver::off);
    ++analyzed;
    GLINTFX_CHECK(classify_power_saver_status(true, 1) == gltfx_power_saver::on);
    ++analyzed;
    GLINTFX_CHECK(classify_power_saver_status(true, 2) == gltfx_power_saver::unknown);
    ++analyzed;
    GLINTFX_CHECK(classify_power_saver_status(true, 128) == gltfx_power_saver::unknown);
    ++analyzed;
    GLINTFX_CHECK(classify_power_saver_status(true, 255) == gltfx_power_saver::unknown);
    ++analyzed;
    GLINTFX_CHECK(classify_power_saver_status(false, 0) == gltfx_power_saver::unknown);
    ++analyzed;
    GLINTFX_CHECK(classify_power_saver_status(false, 1) == gltfx_power_saver::unknown);
    ++analyzed;
    GLINTFX_CHECK_EQ(analyzed, 7);
    std::println("power_saver_status_rule_test: {} celula(s) conferida(s)", analyzed);
}
