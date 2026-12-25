// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <print>

#include "gfss/color_interp.hpp"
#include <glintfx/core/color.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// gfss_color_interp_test.cpp - ANIM-INTERPOLATE IN-3 (TODO.md, W9-B;
// decision cto-interp-in3.md, section 5, rows C1 to C9). Written before
// the implementation (GL-20).
//
// Oracle (GL-40): every expected number below comes from outside the
// product. Lines with linear values are the output of the independent
// Python script of cto-interp-in3.md Appendix A (python3 -I), which uses
// the published Oklab matrices of Bjorn Ottosson
// (https://bottosson.github.io/posts/oklab/) and the CSS Color 4 section
// 13 rule (https://www.w3.org/TR/css-color-4/#interpolation): premultiply,
// blend, undo the premultiplication, return out-of-gamut RGB as it is.
// The analytic rows (C2, C5, C1) need no matrix at all. The test never
// re-implements the matrix and never reads the value it tests as its
// own expectation.

namespace {

using glintfx::gltfx_rgba;
using glintfx::style::detail::interpolate_color_oklab;

constexpr double k_tolerance = 1e-4;

gltfx_rgba rgba_of(float red, float green, float blue, float alpha) {
    return gltfx_rgba{red, green, blue, alpha};
}

// Asserts that `got` equals the expected linear value within the declared
// tolerance (1e-4 on linear light, the cto-interp-in3.md section 5 rule).
void check_linear_near(const gltfx_rgba &got, double red, double green, double blue, double alpha) {
    GLINTFX_CHECK(std::abs(static_cast<double>(got.red) - red) < k_tolerance);
    GLINTFX_CHECK(std::abs(static_cast<double>(got.green) - green) < k_tolerance);
    GLINTFX_CHECK(std::abs(static_cast<double>(got.blue) - blue) < k_tolerance);
    GLINTFX_CHECK(std::abs(static_cast<double>(got.alpha) - alpha) < k_tolerance);
}

// Bit-exact comparison, member by member: each float is compared through its
// bit pattern, so -0.0 differs from 0.0 and NaN payloads count, as memcmp did.
bool same_bits(const gltfx_rgba &first, const gltfx_rgba &second) {
    static_assert(sizeof(gltfx_rgba) == 4 * sizeof(float),
                  "gltfx_rgba gained a member: extend same_bits");
    return std::bit_cast<std::uint32_t>(first.red) == std::bit_cast<std::uint32_t>(second.red) &&
           std::bit_cast<std::uint32_t>(first.green) ==
               std::bit_cast<std::uint32_t>(second.green) &&
           std::bit_cast<std::uint32_t>(first.blue) == std::bit_cast<std::uint32_t>(second.blue) &&
           std::bit_cast<std::uint32_t>(first.alpha) == std::bit_cast<std::uint32_t>(second.alpha);
}

} // namespace

// C1: t = 0 and t = 1 return the two ends bit for bit, for the reference
// pairs of C2 to C9 and for an HDR end (red 4.0, brighter than white).
GLINTFX_TEST(gltfx_color_interp_c1_ends_are_bit_exact) {
    const gltfx_rgba white = rgba_of(1.0F, 1.0F, 1.0F, 1.0F);
    const gltfx_rgba black = rgba_of(0.0F, 0.0F, 0.0F, 1.0F);
    const gltfx_rgba red = rgba_of(1.0F, 0.0F, 0.0F, 1.0F);
    const gltfx_rgba blue = rgba_of(0.0F, 0.0F, 1.0F, 1.0F);
    const gltfx_rgba clear = rgba_of(0.0F, 0.0F, 0.0F, 0.0F);
    const gltfx_rgba hdr_red = rgba_of(4.0F, 0.0F, 0.0F, 1.0F);
    const gltfx_rgba pink = rgba_of(1.0F, 0.0F, 0.0F, 0.2F);
    const gltfx_rgba pairs[][2] = {{white, black}, {red, blue},     {red, clear},
                                   {clear, clear}, {hdr_red, blue}, {pink, red}};
    std::size_t counted = 0;
    for (const auto &pair : pairs) {
        GLINTFX_CHECK(same_bits(interpolate_color_oklab(pair[0], pair[1], 0.0), pair[0]));
        GLINTFX_CHECK(same_bits(interpolate_color_oklab(pair[0], pair[1], 1.0), pair[1]));
        ++counted;
    }
    std::println("color interp C1 rows: {}", counted);
    GLINTFX_CHECK(counted > 0);
}

// C2: white to black at t = 0.5 is the analytic grey, linear 0.125 (L = 0.5).
GLINTFX_TEST(gltfx_color_interp_c2_white_to_black_midpoint_is_analytic_grey) {
    const gltfx_rgba got = interpolate_color_oklab(rgba_of(1, 1, 1, 1), rgba_of(0, 0, 0, 1), 0.5);
    check_linear_near(got, 0.125, 0.125, 0.125, 1.0);
}

// C3: red to blue at t = 0.5, Appendix A. The browser's sRGB midpoint is
// (128, 0, 128); this product keeps the Oklab midpoint on purpose (D1).
GLINTFX_TEST(gltfx_color_interp_c3_red_to_blue_midpoint_matches_oklab_oracle) {
    const gltfx_rgba got = interpolate_color_oklab(rgba_of(1, 0, 0, 1), rgba_of(0, 0, 1, 1), 0.5);
    check_linear_near(got, 0.263734, 0.086572, 0.362824, 1.0);
}

// C4: red to transparent at t = 0.5 keeps the red (no dark fringe).
GLINTFX_TEST(gltfx_color_interp_c4_red_to_transparent_keeps_the_hue) {
    const gltfx_rgba got = interpolate_color_oklab(rgba_of(1, 0, 0, 1), rgba_of(0, 0, 0, 0), 0.5);
    check_linear_near(got, 1.0, 0.0, 0.0, 0.5);
}

// C5: transparent to transparent at t = 0.5 is the zero colour, with no NaN.
GLINTFX_TEST(gltfx_color_interp_c5_transparent_to_transparent_has_no_nan) {
    const gltfx_rgba got = interpolate_color_oklab(rgba_of(0, 0, 0, 0), rgba_of(0, 0, 0, 0), 0.5);
    check_linear_near(got, 0.0, 0.0, 0.0, 0.0);
}

// C6: extrapolation t = 1.5. RGB is not clipped (CSS Color 4 section 14.1),
// and alpha stays at 1.
GLINTFX_TEST(gltfx_color_interp_c6_extrapolation_is_not_clipped) {
    const gltfx_rgba got = interpolate_color_oklab(rgba_of(1, 0, 0, 1), rgba_of(0, 0, 1, 1), 1.5);
    check_linear_near(got, 0.067487, -0.231968, 2.002152, 1.0);
}

// C7: alpha interpolated below zero (1 -> 0.2 at t = 1.5 gives -0.2): the
// result is the zero colour, never an inverted colour (D1 item 5).
GLINTFX_TEST(gltfx_color_interp_c7_negative_alpha_gives_the_zero_colour) {
    const gltfx_rgba got =
        interpolate_color_oklab(rgba_of(1, 0, 0, 1), rgba_of(1, 0, 0, 0.2F), 1.5);
    check_linear_near(got, 0.0, 0.0, 0.0, 0.0);
}

// C8: alpha above one (0.5 -> 1 at t = 1.5 gives 1.25) is clamped to 1.
GLINTFX_TEST(gltfx_color_interp_c8_alpha_is_clamped_to_one) {
    const gltfx_rgba got =
        interpolate_color_oklab(rgba_of(1, 0, 0, 0.5F), rgba_of(1, 0, 0, 1), 1.5);
    check_linear_near(got, 1.0, 0.0, 0.0, 1.0);
}

// C9: sRGB8 (255, 0, 64) to white at t = 0.55 leaves the sRGB cube on the
// way (red 1.110466). Proves that the interpolation does not map the gamut.
GLINTFX_TEST(gltfx_color_interp_c9_midpoint_leaves_the_gamut_unclipped) {
    // Blue 64/255 through the sRGB decoding curve: 0.0513058 linear (Appendix A's s2l).
    const gltfx_rgba got =
        interpolate_color_oklab(rgba_of(1.0F, 0.0F, 0.0513058F, 1.0F), rgba_of(1, 1, 1, 1), 0.55);
    check_linear_near(got, 1.110466, 0.403714, 0.395089, 1.0);
}
