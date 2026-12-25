// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstdint>
#include <span>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/wayland/drawn_arrow.hpp"

// wayland_drawn_arrow_test.cpp - WL-POINTER atom 12 (ordem-wl-entrada.md section 2.2):
// the arrow we draw when the system has no cursor shape. Its own shape: a triangle whose
// tip is the top-left pixel; its border is opaque black, its fill opaque white, and the
// pixels outside, including the cut bottom-right corner, are transparent.

namespace {

constexpr std::uint32_t k_black = 0xFF000000U;
constexpr std::uint32_t k_white = 0xFFFFFFFFU;
constexpr std::uint32_t k_clear = 0x00000000U;
constexpr std::size_t k_pixels =
    static_cast<std::size_t>(glintfx::platform::k_arrow_side) * glintfx::platform::k_arrow_side;

std::uint32_t pixel_at(std::span<const std::uint32_t> argb, int x, int y) {
    return argb[static_cast<std::size_t>(y) * glintfx::platform::k_arrow_side +
                static_cast<std::size_t>(x)];
}

} // namespace

GLINTFX_TEST(the_arrow_has_a_border_a_fill_and_a_clear_corner) {
    std::array<std::uint32_t, k_pixels> argb{};
    glintfx::platform::paint_arrow(argb);

    GLINTFX_CHECK(pixel_at(argb, 0, 0) == k_black);   // the tip is on the border
    GLINTFX_CHECK(pixel_at(argb, 1, 5) == k_white);   // inside, away from the edges
    GLINTFX_CHECK(pixel_at(argb, 20, 5) == k_clear);  // outside the triangle
    GLINTFX_CHECK(pixel_at(argb, 23, 23) == k_clear); // the cut corner
}

GLINTFX_TEST(a_span_of_the_wrong_size_is_left_untouched) {
    std::array<std::uint32_t, 4> small{7, 7, 7, 7};

    glintfx::platform::paint_arrow(small);

    GLINTFX_CHECK(small[0] == 7);
    GLINTFX_CHECK(small[3] == 7);
}
