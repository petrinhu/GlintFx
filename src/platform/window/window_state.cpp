// SPDX-License-Identifier: AGPL-3.0-or-later
#include "platform/window/window_state.hpp"

#include <cstdint>

namespace glintfx::platform {

namespace {

// The buffer scale is kept in 120ths (wp_fractional_scale_v1's own unit),
// so the integer scale of wl_surface.preferred_buffer_scale and the
// fractional one share one field. 120 is the neutral value (1.0x).
constexpr std::uint32_t NEUTRAL_SCALE_120THS = 120;
constexpr std::uint32_t MIN_INTEGER_BUFFER_SCALE = 1;
constexpr std::uint32_t MAX_INTEGER_BUFFER_SCALE = 16;
constexpr std::uint32_t MIN_FRACTIONAL_SCALE_120THS = 120;
constexpr std::uint32_t MAX_FRACTIONAL_SCALE_120THS = 1920;

// Win32's DPI range, 0.5x to 10x of the 96 baseline. Not from a spec: the
// ceiling is set so the pixel product below fits in uint64 with room to
// spare, and the floor is the smallest display scale Windows ships. Zero
// is never a real DPI, so it is always refused.
constexpr std::uint32_t MIN_DPI = 48;
constexpr std::uint32_t MAX_DPI = 960;

// 120 * 96: the one denominator of the pixel formula, both factors in place.
constexpr std::uint64_t PIXEL_DENOMINATOR = 120ULL * 96ULL;

// logical * (scale_120ths * dpi) / (120 * 96), rounded half away from zero
// (for a non-negative value, that is "add half the divisor, then divide").
// One division only: rounding in two steps would turn 1.25x of a 50 px edge
// (62.5) into 62 or 63 depending on the order. Saturates at UINT32_MAX so a
// hostile logical size cannot wrap into a small pixel size.
[[nodiscard]] std::uint32_t scale_dimension(std::uint32_t logical,
                                            std::uint64_t scale_120ths_times_dpi) noexcept {
    const std::uint64_t product = static_cast<std::uint64_t>(logical) * scale_120ths_times_dpi;
    const std::uint64_t rounded = (product + PIXEL_DENOMINATOR / 2) / PIXEL_DENOMINATOR;
    if (rounded > UINT32_MAX) {
        return UINT32_MAX;
    }
    return static_cast<std::uint32_t>(rounded);
}

} // namespace

void window_state::apply_logical_size(std::uint32_t width, std::uint32_t height) noexcept {
    m_logical_size = window_size{width, height};
}

// Out-of-range values are ignored, never stored: the same rule the DPI
// setter follows, so one hostile value behaves the same on both systems.
void window_state::apply_buffer_scale(std::uint32_t scale) noexcept {
    if (scale < MIN_INTEGER_BUFFER_SCALE || scale > MAX_INTEGER_BUFFER_SCALE) {
        return;
    }
    m_buffer_scale_120ths = scale * NEUTRAL_SCALE_120THS;
}

void window_state::apply_fractional_scale(std::uint32_t numerator_120ths) noexcept {
    if (numerator_120ths < MIN_FRACTIONAL_SCALE_120THS ||
        numerator_120ths > MAX_FRACTIONAL_SCALE_120THS) {
        return;
    }
    m_buffer_scale_120ths = numerator_120ths;
}

void window_state::apply_dpi(std::uint32_t dpi) noexcept {
    if (dpi < MIN_DPI || dpi > MAX_DPI) {
        return;
    }
    m_dpi = dpi;
}

void window_state::set_state(window_state_bit bit, bool on) noexcept {
    switch (bit) {
    case window_state_bit::active:
        m_active = on;
        return;
    case window_state_bit::maximized:
        m_maximized = on;
        return;
    case window_state_bit::fullscreen:
        m_fullscreen = on;
        return;
    case window_state_bit::suspended:
        m_suspended = on;
        return;
    }
}

void window_state::request_close() noexcept { m_close_requested = true; }

window_size window_state::logical_size() const noexcept { return m_logical_size; }

window_size window_state::pixel_size() const noexcept {
    const std::uint64_t scale_120ths_times_dpi =
        static_cast<std::uint64_t>(m_buffer_scale_120ths) * m_dpi;
    return window_size{
        scale_dimension(m_logical_size.width, scale_120ths_times_dpi),
        scale_dimension(m_logical_size.height, scale_120ths_times_dpi),
    };
}

bool window_state::state(window_state_bit bit) const noexcept {
    switch (bit) {
    case window_state_bit::active:
        return m_active;
    case window_state_bit::maximized:
        return m_maximized;
    case window_state_bit::fullscreen:
        return m_fullscreen;
    case window_state_bit::suspended:
        return m_suspended;
    }
    return false;
}

bool window_state::close_requested() const noexcept { return m_close_requested; }

} // namespace glintfx::platform
