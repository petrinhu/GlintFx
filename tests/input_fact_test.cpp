// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <type_traits>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_fact.hpp"

// input_fact_test.cpp - atom 5 of INPUT-SEQUENCE-CORE (ordem-nucleo.md, section 2.1). The fact is a
// message between the system adapter and the core: a plain value, copied without allocation.
// Both cases are type checks: the red is the compile error that names what is missing.

using glintfx::input_fact;

GLINTFX_TEST(fact_is_trivially_copyable) {
    GLINTFX_CHECK(std::is_trivially_copyable_v<input_fact>);
}

GLINTFX_TEST(a_quarter_notch_stays_a_quarter) {
    input_fact fact{};
    fact.wheel_notches.y = 0.25F;
    GLINTFX_CHECK(fact.wheel_notches.y == 0.25F);
}
