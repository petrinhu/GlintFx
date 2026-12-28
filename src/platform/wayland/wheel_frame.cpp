// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/wayland/wheel_frame.hpp"

#include <cstdint>
#include <optional>

#include <glintfx/core/vec2.hpp>

// wheel_frame.cpp - see wheel_frame.hpp. Other axis numbers are not wheel axes and are
// ignored, so no message can write into a third axis.

namespace glintfx::platform {

namespace {

constexpr float k_high_resolution_per_notch = 120.0F;
constexpr float k_continuous_per_notch = 10.0F;

} // namespace

wheel_frame::axis_wheel &wheel_frame::wheel_for(std::uint32_t axis) noexcept {
    return axis == k_wheel_horizontal ? m_horizontal : m_vertical;
}

void wheel_frame::add_high_resolution(std::uint32_t axis, std::int32_t value120) noexcept {
    if (axis != k_wheel_vertical && axis != k_wheel_horizontal) {
        return;
    }
    axis_wheel &wheel = wheel_for(axis);
    wheel.has_high_resolution = true;
    wheel.high_resolution += value120; // the frame's motion is the sum of its events
}

void wheel_frame::add_discrete(std::uint32_t axis, std::int32_t steps) noexcept {
    if (axis != k_wheel_vertical && axis != k_wheel_horizontal) {
        return;
    }
    axis_wheel &wheel = wheel_for(axis);
    wheel.has_discrete = true;
    wheel.discrete = steps;
}

void wheel_frame::add_continuous(std::uint32_t axis, std::int32_t units) noexcept {
    if (axis != k_wheel_vertical && axis != k_wheel_horizontal) {
        return;
    }
    axis_wheel &wheel = wheel_for(axis);
    wheel.has_continuous = true;
    wheel.continuous += units; // the frame's motion is the sum of its events
}

float wheel_frame::notches_of(const axis_wheel &wheel) noexcept {
    if (wheel.has_high_resolution) {
        return static_cast<float>(wheel.high_resolution) / k_high_resolution_per_notch;
    }
    if (wheel.has_discrete) {
        return static_cast<float>(wheel.discrete);
    }
    return static_cast<float>(wheel.continuous) / static_cast<float>(k_fixed_one) /
           k_continuous_per_notch;
}

std::optional<gltfx_vec2_screen> wheel_frame::take() noexcept {
    const bool vertical_seen =
        m_vertical.has_high_resolution || m_vertical.has_discrete || m_vertical.has_continuous;
    const bool horizontal_seen = m_horizontal.has_high_resolution || m_horizontal.has_discrete ||
                                 m_horizontal.has_continuous;
    std::optional<gltfx_vec2_screen> notches;
    if (vertical_seen || horizontal_seen) {
        // Away from the user is positive on the vertical axis (I17).
        notches = gltfx_vec2_screen{
            .x = horizontal_seen ? notches_of(m_horizontal) : 0.0F,
            .y = vertical_seen ? -notches_of(m_vertical) : 0.0F,
        };
    }
    m_vertical = axis_wheel{};
    m_horizontal = axis_wheel{};
    return notches;
}

} // namespace glintfx::platform
