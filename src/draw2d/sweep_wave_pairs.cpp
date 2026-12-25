// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/sweep_wave_pairs.hpp"

#include <algorithm>
#include <iterator>

#include "draw2d/crossing_order.hpp"
#include "draw2d/polygon_pair.hpp"

namespace glintfx::draw2d {

namespace {

bool pair_less(const wave_pair &x, const wave_pair &y) noexcept {
    if (x.a != y.a) {
        return x.a < y.a;
    }
    return x.b < y.b;
}

bool same_pair(const wave_pair &x, const wave_pair &y) noexcept { return x.a == y.a && x.b == y.b; }

// The rounded point of a proper crossing against its exact crossing: true when they differ.
bool rounded_point_moved(const polygon_piece &a, const polygon_piece &b,
                         glintfx::gltfx_vec2_world rounded) noexcept {
    return compare_crossing_to_point(a.left, a.right, b.left, b.right, rounded) != 0;
}

bool append_cut(const batch_allocator &allocator, std::uint32_t target,
                glintfx::gltfx_vec2_world point, wave_result &out) noexcept {
    if (!ensure_room(allocator, out.cuts, 1)) {
        return false;
    }
    out.cuts.data[out.cuts.size++] = split_event{target, point};
    return true;
}

} // namespace

bool crosses_properly(const polygon_piece &a, const polygon_piece &b) noexcept {
    const pair_outcome outcome = classify_pair(piece_as_edge(a), piece_as_edge(b));
    return outcome.counted == 1 && outcome.split_count == 2;
}

bool add_pair(const batch_allocator &allocator, pod_buffer<wave_pair> &pairs, std::uint32_t x,
              std::uint32_t y) noexcept {
    if (!ensure_room(allocator, pairs, 1)) {
        return false;
    }
    pairs.data[pairs.size++] = x < y ? wave_pair{x, y} : wave_pair{y, x};
    return true;
}

void sort_unique_pairs(pod_buffer<wave_pair> &pairs) noexcept {
    std::sort(pairs.data, pairs.data + pairs.size, pair_less);
    const auto last = std::unique(pairs.data, pairs.data + pairs.size, same_pair);
    pairs.size = static_cast<std::size_t>(last - pairs.data);
}

bool cut_pair(const batch_allocator &allocator, const pod_buffer<polygon_piece> &swept_pieces,
              wave_pair pair, wave_result &out) noexcept {
    const polygon_piece &a = swept_pieces.data[pair.a];
    const polygon_piece &b = swept_pieces.data[pair.b];
    const pair_outcome outcome = classify_pair(piece_as_edge(a), piece_as_edge(b));
    out.counted += outcome.counted;
    const bool proper = outcome.counted == 1 && outcome.split_count == 2;
    if (proper && rounded_point_moved(a, b, outcome.splits[0].point)) {
        out.moved = true;
    }
    for (std::uint32_t k = 0; k < outcome.split_count && k < std::size(outcome.splits); ++k) {
        const pair_split &split = outcome.splits[k];
        const std::uint32_t target = split.target == 0 ? pair.a : pair.b;
        if (!append_cut(allocator, target, split.point, out)) {
            return false;
        }
    }
    return true;
}

} // namespace glintfx::draw2d
