// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cstdint>
#include <optional>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_target_table.hpp"

// input_target_table_test.cpp - atom 11 of INPUT-SEQUENCE-CORE (ordem-nucleo.md, section 2.1).
// The table maps an opaque surface identifier to the window that receives its input.

using glintfx::input_target_table;

GLINTFX_TEST(bound_surface_resolves_to_its_window) {
    input_target_table table;
    table.bind(7, 3);
    GLINTFX_CHECK(table.target_of(7).has_value());
    GLINTFX_CHECK(table.target_of(7).has_value() && *table.target_of(7) == 3);
    table.bind(7, 4);
    GLINTFX_CHECK(table.target_of(7).has_value() && *table.target_of(7) == 4);
}

GLINTFX_TEST(unbound_surface_resolves_to_nothing) {
    input_target_table table;
    GLINTFX_CHECK(!table.target_of(9).has_value());
    table.bind(7, 3);
    table.unbind(7);
    GLINTFX_CHECK(!table.target_of(7).has_value());
}
