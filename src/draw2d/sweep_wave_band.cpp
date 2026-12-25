// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/sweep_wave_band.hpp"

namespace glintfx::draw2d {

namespace {

// Appends one id to a buffer that may grow. False when the allocator refused.
bool append_id(const batch_allocator &allocator, pod_buffer<std::uint32_t> &out,
               std::uint32_t id) noexcept {
    if (!ensure_room(allocator, out, 1)) {
        return false;
    }
    out.data[out.size++] = id;
    return true;
}

// In-order walk of the subtree at t, keeping only the nodes whose side is 0. A node with side > 0
// (or < 0) hides its own subtree on that side, so the walk goes to the other side only.
// NOLINTNEXTLINE(misc-no-recursion) reason: bounded by k_aa_max_depth.
bool collect_from(const band_query &query, std::uint32_t t,
                  pod_buffer<std::uint32_t> &out) noexcept {
    if (t == 0) {
        return true;
    }
    const aa_node &node = query.tree.nodes.data[t];
    const int side = side_of_point(query.view, query.point, node.seg);
    if (side > 0) {
        return collect_from(query, node.right, out);
    }
    if (side < 0) {
        return collect_from(query, node.left, out);
    }
    return collect_from(query, node.left, out) && append_id(query.allocator, out, node.seg) &&
           collect_from(query, node.right, out);
}

} // namespace

bool collect_band(const band_query &query, pod_buffer<std::uint32_t> &out) noexcept {
    return collect_from(query, query.tree.root, out);
}

bool find_below(const band_query &query, std::uint32_t &out) noexcept {
    bool found = false;
    std::uint32_t t = query.tree.root;
    while (t != 0) {
        const aa_node &node = query.tree.nodes.data[t];
        if (side_of_point(query.view, query.point, node.seg) > 0) {
            out = node.seg;
            found = true;
            t = node.right;
        } else {
            t = node.left;
        }
    }
    return found;
}

bool find_above(const band_query &query, std::uint32_t &out) noexcept {
    bool found = false;
    std::uint32_t t = query.tree.root;
    while (t != 0) {
        const aa_node &node = query.tree.nodes.data[t];
        if (side_of_point(query.view, query.point, node.seg) < 0) {
            out = node.seg;
            found = true;
            t = node.left;
        } else {
            t = node.right;
        }
    }
    return found;
}

} // namespace glintfx::draw2d
