// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cstdint>

#include <glintfx/core/err.hpp>
#include <glintfx/core/time.hpp>
#include <glintfx/platform/input/input.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_impl.hpp"
#include "platform/input/input_step.hpp"

// The public gltfx_input answers from the step of its window and from the system's button
// count. These cases use a step with no events and a button count that the test supplies.

using glintfx::gltfx_err;
using glintfx::gltfx_err_code;
using glintfx::gltfx_input;
using glintfx::gltfx_mouse_button;
using glintfx::gltfx_physical_key;
using glintfx::gltfx_rslt;
using glintfx::gltfx_time_point;
using glintfx::input_impl;
using glintfx::input_internal_access;
using glintfx::input_step;

namespace {

// The system answers in turn: 0 buttons, then 5, then it refuses. A facade that keeps an answer
// or swaps two of them is seen at once.
gltfx_rslt<std::uint32_t> three_answers() noexcept {
    static int calls = 0;
    calls += 1;
    if (calls == 1) {
        return gltfx_rslt<std::uint32_t>::ok(0U);
    }
    if (calls == 2) {
        return gltfx_rslt<std::uint32_t>::ok(5U);
    }
    return gltfx_rslt<std::uint32_t>::err(gltfx_err(gltfx_err_code::unsupported));
}

} // namespace

GLINTFX_TEST(values_outside_the_lists_answer_false_or_zero) {
    input_step step;
    step.close(gltfx_time_point{});
    input_impl impl{&step, &three_answers};
    const gltfx_input input = input_internal_access::make(&impl);

    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: testa recusa.
    const auto no_key = static_cast<gltfx_physical_key>(0xFFFF);
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: testa recusa.
    const auto no_button = static_cast<gltfx_mouse_button>(40);
    GLINTFX_CHECK(!input.key_is_down(no_key));
    GLINTFX_CHECK(input.key_presses_this_step(no_key) == 0);
    GLINTFX_CHECK(input.key_releases_this_step(no_key) == 0);
    GLINTFX_CHECK(input.key_canceled_releases_this_step(no_key) == 0);
    GLINTFX_CHECK(!input.key_is_down(gltfx_physical_key::unknown));
    GLINTFX_CHECK(!input.mouse_button_is_down(no_button));
    GLINTFX_CHECK(input.mouse_button_presses_this_step(no_button) == 0);
    GLINTFX_CHECK(input.mouse_button_releases_this_step(no_button) == 0);
    GLINTFX_CHECK(input.mouse_button_canceled_releases_this_step(no_button) == 0);
    GLINTFX_CHECK(!input.mouse_button_is_down(gltfx_mouse_button::none));
    GLINTFX_CHECK(input.held_modifiers() == glintfx::gltfx_held_modifiers{});
    GLINTFX_CHECK(input.events().empty());
}

// The facade passes the system's answer through: 0, then 5, then the refusal, never swapped.
GLINTFX_TEST(the_button_count_is_the_one_of_the_system) {
    input_step step;
    step.close(gltfx_time_point{});
    input_impl impl{&step, &three_answers};
    const gltfx_input input = input_internal_access::make(&impl);

    const gltfx_rslt<std::uint32_t> first = input.mouse_button_count();
    GLINTFX_CHECK(first.has_value());
    GLINTFX_CHECK(first.value() == 0U);
    const gltfx_rslt<std::uint32_t> second = input.mouse_button_count();
    GLINTFX_CHECK(second.has_value());
    GLINTFX_CHECK(second.value() == 5U);
    const gltfx_rslt<std::uint32_t> third = input.mouse_button_count();
    GLINTFX_CHECK(!third.has_value());
}
