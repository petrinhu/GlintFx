// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>
#include <print>
#include <span>
#include <string_view>

#include <glintfx/core/vec2.hpp>
#include <glintfx/draw2d/fill_rule.hpp>

#include "draw2d/crossing_order.hpp"
#include "draw2d/pod_buffer.hpp"
#include "draw2d/polygon_crossings.hpp"
#include "draw2d/polygon_edges.hpp"
#include "draw2d/polygon_piece.hpp"
#include "draw2d/polygon_winding.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// polygon_winding_test.cpp - R2D-FILL-POLYGON, P5 (D-WP1-0209, D-WP1-0224). The winding number of
// sample points and the two fill rules, on arrangements made by the sweep. The ORACLE is geometry
// written by hand: each sample is a half-integer point off every edge, and its winding and the rule
// answers are what the picture says (a square drawn ccw is +1 inside, a square repeated twice is
// +2, a hole turned the other way is 0, and so on). Nothing here reads the output of the rule code.
// Every check counts (GL-40); the number of checks is printed.
//
// RED, SEEN: the stub in src/draw2d/polygon_winding.cpp answers 0 and false; the assertions fail
// (log in .trabalho/w9b/fill/logs-p5/red.log).

using glintfx::gltfx_fill_rule;
using glintfx::gltfx_vec2_world;
using glintfx::draw2d::batch_allocator;
using glintfx::draw2d::crossing_report;
using glintfx::draw2d::crossing_status;
using glintfx::draw2d::default_batch_allocator;
using glintfx::draw2d::filled_by_rule;
using glintfx::draw2d::pod_buffer;
using glintfx::draw2d::polygon_edge;
using glintfx::draw2d::polygon_piece;
using glintfx::draw2d::winding_number;

namespace {

int g_cases = 0;

void count_case(bool ok, std::string_view name) {
    ++g_cases;
    if (!ok) {
        std::println("polygon_winding_test: FALHOU {}", name);
    }
    GLINTFX_CHECK(ok);
}

// A sample point and the winding the picture gives it.
struct sample {
    gltfx_vec2_world at;
    std::int64_t winding;
};

// Runs the sweep on one call and leaves the pieces in `pieces`. False when the sweep refused.
bool sweep_call(std::span<const gltfx_vec2_world> points, std::span<const std::uint32_t> ends,
                pod_buffer<polygon_piece> &pieces) noexcept {
    const batch_allocator alloc = default_batch_allocator();
    pod_buffer<polygon_edge> edges;
    // The edges belong to the caller: they are given back on every path (the leak sanitizer
    // counts a buffer no one releases).
    const bool built = glintfx::draw2d::build_polygon_edges(alloc, points, ends, edges);
    crossing_report report;
    const bool ok = built && glintfx::draw2d::split_polygon_edges(alloc, edges, pieces, report) ==
                                 crossing_status::ok;
    alloc.release(edges.data);
    return ok;
}

void release_pieces(pod_buffer<polygon_piece> &pieces) noexcept {
    default_batch_allocator().release(pieces.data);
    pieces = {};
}

// Checks every sample: its winding, and the two rules against the definition of each rule.
void check_samples(std::span<const polygon_piece> pieces, std::span<const sample> samples,
                   std::string_view name) {
    for (const sample &s : samples) {
        const std::int64_t w = winding_number(pieces, s.at);
        count_case(w == s.winding, name);
        count_case(filled_by_rule(w, gltfx_fill_rule::nonzero) == (s.winding != 0), name);
        count_case(filled_by_rule(w, gltfx_fill_rule::even_odd) == (s.winding % 2 != 0), name);
    }
}

// Sweeps `points` split by `ends`, then checks the samples. Shared by every case below.
void run_case(std::span<const gltfx_vec2_world> points, std::span<const std::uint32_t> ends,
              std::span<const sample> samples, std::string_view name) {
    pod_buffer<polygon_piece> pieces;
    const bool built = sweep_call(points, ends, pieces);
    count_case(built, name);
    check_samples(std::span<const polygon_piece>{pieces.data, pieces.size}, samples, name);
    release_pieces(pieces);
}

} // namespace

// A square drawn twice over itself (same direction): winding 2 inside. nonzero fills it, even_odd
// does not. Outside is empty under both.
GLINTFX_TEST(winding_repeated_square_nonzero_fills_even_odd_does_not) {
    const gltfx_vec2_world pts[] = {{0, 0}, {4, 0}, {4, 4}, {0, 4}, {0, 0}, {4, 0}, {4, 4}, {0, 4}};
    const std::uint32_t ends[] = {4, 8};
    const sample samples[] = {{{1.5, 1.5}, 2}, {{5.5, 1.5}, 0}, {{-1.5, 2.5}, 0}};
    run_case(pts, ends, samples, "repeated_square");
    std::println("polygon_winding_test: casos={}", g_cases);
}

// One square drawn clockwise: winding -1 inside. Both rules fill it: nonzero by the sign, even_odd
// because -1 is odd.
GLINTFX_TEST(winding_single_clockwise_square_is_minus_one) {
    const gltfx_vec2_world pts[] = {{0, 0}, {0, 4}, {4, 4}, {4, 0}};
    const std::uint32_t ends[] = {4};
    const sample samples[] = {{{2.5, 1.5}, -1}, {{6.5, 1.5}, 0}};
    run_case(pts, ends, samples, "clockwise_square");
    std::println("polygon_winding_test: casos={}", g_cases);
}

// Two squares sharing an edge, both counter-clockwise: the shared edge gives +1 on both sides, and
// the edge itself (x = 2) is not sampled.
GLINTFX_TEST(winding_two_squares_sharing_edge_same_direction) {
    const gltfx_vec2_world pts[] = {{0, 0}, {2, 0}, {2, 2}, {0, 2}, {2, 0}, {4, 0}, {4, 2}, {2, 2}};
    const std::uint32_t ends[] = {4, 8};
    const sample samples[] = {{{1.5, 0.5}, 1}, {{2.5, 0.5}, 1}, {{4.5, 0.5}, 0}};
    run_case(pts, ends, samples, "shared_edge_same");
    std::println("polygon_winding_test: casos={}", g_cases);
}

// Two squares sharing an edge, one counter-clockwise and one clockwise: +1 and -1 on the two
// sides. Both are inside under both rules.
GLINTFX_TEST(winding_two_squares_sharing_edge_opposite_direction) {
    const gltfx_vec2_world pts[] = {{0, 0}, {2, 0}, {2, 2}, {0, 2}, {2, 0}, {2, 2}, {4, 2}, {4, 0}};
    const std::uint32_t ends[] = {4, 8};
    const sample samples[] = {{{1.5, 0.5}, 1}, {{2.5, 0.5}, -1}, {{4.5, 0.5}, 0}};
    run_case(pts, ends, samples, "shared_edge_opposite");
    std::println("polygon_winding_test: casos={}", g_cases);
}

// Outline counter-clockwise, hole clockwise: the ring is 1, the hole is 0. Under both rules the
// hole is empty.
GLINTFX_TEST(winding_hole_opposite_direction_is_empty_under_both_rules) {
    const gltfx_vec2_world pts[] = {{0, 0}, {6, 0}, {6, 6}, {0, 6}, {2, 2}, {2, 4}, {4, 4}, {4, 2}};
    const std::uint32_t ends[] = {4, 8};
    const sample samples[] = {{{1.5, 1.5}, 1}, {{3.5, 3.5}, 0}, {{7.5, 7.5}, 0}};
    run_case(pts, ends, samples, "hole_opposite");
    std::println("polygon_winding_test: casos={}", g_cases);
}

// Outline counter-clockwise, hole also counter-clockwise: the hole is 2. nonzero fills it, even_odd
// leaves it empty; the ring is filled under both.
GLINTFX_TEST(winding_hole_same_direction_is_filled_only_by_nonzero) {
    const gltfx_vec2_world pts[] = {{0, 0}, {6, 0}, {6, 6}, {0, 6}, {2, 2}, {4, 2}, {4, 4}, {2, 4}};
    const std::uint32_t ends[] = {4, 8};
    const sample samples[] = {{{1.5, 1.5}, 1}, {{3.5, 3.5}, 2}, {{7.5, 7.5}, 0}};
    run_case(pts, ends, samples, "hole_same");
    std::println("polygon_winding_test: casos={}", g_cases);
}

// No pieces at all: every point is winding 0 and empty under both rules.
GLINTFX_TEST(winding_of_no_pieces_is_zero) {
    const std::span<const polygon_piece> none{};
    const sample samples[] = {{{0.5, 0.5}, 0}};
    count_case(winding_number(none, samples[0].at) == 0, "no_pieces");
    check_samples(none, samples, "no_pieces_rules");
    std::println("polygon_winding_test: casos={}", g_cases);
}
