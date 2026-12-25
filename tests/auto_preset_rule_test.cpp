// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstdint>
#include <print>

#include <glintfx/platform/gl/gpu.hpp>

#include "platform/gl/auto_preset_rule.hpp"
#include "platform/port/power_saver.hpp"
#include "platform/port/power_source.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// auto_preset_rule_test.cpp - GFX-POWER-SAVER, P3 (D-WP1-0257): the CLOSED
// 36-cell enumeration of the automatic rule, {unknown, software, shared,
// dedicated} x {unknown, mains, battery} x {unknown, off, on}, every cell
// written out as a literal (no sample, no loop over the implementation).
//
// THE RULE: battery -> power_saving / on_battery, whatever the GPU and the saver;
// else power saver on -> power_saving / power_saver_requested; else the GPU rule:
// dedicated -> performance / dedicated_gpu, software -> balanced / software_renderer,
// shared -> balanced / shared_gpu, unknown -> balanced / unknown_gpu. The reason is
// never none.
//
// Breakdown: 12 battery cells (4 of them with saver on, still on_battery), 16 cells with
// saver off or unknown on unknown/mains (old rule), 8 new cells (mains/unknown + on). 12+16+8 = 36.

using glintfx::gltfx_gpu_kind;
using glintfx::platform::auto_preset_choice;
using glintfx::platform::choose_preset_automatically;
using glintfx::platform::gltfx_power_saver;
using glintfx::platform::gltfx_power_source;

namespace {
constexpr std::int64_t k_auto_reason_none = 0;

struct cell {
    gltfx_gpu_kind kind;
    gltfx_power_source power;
    gltfx_power_saver saver;
    std::int64_t preset;
    std::int64_t reason;
};

constexpr gltfx_gpu_kind g_unk = gltfx_gpu_kind::unknown;
constexpr gltfx_gpu_kind g_sw = gltfx_gpu_kind::software;
constexpr gltfx_gpu_kind g_shr = gltfx_gpu_kind::shared;
constexpr gltfx_gpu_kind g_ded = gltfx_gpu_kind::dedicated;
constexpr gltfx_power_source p_unk = gltfx_power_source::unknown;
constexpr gltfx_power_source p_mains = gltfx_power_source::mains;
constexpr gltfx_power_source p_batt = gltfx_power_source::battery;
constexpr gltfx_power_saver s_unk = gltfx_power_saver::unknown;
constexpr gltfx_power_saver s_off = gltfx_power_saver::off;
constexpr gltfx_power_saver s_on = gltfx_power_saver::on;

// The 36 cells, in the order {GPU} x {power} x {saver}.
constexpr std::array<cell, 36> k_cells{{
    {g_unk, p_unk, s_unk, 2, 5},   {g_unk, p_unk, s_off, 2, 5},   {g_unk, p_unk, s_on, 1, 6},
    {g_unk, p_mains, s_unk, 2, 5}, {g_unk, p_mains, s_off, 2, 5}, {g_unk, p_mains, s_on, 1, 6},
    {g_unk, p_batt, s_unk, 1, 1},  {g_unk, p_batt, s_off, 1, 1},  {g_unk, p_batt, s_on, 1, 1},
    {g_sw, p_unk, s_unk, 2, 2},    {g_sw, p_unk, s_off, 2, 2},    {g_sw, p_unk, s_on, 1, 6},
    {g_sw, p_mains, s_unk, 2, 2},  {g_sw, p_mains, s_off, 2, 2},  {g_sw, p_mains, s_on, 1, 6},
    {g_sw, p_batt, s_unk, 1, 1},   {g_sw, p_batt, s_off, 1, 1},   {g_sw, p_batt, s_on, 1, 1},
    {g_shr, p_unk, s_unk, 2, 3},   {g_shr, p_unk, s_off, 2, 3},   {g_shr, p_unk, s_on, 1, 6},
    {g_shr, p_mains, s_unk, 2, 3}, {g_shr, p_mains, s_off, 2, 3}, {g_shr, p_mains, s_on, 1, 6},
    {g_shr, p_batt, s_unk, 1, 1},  {g_shr, p_batt, s_off, 1, 1},  {g_shr, p_batt, s_on, 1, 1},
    {g_ded, p_unk, s_unk, 3, 4},   {g_ded, p_unk, s_off, 3, 4},   {g_ded, p_unk, s_on, 1, 6},
    {g_ded, p_mains, s_unk, 3, 4}, {g_ded, p_mains, s_off, 3, 4}, {g_ded, p_mains, s_on, 1, 6},
    {g_ded, p_batt, s_unk, 1, 1},  {g_ded, p_batt, s_off, 1, 1},  {g_ded, p_batt, s_on, 1, 1},
}};
} // namespace

GLINTFX_TEST(auto_preset_rule_closed_36_cell_enumeration) {
    int analyzed = 0;

    for (const cell &expected : k_cells) {
        const auto_preset_choice got =
            choose_preset_automatically(expected.kind, expected.power, expected.saver);
        GLINTFX_CHECK_EQ(got.preset, expected.preset);
        GLINTFX_CHECK_EQ(got.reason, expected.reason);
        // The header promises it: no suggestion is ever without a reason.
        GLINTFX_CHECK(got.reason != k_auto_reason_none);
        ++analyzed;
    }

    GLINTFX_CHECK_EQ(analyzed, 36);
    std::println("auto_preset_rule_test: {} celula(s) conferida(s)", analyzed);
}
