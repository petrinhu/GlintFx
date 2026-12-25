// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/window/window_state.hpp"

#include <array>
#include <cstdint>

// window_scale_test.cpp - WL-SCALE / WIN-SCALE (TODO 3.33; plan in
// .trabalho/revisao-2312/plano-wl-scale.md sec. 8 step 2): the PURE
// scale arithmetic only. No Wayland or Win32 type is reachable from
// here, so every case below runs on every platform (GODS_LAWS.md GL-04).
//
// The two backends feed one formula through two different factors:
// Wayland's preferred_scale is a numerator over 120 (180 = 1.5x), Win32's
// DPI is a numerator over 96 (144 DPI = 1.5x). The table below runs each
// row through BOTH setters and demands the same pixel size, so the
// parity between systems is a checked fact of the arithmetic, not a
// claim in a comment.

using glintfx::platform::window_state;

namespace {

struct scale_vector {
    std::uint32_t logical_width;
    std::uint32_t logical_height;
    std::uint32_t preferred_numerator; // Wayland: scale * 120
    std::uint32_t dpi;                 // Win32: scale * 96
    std::uint32_t expected_width;
    std::uint32_t expected_height;
};

// Each row is one fact the arithmetic must keep. 62.5 and 2.5 round away
// from zero (the plan's rule), and 1.25 of a 1-pixel edge stays 1.
constexpr std::array<scale_vector, 8> k_vectors{{
    {100, 50, 180, 144, 150, 75},  // 1.5x  (144 DPI)
    {100, 50, 150, 120, 125, 63},  // 1.25x (120 DPI), 62.5 -> 63
    {50, 50, 150, 120, 63, 63},    // 1.25x, 62.5 -> 63 on the other axis
    {2, 2, 150, 120, 3, 3},        // 1.25x, 2.5 -> 3
    {1, 1, 150, 120, 1, 1},        // 1.25x, 1.25 -> 1
    {3, 3, 210, 168, 5, 5},        // 1.75x (168 DPI), 5.25 -> 5
    {100, 50, 120, 96, 100, 50},   // 1.0x  (96 DPI), neutral
    {100, 50, 240, 192, 200, 100}, // 2.0x  (192 DPI), integer scale
}};

// Hostile scale values one compositor or driver could send. Each one
// must be ignored, never wrapped into a wrong or zero pixel size.
constexpr std::array<std::uint32_t, 4> k_hostile_fractional{0, 119, 1921, UINT32_MAX};
constexpr std::array<std::uint32_t, 4> k_hostile_buffer_scale{0, 17, 0x80000000u, UINT32_MAX};
constexpr std::array<std::uint32_t, 4> k_hostile_dpi{0, 47, 961, UINT32_MAX};

} // namespace

GLINTFX_TEST(fractional_and_dpi_vectors_give_the_same_pixel_size_row_by_row) {
    for (const auto &vector : k_vectors) {
        window_state wayland;
        wayland.apply_logical_size(vector.logical_width, vector.logical_height);
        wayland.apply_fractional_scale(vector.preferred_numerator);

        GLINTFX_CHECK(wayland.pixel_size().width == vector.expected_width);
        GLINTFX_CHECK(wayland.pixel_size().height == vector.expected_height);

        window_state win32;
        win32.apply_logical_size(vector.logical_width, vector.logical_height);
        win32.apply_dpi(vector.dpi);

        GLINTFX_CHECK(win32.pixel_size().width == vector.expected_width);
        GLINTFX_CHECK(win32.pixel_size().height == vector.expected_height);
    }
}

GLINTFX_TEST(integer_buffer_scale_two_equals_fractional_240) {
    window_state integer;
    integer.apply_logical_size(100, 50);
    integer.apply_buffer_scale(2);

    window_state fractional;
    fractional.apply_logical_size(100, 50);
    fractional.apply_fractional_scale(240);

    GLINTFX_CHECK(integer.pixel_size().width == 200);
    GLINTFX_CHECK(integer.pixel_size().height == 100);
    GLINTFX_CHECK(fractional.pixel_size().width == 200);
    GLINTFX_CHECK(fractional.pixel_size().height == 100);
}

GLINTFX_TEST(fractional_scale_at_the_neutral_120_is_the_logical_size) {
    window_state state;
    state.apply_logical_size(100, 50);
    state.apply_fractional_scale(120);

    GLINTFX_CHECK(state.pixel_size().width == 100);
    GLINTFX_CHECK(state.pixel_size().height == 50);
}

GLINTFX_TEST(fractional_scale_bounds_are_accepted_at_one_and_sixteen) {
    // 121 is 1.0083x: 100 -> 101 and 50 -> 50 (50.42 rounds down).
    window_state just_above_one;
    just_above_one.apply_logical_size(100, 50);
    just_above_one.apply_fractional_scale(121);
    GLINTFX_CHECK(just_above_one.pixel_size().width == 101);
    GLINTFX_CHECK(just_above_one.pixel_size().height == 50);

    // 1920 is the ceiling (16x): 100x50 -> 1600x800.
    window_state ceiling;
    ceiling.apply_logical_size(100, 50);
    ceiling.apply_fractional_scale(1920);
    GLINTFX_CHECK(ceiling.pixel_size().width == 1600);
    GLINTFX_CHECK(ceiling.pixel_size().height == 800);
}

GLINTFX_TEST(fractional_scale_returns_to_one_from_above) {
    // 120 is the floor and the neutral value: it must be accepted as a
    // real write, not ignored because it equals the default. 180 first,
    // so a refused 120 would leave 150 behind and fail here.
    window_state state;
    state.apply_logical_size(100, 50);
    state.apply_fractional_scale(180);
    state.apply_fractional_scale(120);

    GLINTFX_CHECK(state.pixel_size().width == 100);
    GLINTFX_CHECK(state.pixel_size().height == 50);
}

GLINTFX_TEST(buffer_scale_bounds_are_accepted_at_one_and_sixteen) {
    // 2 first, so a refused 1 or a refused 16 would leave 200 behind.
    window_state back_to_one;
    back_to_one.apply_logical_size(100, 50);
    back_to_one.apply_buffer_scale(2);
    back_to_one.apply_buffer_scale(1);
    GLINTFX_CHECK(back_to_one.pixel_size().width == 100);
    GLINTFX_CHECK(back_to_one.pixel_size().height == 50);

    // 16 is the integer ceiling: 100x50 -> 1600x800.
    window_state ceiling;
    ceiling.apply_logical_size(100, 50);
    ceiling.apply_buffer_scale(2);
    ceiling.apply_buffer_scale(16);
    GLINTFX_CHECK(ceiling.pixel_size().width == 1600);
    GLINTFX_CHECK(ceiling.pixel_size().height == 800);
}

GLINTFX_TEST(out_of_range_fractional_scale_is_ignored_and_keeps_the_previous_value) {
    for (const std::uint32_t hostile : k_hostile_fractional) {
        window_state state;
        state.apply_logical_size(100, 50);
        state.apply_fractional_scale(180);
        state.apply_fractional_scale(hostile);

        GLINTFX_CHECK(state.pixel_size().width == 150);
        GLINTFX_CHECK(state.pixel_size().height == 75);
    }
}

GLINTFX_TEST(out_of_range_buffer_scale_is_ignored_and_keeps_the_previous_value) {
    for (const std::uint32_t hostile : k_hostile_buffer_scale) {
        window_state state;
        state.apply_logical_size(100, 50);
        state.apply_buffer_scale(2);
        state.apply_buffer_scale(hostile);

        GLINTFX_CHECK(state.pixel_size().width == 200);
        GLINTFX_CHECK(state.pixel_size().height == 100);
    }
}

GLINTFX_TEST(out_of_range_dpi_is_ignored_and_keeps_the_previous_value) {
    for (const std::uint32_t hostile : k_hostile_dpi) {
        window_state state;
        state.apply_logical_size(100, 50);
        state.apply_dpi(144);
        state.apply_dpi(hostile);

        GLINTFX_CHECK(state.pixel_size().width == 150);
        GLINTFX_CHECK(state.pixel_size().height == 75);
    }
}

GLINTFX_TEST(dpi_bounds_are_accepted_at_forty_eight_and_nine_hundred_sixty) {
    // 48 DPI is the floor (0.5x): 100x50 -> 50x25.
    window_state floor;
    floor.apply_logical_size(100, 50);
    floor.apply_dpi(48);
    GLINTFX_CHECK(floor.pixel_size().width == 50);
    GLINTFX_CHECK(floor.pixel_size().height == 25);

    // 960 DPI is the ceiling (10x): 100x50 -> 1000x500.
    window_state ceiling;
    ceiling.apply_logical_size(100, 50);
    ceiling.apply_dpi(960);
    GLINTFX_CHECK(ceiling.pixel_size().width == 1000);
    GLINTFX_CHECK(ceiling.pixel_size().height == 500);
}

GLINTFX_TEST(pixel_size_saturates_at_uint32_max_instead_of_wrapping) {
    // logical 4294967295 at 2x is 8589934590, which does not fit in
    // uint32. Today the cast truncates it to 4294967294; the contract is
    // saturation at UINT32_MAX.
    window_state integer;
    integer.apply_logical_size(UINT32_MAX, 1);
    integer.apply_buffer_scale(2);
    GLINTFX_CHECK(integer.pixel_size().width == UINT32_MAX);
    GLINTFX_CHECK(integer.pixel_size().height == 2);

    window_state fractional;
    fractional.apply_logical_size(UINT32_MAX, UINT32_MAX);
    fractional.apply_fractional_scale(1920);
    GLINTFX_CHECK(fractional.pixel_size().width == UINT32_MAX);
    GLINTFX_CHECK(fractional.pixel_size().height == UINT32_MAX);
}
