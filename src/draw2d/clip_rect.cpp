// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/clip_rect.hpp"

#include <algorithm>
#include <cmath>

// draw2d/clip_rect.cpp - R2D-CLIP-RECT C1, the implementation of the rules stated in
// clip_rect.hpp. Each function does one thing; the rounding, the clamp, the intersection and the
// y flip are separate atoms.

namespace glintfx::draw2d {
namespace {

struct pixel_span {
    std::int32_t start;
    std::int32_t length;
};

// The one canonical empty box: any zero or negative extent collapses to {0,0,0,0}.
clip_box canonical_clip_box(std::int32_t x, std::int32_t y, std::int32_t w,
                            std::int32_t h) noexcept {
    if (w <= 0 || h <= 0) {
        return clip_box{};
    }
    return clip_box{x, y, w, h};
}

bool any_nan(const gltfx_rect_screen &rect) noexcept {
    return std::isnan(rect.corner.x) || std::isnan(rect.corner.y) || std::isnan(rect.size.x) ||
           std::isnan(rect.size.y);
}

bool any_infinite(const gltfx_rect_screen &rect) noexcept {
    return std::isinf(rect.corner.x) || std::isinf(rect.corner.y) || std::isinf(rect.size.x) ||
           std::isinf(rect.size.y);
}

// Start and length of one axis in pixels: both edges go through the same rounding, and the
// length is the difference of the two indices, so adjacent clips meet exactly.
pixel_span axis_pixel_span(double start, double length, std::int32_t extent) noexcept {
    const std::int32_t first = pixel_edge_index(start, extent);
    const std::int32_t end = pixel_edge_index(start + length, extent);
    return pixel_span{first, std::max(end - first, 0)};
}

} // namespace

clip_box empty_clip_box() noexcept { return clip_box{}; }

clip_box surface_clip_box(std::int32_t width, std::int32_t height) noexcept {
    return canonical_clip_box(0, 0, std::max(width, 0), std::max(height, 0));
}

bool is_empty_clip(const clip_box &box) noexcept { return box.w <= 0 || box.h <= 0; }

clip_refusal refuse_rect(const gltfx_rect_screen &rect) noexcept {
    if (any_nan(rect)) {
        return clip_refusal::not_a_number;
    }
    if (any_infinite(rect)) {
        return clip_refusal::infinite;
    }
    // Negative zero is not negative: -0.0f < 0.0f is false, so it is an empty clip, not a refusal.
    if (rect.size.x < 0.0f || rect.size.y < 0.0f) {
        return clip_refusal::negative_size;
    }
    return clip_refusal::none;
}

std::int32_t pixel_edge_index(double edge, std::int32_t extent) noexcept {
    // Rounding in double, on a finite value, BEFORE any integer conversion.
    const double first = std::ceil(edge - 0.5);
    if (first <= 0.0) {
        return 0;
    }
    if (first >= static_cast<double>(extent)) {
        return extent;
    }
    return static_cast<std::int32_t>(first);
}

clip_snap snap_rect_to_pixels(const gltfx_rect_screen &rect, std::int32_t width,
                              std::int32_t height) noexcept {
    const clip_refusal refusal = refuse_rect(rect);
    if (refusal != clip_refusal::none) {
        return clip_snap{clip_box{}, refusal};
    }
    const std::int32_t extent_w = std::max(width, 0);
    const std::int32_t extent_h = std::max(height, 0);
    // Widened to double BEFORE the sum: a float sum can overflow to infinity where double does not.
    const pixel_span xs = axis_pixel_span(static_cast<double>(rect.corner.x),
                                          static_cast<double>(rect.size.x), extent_w);
    const pixel_span ys = axis_pixel_span(static_cast<double>(rect.corner.y),
                                          static_cast<double>(rect.size.y), extent_h);
    return clip_snap{canonical_clip_box(xs.start, ys.start, xs.length, ys.length),
                     clip_refusal::none};
}

clip_box intersect_clip(const clip_box &outer, const clip_box &inner) noexcept {
    if (is_empty_clip(outer) || is_empty_clip(inner)) {
        return clip_box{};
    }
    const std::int32_t left = std::max(outer.x, inner.x);
    const std::int32_t top = std::max(outer.y, inner.y);
    const std::int32_t right = std::min(outer.x + outer.w, inner.x + inner.w);
    const std::int32_t bottom = std::min(outer.y + outer.h, inner.y + inner.h);
    return canonical_clip_box(left, top, right - left, bottom - top);
}

clip_scissor to_gl_scissor(const clip_box &box, std::int32_t surface_height) noexcept {
    if (is_empty_clip(box)) {
        return clip_scissor{};
    }
    return clip_scissor{box.x, surface_height - (box.y + box.h), box.w, box.h};
}

} // namespace glintfx::draw2d
