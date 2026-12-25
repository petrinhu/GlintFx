// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <optional>

#include <glintfx/core/vec2.hpp>

// platform/wayland/wheel_frame.hpp - WL-POINTER atom 7 (ordem-wl-entrada.md section 2.2):
// one wl_pointer group's wheel messages turned into notches. A group can carry the same
// axis three ways; the most precise one wins: value120 / 120, then whole steps, then
// continuous / 10. The vertical axis flips sign (I17), so a wheel turned away from the
// user is positive; the horizontal axis keeps the sign the system sent.

namespace glintfx::platform {

// The two wl_pointer axis numbers (wayland.xml: vertical_scroll 0, horizontal_scroll 1).
inline constexpr std::uint32_t k_wheel_vertical = 0;
inline constexpr std::uint32_t k_wheel_horizontal = 1;
// A wl_fixed value is 24.8 fixed point: 256 units to one whole unit.
inline constexpr std::int32_t k_fixed_one = 256;

class wheel_frame {
  public:
    void add_high_resolution(std::uint32_t axis, std::int32_t value120) noexcept;
    void add_discrete(std::uint32_t axis, std::int32_t steps) noexcept;
    // units is the wl_fixed value as wayland sends it (24.8 fixed point).
    void add_continuous(std::uint32_t axis, std::int32_t units) noexcept;

    // The notches of the group, or nothing when no wheel message arrived. Resets the frame.
    [[nodiscard]] std::optional<gltfx_vec2_screen> take() noexcept;

  private:
    struct axis_wheel {
        bool has_high_resolution = false;
        // Sums of the group's messages of this kind; 64 bits so two extreme values cannot overflow.
        std::int64_t high_resolution = 0;
        bool has_discrete = false;
        std::int32_t discrete = 0;
        bool has_continuous = false;
        std::int64_t continuous = 0;
    };

    [[nodiscard]] static float notches_of(const axis_wheel &wheel) noexcept;
    [[nodiscard]] axis_wheel &wheel_for(std::uint32_t axis) noexcept;

    axis_wheel m_vertical;
    axis_wheel m_horizontal;
};

} // namespace glintfx::platform
