// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdint>
#include <optional>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_target_table.hpp"

// input_target_table_test.cpp - atom 11 of INPUT-SEQUENCE-CORE, section 6.2 of ordem-nucleo.md.
// The table grows without a fixed ceiling; bind answers false only when memory is refused, and then
// the table does not change.

using glintfx::input_target_table;

namespace {

struct probe_state {
    bool allow = true;
};

bool probe_answer(void *context, std::size_t) noexcept {
    return static_cast<probe_state *>(context)->allow;
}

} // namespace

GLINTFX_TEST(bound_surface_resolves_to_its_window) {
    input_target_table table;
    GLINTFX_CHECK(table.bind(7, 3));
    {
        const auto got = table.target_of(7);
        GLINTFX_CHECK(got.has_value() && *got == 3);
    }
    GLINTFX_CHECK(table.bind(7, 4));
    {
        const auto got = table.target_of(7);
        GLINTFX_CHECK(got.has_value() && *got == 4);
    }
}

GLINTFX_TEST(unbound_surface_resolves_to_nothing) {
    input_target_table table;
    GLINTFX_CHECK(!table.target_of(9).has_value());
    GLINTFX_CHECK(table.bind(7, 3));
    table.unbind(7);
    GLINTFX_CHECK(!table.target_of(7).has_value());
}

GLINTFX_TEST(the_65th_surface_resolves_to_its_window) {
    input_target_table table;
    for (std::uintptr_t surface = 1; surface <= 65; ++surface) {
        GLINTFX_CHECK(table.bind(surface, static_cast<std::uint32_t>(surface) + 100));
    }
    {
        const auto got = table.target_of(65);
        GLINTFX_CHECK(got.has_value() && *got == 165);
    }
    {
        const auto got = table.target_of(1);
        GLINTFX_CHECK(got.has_value() && *got == 101);
    }
}

GLINTFX_TEST(refused_bind_changes_nothing_and_says_so) {
    probe_state probe;
    input_target_table table(&probe_answer, &probe);
    // Fill the first 64 places exactly, so the next bind needs a growth that the probe refuses.
    for (std::uintptr_t surface = 1; surface <= 64; ++surface) {
        GLINTFX_CHECK(table.bind(surface, surface == 7 ? 3 : 1));
    }
    probe.allow = false;
    GLINTFX_CHECK(!table.bind(100, 9));
    GLINTFX_CHECK(!table.target_of(100).has_value());
    {
        const auto got = table.target_of(7);
        GLINTFX_CHECK(got.has_value() && *got == 3);
    }
}
