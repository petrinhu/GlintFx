// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "platform/input/held_inputs.hpp"
#include "platform/input/input_fact.hpp"
#include <glintfx/core/time.hpp>

// platform/input/focus_transition.hpp - atom 7 of INPUT-SEQUENCE-CORE: what happens to the held
// state when the window loses or gains the keyboard and the pointer.
// Cancelled releases (the user did not let go) come out in a fixed order: keys by value, unknown
// keys by native code, numbered buttons by number, then the none-buttons by native code.
// Each cancel fills at most out.size() facts; when it returns that full count, call it again.

namespace glintfx {

[[nodiscard]] std::size_t cancel_keys(held_inputs &held, gltfx_time_point when,
                                      std::span<input_fact> out) noexcept;
[[nodiscard]] std::size_t cancel_buttons(held_inputs &held, gltfx_time_point when,
                                         std::span<input_fact> out) noexcept;
void gain_focus(held_inputs &held, std::uint8_t modifier_bits) noexcept;

} // namespace glintfx
