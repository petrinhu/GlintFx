// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/monotone_triangles.hpp"

#include "draw2d/exact_cross.hpp"

// draw2d/monotone_triangles.cpp - R2D-FILL-POLYGON, P6 (Emenda 18, section 2). The linear stack of
// de Berg et al. (3.3), per region, with the inside test strict: a diagonal that is not strictly
// inside (zero or the wrong side) is never taken, so no triangle has zero area. Every triangle is
// written counterclockwise, by the sign of its own exact product; the stack holds indexes only.
namespace glintfx::draw2d {
namespace {

using index = std::uint32_t;

// The state of one call: the stack of the region being cut, the output, and the report.
struct triangulation {
    // reason: reference members, bound by aggregate init at every construction site.
    // cppcheck-suppress uninitMemberVarNoCtor
    const batch_allocator &allocator;
    const monotone_set &set;
    triangle_report &report;
    pod_buffer<index> &out;
    pod_buffer<index> stack{};
};

int sign_of(int value) noexcept { return (value > 0) - (value < 0); }

glintfx::gltfx_vec2_world at(const triangulation &t, index i) noexcept {
    return t.set.monotone_points.data[i].at;
}

monotone_chain chain_of(const triangulation &t, index i) noexcept {
    return t.set.monotone_points.data[i].chain;
}

// The sign of the turn a, b, p, counted as one exact predicate.
int turn_of(triangulation &t, index a, index b, index p) noexcept {
    ++t.report.predicate_calls;
    return sign_of(exact_cross(at(t, a), at(t, b), at(t, b), at(t, p)).sign);
}

boundary_status push(triangulation &t, index i) noexcept {
    if (!ensure_room(t.allocator, t.stack, 1)) {
        return boundary_status::out_of_memory;
    }
    t.stack.data[t.stack.size++] = i;
    ++t.report.stack_pushes;
    return boundary_status::ok;
}

index pop(triangulation &t) noexcept {
    ++t.report.stack_pops;
    return t.stack.data[--t.stack.size];
}

// Writes the triangle a, b, c in counterclockwise order. `turn` is the sign of (a, b, c): zero is a
// degenerate triangle, which the stack never builds, so it is a fault.
boundary_status emit(triangulation &t, index a, index b, index c, int turn) noexcept {
    if (turn == 0) {
        return boundary_status::fault;
    }
    if (!ensure_room(t.allocator, t.out, 3)) {
        return boundary_status::out_of_memory;
    }
    const index order[3] = {a, turn > 0 ? b : c, turn > 0 ? c : b};
    for (const index v : order) {
        t.out.data[t.out.size++] = v;
    }
    ++t.report.triangles;
    return boundary_status::ok;
}

// The new point is on the chain of the top: pop while the diagonal to the top is strictly inside
// (the sign of the chain: positive on a lower chain, negative on an upper one), emit the triangle
// of each step, then push the last popped point and the new one.
boundary_status same_chain_step(triangulation &t, index uj) noexcept {
    const int inside = chain_of(t, uj) == monotone_chain::lower ? 1 : -1;
    index a = pop(t);
    while (t.stack.size > 0) {
        const index b = t.stack.data[t.stack.size - 1];
        const int s = turn_of(t, b, a, uj);
        if (s != inside) {
            break;
        }
        const boundary_status st = emit(t, b, a, uj, s);
        if (st != boundary_status::ok) {
            return st;
        }
        a = b;
        pop(t);
    }
    const boundary_status st = push(t, a);
    return st != boundary_status::ok ? st : push(t, uj);
}

// The new point is on the other chain: pop everything, one triangle per pair of neighbours popped,
// then the old top and the new point are the stack.
boundary_status opposite_step(triangulation &t, index uj) noexcept {
    const index first = t.stack.data[t.stack.size - 1];
    index prev = pop(t);
    while (t.stack.size > 0) {
        const index cur = pop(t);
        const boundary_status st = emit(t, prev, cur, uj, turn_of(t, prev, cur, uj));
        if (st != boundary_status::ok) {
            return st;
        }
        prev = cur;
    }
    const boundary_status st = push(t, first);
    return st != boundary_status::ok ? st : push(t, uj);
}

// The last point of the region closes the stack: one triangle per pair of neighbours in the stack.
boundary_status close_region(triangulation &t, index last) noexcept {
    for (std::size_t i = 0; i + 1 < t.stack.size; ++i) {
        const index a = t.stack.data[i];
        const index b = t.stack.data[i + 1];
        const boundary_status st = emit(t, a, b, last, turn_of(t, a, b, last));
        if (st != boundary_status::ok) {
            return st;
        }
    }
    return boundary_status::ok;
}

// One region, the points begin .. end - 1 of the set, in point_before order.
boundary_status triangulate_region(triangulation &t, index begin, index end) noexcept {
    if (end - begin < 3) {
        return boundary_status::fault;
    }
    t.stack.size = 0;
    boundary_status st = push(t, begin);
    st = st != boundary_status::ok ? st : push(t, begin + 1);
    for (index j = begin + 2; j + 1 < end && st == boundary_status::ok; ++j) {
        if (chain_of(t, j) == monotone_chain::extreme ||
            chain_of(t, t.stack.data[t.stack.size - 1]) == monotone_chain::extreme) {
            return boundary_status::fault;
        }
        st = chain_of(t, j) == chain_of(t, t.stack.data[t.stack.size - 1]) ? same_chain_step(t, j)
                                                                           : opposite_step(t, j);
    }
    return st == boundary_status::ok ? close_region(t, end - 1) : st;
}

} // namespace

boundary_status triangulate_monotone(const batch_allocator &allocator, const monotone_set &set,
                                     pod_buffer<std::uint32_t> &region_triangles,
                                     triangle_report &report) noexcept {
    region_triangles = {};
    report = {};
    triangulation t{allocator, set, report, region_triangles};
    boundary_status st = boundary_status::ok;
    index begin = 0;
    for (std::size_t r = 0; r < set.monotone_ends.size && st == boundary_status::ok; ++r) {
        const index end = set.monotone_ends.data[r];
        st = triangulate_region(t, begin, end);
        begin = end;
    }
    report.cost = report.predicate_calls + report.stack_pushes + report.stack_pops;
    if (t.stack.data != nullptr) {
        allocator.release(t.stack.data);
    }
    if (st != boundary_status::ok) {
        release_region_triangles(allocator, region_triangles);
    }
    return st;
}

void release_region_triangles(const batch_allocator &allocator,
                              pod_buffer<std::uint32_t> &region_triangles) noexcept {
    if (region_triangles.data != nullptr) {
        allocator.release(region_triangles.data);
    }
    region_triangles = {};
}

} // namespace glintfx::draw2d
