// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/polygon_pair.hpp"

#include <iterator>

#include "draw2d/exact_cross.hpp"
#include "draw2d/polygon_cross_point.hpp"

namespace glintfx::draw2d {

namespace {

using glintfx::gltfx_vec2_world;

// The side of point p with respect to the line a-b, exactly: -1, 0 or +1.
int side_of(gltfx_vec2_world a, gltfx_vec2_world b, gltfx_vec2_world p) noexcept {
    return exact_cross(a, b, a, p).sign;
}

// Strictly between the ends a and b of a segment that p lies on: the lexicographic order runs along
// a line, so this is "inside the segment and not one of its ends".
bool strictly_inside(gltfx_vec2_world p, const polygon_edge &e) noexcept {
    const gltfx_vec2_world lo = point_before(e.to, e.from) ? e.to : e.from;
    const gltfx_vec2_world hi = point_before(e.to, e.from) ? e.from : e.to;
    return point_before(lo, p) && point_before(p, hi);
}

void push_split(pair_outcome &out, std::uint32_t target, gltfx_vec2_world point) noexcept {
    // The guard is unreachable for valid input (at most two splits per pair); it keeps the write
    // inside the array for any input, and it is the bound the static analyzer could not see.
    if (out.split_count < std::size(out.splits)) {
        out.splits[out.split_count] = pair_split{target, point};
        ++out.split_count;
    }
}

// Two collinear edges: each endpoint of one that lies strictly inside the other is a counted touch,
// and splits the other edge there. At most two, as the overlap has two ends.
pair_outcome collinear_outcome(const polygon_edge &first, const polygon_edge &second) noexcept {
    pair_outcome out;
    const gltfx_vec2_world second_ends[2] = {second.from, second.to};
    for (const gltfx_vec2_world p : second_ends) {
        if (strictly_inside(p, first)) {
            push_split(out, 0, p);
        }
    }
    const gltfx_vec2_world first_ends[2] = {first.from, first.to};
    for (const gltfx_vec2_world p : first_ends) {
        if (strictly_inside(p, second)) {
            push_split(out, 1, p);
        }
    }
    out.counted = out.split_count;
    return out;
}

// Two edges that cross at one interior point of both: one counted crossing, both edges split at the
// same rounded point.
pair_outcome crossing_outcome(const polygon_edge &first, const polygon_edge &second) noexcept {
    pair_outcome out;
    const gltfx_vec2_world q = crossing_point_single(first.from, first.to, second.from, second.to);
    push_split(out, 0, q);
    push_split(out, 1, q);
    out.counted = 1;
    return out;
}

// Not collinear and not a proper crossing: an endpoint of one edge that lies on the other edge's
// line and strictly inside its segment. Shared ends are not inside and count nothing.
pair_outcome touch_outcome(const polygon_edge &first, const polygon_edge &second) noexcept {
    pair_outcome out;
    const gltfx_vec2_world second_ends[2] = {second.from, second.to};
    for (const gltfx_vec2_world p : second_ends) {
        if (side_of(first.from, first.to, p) == 0 && strictly_inside(p, first)) {
            push_split(out, 0, p);
        }
    }
    const gltfx_vec2_world first_ends[2] = {first.from, first.to};
    for (const gltfx_vec2_world p : first_ends) {
        if (side_of(second.from, second.to, p) == 0 && strictly_inside(p, second)) {
            push_split(out, 1, p);
        }
    }
    out.counted = out.split_count;
    return out;
}

} // namespace

pair_outcome classify_pair(const polygon_edge &first, const polygon_edge &second) noexcept {
    const int s1 = side_of(first.from, first.to, second.from);
    const int s2 = side_of(first.from, first.to, second.to);
    if (s1 == 0 && s2 == 0) {
        return collinear_outcome(first, second);
    }
    if (s1 * s2 > 0) {
        return pair_outcome{};
    }
    const int s3 = side_of(second.from, second.to, first.from);
    const int s4 = side_of(second.from, second.to, first.to);
    if (s3 * s4 > 0) {
        return pair_outcome{};
    }
    if (s1 * s2 < 0 && s3 * s4 < 0) {
        return crossing_outcome(first, second);
    }
    return touch_outcome(first, second);
}

} // namespace glintfx::draw2d
