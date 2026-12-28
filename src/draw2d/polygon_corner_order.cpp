// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/polygon_corner_order.hpp"

#include <algorithm>

#include "draw2d/polygon_edges.hpp"
#include "draw2d/polygon_piece.hpp"

namespace glintfx::draw2d {

namespace {

// The sector class of an edge end around its point: 0 a vertical edge arriving from below, 1 an
// edge leaving to the right, 2 a vertical edge leaving upward, 3 an edge arriving from the left.
// Classes 0 to 3 are the counterclockwise sweep from straight down, with the vertical ones last on
// each side, as the sweep's own order puts them.
int sector_class(const polygon_piece &seg, bool incoming) noexcept {
    const bool vertical = seg.left.x == seg.right.x;
    if (incoming) {
        return vertical ? 0 : 3;
    }
    return vertical ? 2 : 1;
}

// Within a class: the sweep's order on the right (class 1), or its mirror on the left (class 3),
// which turns the arriving edges counterclockwise; a vertical class holds one edge, so id decides.
bool same_class_before(sweep_side_view view, const corner_incidence &a, const corner_incidence &b,
                       int cls) noexcept {
    if (cls == 1) {
        return dir_less_right(view, a.edge, b.edge);
    }
    if (cls == 3) {
        return dir_less_left(view, b.edge, a.edge);
    }
    return a.edge < b.edge;
}

} // namespace

bool incidence_before(sweep_side_view view, const corner_incidence &a,
                      const corner_incidence &b) noexcept {
    if (!same_point(a.at, b.at)) {
        return point_before(a.at, b.at);
    }
    const int class_a = sector_class(view.segs[a.edge], a.incoming);
    const int class_b = sector_class(view.segs[b.edge], b.incoming);
    if (class_a != class_b) {
        return class_a < class_b;
    }
    return same_class_before(view, a, b, class_a);
}

void sort_incidences(std::span<corner_incidence> incidences, sweep_side_view view,
                     std::uint64_t &steps) noexcept {
    std::sort(incidences.begin(), incidences.end(),
              [view, &steps](const corner_incidence &a, const corner_incidence &b) noexcept {
                  ++steps;
                  return incidence_before(view, a, b);
              });
}

} // namespace glintfx::draw2d
