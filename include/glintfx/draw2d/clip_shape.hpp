// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/core/angle.hpp>
#include <glintfx/core/rect.hpp>

// draw2d/clip_shape.hpp - the value types of push_clip_shape(). They
// are plain aggregates, and their layout IS the public contract: the field order and the offsets
// are frozen by clip_shape_layout_test.cpp (static_asserts). A field added at the end changes the
// size a consumer's program was compiled against, and a reorder changes the offsets; neither is a
// compatible ABI change, so nothing here is appended or reordered without a review.
//
// THE SHAPE is an axis-aligned rectangle in SCREEN pixels (origin top left, y down), four corners
// with a horizontal and a vertical radius each, a turn about the rectangle's centre, and an edge
// mode. A value-initialised shape is the empty smooth shape: every number is zero, and the edge
// is smooth (value 0).
//
// THE CORNERS are ordered top left, top right, bottom right, bottom left, clockwise on the screen,
// as CSS and Canvas order them. Each radius is {x, y}: the horizontal and the vertical radius of
// that corner. A zero radius on either axis makes a square corner.
//
// THE TURN is in radians through gltfx_angle, never a bare number. It follows gltfx_transform: a
// positive turn is the direction the transform uses for its rotation, which on the screen (y down)
// is clockwise.
//
// THE EDGE. smooth gives partial coverage in a band one pixel wide around the edge; hard takes a
// pixel whose centre is inside. Declared limits of the smooth band are stated with
// push_clip_shape().
//
// Nothing here is refused by the type itself: a NaN, an infinity or a negative size is refused by
// push_clip_shape(), which counts it in the frame report.

namespace glintfx {

enum class gltfx_clip_edge : std::uint8_t {
    smooth = 0,
    hard = 1,
};

// One corner's radius pair, in screen pixels.
struct gltfx_clip_radius {
    float x;
    float y;
};

// The four corners, in the order of the header comment above.
struct gltfx_clip_corners {
    gltfx_clip_radius top_left;
    gltfx_clip_radius top_right;
    gltfx_clip_radius bottom_right;
    gltfx_clip_radius bottom_left;
};

// A turned, rounded clip shape. Value-initialise it to start from the empty smooth shape.
struct gltfx_clip_shape {
    gltfx_rect_screen rect;
    gltfx_clip_corners corners;
    gltfx_angle turn;
    gltfx_clip_edge edge;
};

} // namespace glintfx
