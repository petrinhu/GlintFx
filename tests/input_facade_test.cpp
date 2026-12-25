// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <glintfx/core/time.hpp>
#include <glintfx/platform/input/input.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_impl.hpp"
#include "platform/input/input_step.hpp"

// The public gltfx_input answers from the step of its window. These cases use a step with no
// events.

using glintfx::gltfx_input;
using glintfx::gltfx_mouse_button;
using glintfx::gltfx_physical_key;
using glintfx::gltfx_time_point;
using glintfx::input_impl;
using glintfx::input_internal_access;
using glintfx::input_step;

namespace {

// A concept, not a bare requires-expression: outside a template a missing member is a hard error,
// and the absence has to come out as a false value that the test can check.
template <typename T>
concept has_mouse_button_count = requires(const T &i) { i.mouse_button_count(); };

} // namespace

GLINTFX_TEST(values_outside_the_lists_answer_false_or_zero) {
    input_step step;
    step.close(gltfx_time_point{});
    input_impl impl{&step};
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

// The public input has no button count before 1.0: the system does not say on Wayland, and
// the call is removed (leader's decision, 23/12/2026, "Tirar antes da 1.0").
GLINTFX_TEST(the_public_input_has_no_mouse_button_count) {
    constexpr bool has_it = has_mouse_button_count<gltfx_input>;
    GLINTFX_CHECK(!has_it);
}
