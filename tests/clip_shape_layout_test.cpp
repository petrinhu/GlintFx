// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdint>
#include <type_traits>

#include <glintfx/draw2d/clip_shape.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// clip_shape_layout_test.cpp - R2D-CLIP-SHAPE, slice F4 (plan section 5): the frozen layout of the
// PUBLIC value types of push_clip_shape(), in draw2d/clip_shape.hpp. The field order and the
// offsets ARE the contract (docs/api-conventions.md: a new field is not a compatible ABI addition),
// so each is pinned here by static_assert, and again at run time so a failure reaches the report.
// The names and the order were approved by the leader on 26/12/2026 (CTO decision section 2b).

static_assert(std::is_aggregate_v<glintfx::gltfx_clip_radius>,
              "gltfx_clip_radius must stay an aggregate: the layout IS the contract");
static_assert(std::is_aggregate_v<glintfx::gltfx_clip_corners>,
              "gltfx_clip_corners must stay an aggregate: the layout IS the contract");
static_assert(std::is_aggregate_v<glintfx::gltfx_clip_shape>,
              "gltfx_clip_shape must stay an aggregate: the layout IS the contract");
static_assert(std::is_trivially_copyable_v<glintfx::gltfx_clip_shape>,
              "gltfx_clip_shape must stay a value: no owned resource");
static_assert(std::is_standard_layout_v<glintfx::gltfx_clip_shape>,
              "gltfx_clip_shape must stay standard layout (fixed field offsets)");

// The edge is one byte, and append-only: smooth is zero, so a value-initialised shape is smooth.
static_assert(std::is_same_v<std::underlying_type_t<glintfx::gltfx_clip_edge>, std::uint8_t>,
              "gltfx_clip_edge must stay a std::uint8_t enum");
static_assert(static_cast<std::uint8_t>(glintfx::gltfx_clip_edge::smooth) == 0,
              "smooth must stay zero: a value-initialised shape is the smooth one");
static_assert(static_cast<std::uint8_t>(glintfx::gltfx_clip_edge::hard) == 1, "hard must stay one");

// Field types: screen precision for the radii (the family of gltfx_rect_screen), the public
// rectangle and the public angle as they are.
static_assert(std::is_same_v<decltype(glintfx::gltfx_clip_radius::x), float>,
              "a radius is single precision, as the screen family is");
static_assert(std::is_same_v<decltype(glintfx::gltfx_clip_radius::y), float>,
              "a radius is single precision, as the screen family is");
static_assert(std::is_same_v<decltype(glintfx::gltfx_clip_shape::rect), glintfx::gltfx_rect_screen>,
              "the box of a shape is gltfx_rect_screen");
static_assert(std::is_same_v<decltype(glintfx::gltfx_clip_shape::turn), glintfx::gltfx_angle>,
              "the turn of a shape is gltfx_angle, never a bare number");
static_assert(std::is_same_v<decltype(glintfx::gltfx_clip_shape::edge), glintfx::gltfx_clip_edge>,
              "the edge of a shape is gltfx_clip_edge");

// Field order and offsets: rect, corners, turn, edge. The corners are top left, top right, bottom
// right, bottom left, each with its horizontal radius x then its vertical radius y.
static_assert(offsetof(glintfx::gltfx_clip_shape, rect) == 0, "rect must stay the first field");
static_assert(offsetof(glintfx::gltfx_clip_shape, corners) == 16,
              "corners start right after the rect (two vec2 of floats = 16 bytes)");
static_assert(offsetof(glintfx::gltfx_clip_shape, turn) == 48,
              "turn starts right after the four radii (8 floats = 32 bytes)");
static_assert(offsetof(glintfx::gltfx_clip_shape, edge) == 56,
              "edge follows the turn (one double = 8 bytes)");
static_assert(offsetof(glintfx::gltfx_clip_corners, top_left) == 0, "top_left is first");
static_assert(offsetof(glintfx::gltfx_clip_corners, top_right) == 8, "top_right follows top_left");
static_assert(offsetof(glintfx::gltfx_clip_corners, bottom_right) == 16,
              "bottom_right follows top_right");
static_assert(offsetof(glintfx::gltfx_clip_corners, bottom_left) == 24, "bottom_left is last");
static_assert(sizeof(glintfx::gltfx_clip_radius) == 2 * sizeof(float),
              "a radius is two floats: x then y");
static_assert(sizeof(glintfx::gltfx_clip_corners) == 4 * sizeof(glintfx::gltfx_clip_radius),
              "the four corners are four radii, with no padding between them");
static_assert(sizeof(glintfx::gltfx_clip_shape) == 64,
              "the public shape is 64 bytes: rect 16, corners 32, turn 8, edge 1 and padding 7");
static_assert(alignof(glintfx::gltfx_clip_shape) == alignof(double),
              "alignment follows the double of the turn");

GLINTFX_TEST(clip_shape_layout_matches_the_frozen_offsets_at_run_time) {
    GLINTFX_CHECK_EQ(offsetof(glintfx::gltfx_clip_shape, rect), std::size_t{0});
    GLINTFX_CHECK_EQ(offsetof(glintfx::gltfx_clip_shape, corners), std::size_t{16});
    GLINTFX_CHECK_EQ(offsetof(glintfx::gltfx_clip_shape, turn), std::size_t{48});
    GLINTFX_CHECK_EQ(offsetof(glintfx::gltfx_clip_shape, edge), std::size_t{56});
    GLINTFX_CHECK_EQ(sizeof(glintfx::gltfx_clip_shape), std::size_t{64});
    GLINTFX_CHECK_EQ(sizeof(glintfx::gltfx_clip_corners), std::size_t{32});
    GLINTFX_CHECK_EQ(sizeof(glintfx::gltfx_clip_radius), std::size_t{8});
}

GLINTFX_TEST(clip_shape_value_initialised_is_the_empty_smooth_shape) {
    const glintfx::gltfx_clip_shape shape{};
    GLINTFX_CHECK(shape.edge == glintfx::gltfx_clip_edge::smooth);
    GLINTFX_CHECK_EQ(shape.rect.size.x, 0.0F);
    GLINTFX_CHECK_EQ(shape.rect.size.y, 0.0F);
    GLINTFX_CHECK_EQ(shape.turn.radians, 0.0);
    GLINTFX_CHECK_EQ(shape.corners.bottom_left.x, 0.0F);
    GLINTFX_CHECK_EQ(shape.corners.top_right.y, 0.0F);
}
