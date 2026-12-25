// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/polygon_rebuild.hpp"

#include <algorithm>

namespace glintfx::draw2d {

namespace {

bool event_before(const split_event &a, const split_event &b) noexcept {
    if (a.target != b.target) {
        return a.target < b.target;
    }
    return point_before(a.point, b.point);
}

// The points of one piece, in order along it: its two ends and the events that target it, with the
// coincident ones dropped. `points` is a scratch buffer, emptied first.
bool gather_points(const batch_allocator &allocator, const polygon_piece &piece,
                   const split_event *first, const split_event *last,
                   pod_buffer<gltfx_vec2_world> &points) noexcept {
    points.size = 0;
    if (!ensure_room(allocator, points, 2)) {
        return false;
    }
    points.data[points.size++] = piece.left;
    points.data[points.size++] = piece.right;
    for (const split_event *e = first; e != last; ++e) {
        if (!ensure_room(allocator, points, 1)) {
            return false;
        }
        points.data[points.size++] = e->point;
    }
    std::sort(points.data, points.data + points.size, point_before);
    return true;
}

// Writes the consecutive pairs of the sorted points as pieces of the given weight. False when `out`
// could not grow.
bool emit_consecutive(const batch_allocator &allocator, const pod_buffer<gltfx_vec2_world> &points,
                      std::int32_t weight, pod_buffer<polygon_piece> &out) noexcept {
    for (std::size_t k = 0; k + 1 < points.size; ++k) {
        const gltfx_vec2_world p = points.data[k];
        const gltfx_vec2_world q = points.data[k + 1];
        if (same_point(p, q)) {
            continue;
        }
        if (!ensure_room(allocator, out, 1)) {
            return false;
        }
        out.data[out.size++] = polygon_piece{p, q, weight};
    }
    return true;
}

} // namespace

bool rebuild_pieces(
    const batch_allocator &allocator, const pod_buffer<polygon_piece> &swept_pieces,
    // NOLINTNEXTLINE(misc-const-correctness) reason: written through .data (sorted in place).
    pod_buffer<split_event> &events, pod_buffer<polygon_piece> &out) noexcept {
    std::sort(events.data, events.data + events.size, event_before);
    pod_buffer<gltfx_vec2_world> points;
    bool ok = true;
    std::size_t next = 0;
    for (std::size_t k = 0; k < swept_pieces.size && ok; ++k) {
        const split_event *first = events.data + next;
        while (next < events.size && events.data[next].target == k) {
            ++next;
        }
        ok = gather_points(allocator, swept_pieces.data[k], first, events.data + next, points) &&
             emit_consecutive(allocator, points, swept_pieces.data[k].weight, out);
    }
    if (points.data != nullptr) {
        allocator.release(points.data);
    }
    return ok;
}

} // namespace glintfx::draw2d
