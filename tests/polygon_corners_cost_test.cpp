// SPDX-License-Identifier: AGPL-3.0-or-later
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <initializer_list>
#include <optional>
#include <print>
#include <span>
#include <string_view>
#include <vector>

#include <glintfx/core/vec2.hpp>
#include <glintfx/draw2d/fill_rule.hpp>

#include "draw2d/exact_cross.hpp"
#include "draw2d/pod_buffer.hpp"
#include "draw2d/polygon_boundary.hpp"
#include "draw2d/polygon_corners.hpp"
#include "draw2d/polygon_crossings.hpp"
#include "draw2d/polygon_edges.hpp"
#include "draw2d/polygon_piece.hpp"
#include "draw2d/polygon_winding.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

#include "polygon_corners_support.hpp"

using glintfx::gltfx_fill_rule;
using glintfx::gltfx_vec2_world;
using glintfx::draw2d::batch_allocator;
using glintfx::draw2d::boundary_status;
using glintfx::draw2d::crossing_report;
using glintfx::draw2d::crossing_status;
using glintfx::draw2d::default_batch_allocator;
using glintfx::draw2d::ensure_room;
using glintfx::draw2d::filled_edge;
using glintfx::draw2d::pod_buffer;
using glintfx::draw2d::polygon_edge;
using glintfx::draw2d::polygon_piece;
using glintfx::draw2d::same_point;

using glintfx_corners_support::boundary_of;
using glintfx_corners_support::built;
using glintfx_corners_support::corner_run;
using glintfx_corners_support::count_check;
using glintfx_corners_support::g_checks;
using glintfx_corners_support::points_of;
using glintfx_corners_support::run_corners;

// polygon_corners_cost_test - R2D-FILL-POLYGON, P5c-1 (Emenda 31): the four cost families of the
// corners, moved out of polygon_corners_test (not cut): the cost stays within 32 m ceil(log2(m +
// 2)), and the angular sort does at least the floor of its scene.
// Emenda 33: every family also claims its real size, exact by build mode: the input edges handed to
// the sweep and the filled edges m, and each record claims the sum of its families.

#if defined(__SANITIZE_ADDRESS__)
constexpr bool k_built_under_asan = true;
#else
constexpr bool k_built_under_asan = false;
#endif
// The subset in use. It is the build's own fact, so the claims below never read it (Emenda 33).
constexpr bool k_sanitizer_subset = k_built_under_asan;

namespace {

// The exact value of a claim for the build that runs (the build's fact, not the subset in use).
template <class T> constexpr T by_mode(T full, T asan) { return k_built_under_asan ? asan : full; }

// The exact size of one family, by build mode: the input edges and the filled edges m.
struct family_size {
    std::uint64_t input_full;
    std::uint64_t input_asan;
    std::uint64_t m_full;
    std::uint64_t m_asan;
};

// The cost families of P5b (the same four shapes), copied from polygon_boundary_test.
std::uint64_t ceil_log2_of(std::uint64_t s) {
    std::uint64_t lg = 0;
    while ((std::uint64_t{1} << lg) < s) {
        ++lg;
    }
    return lg;
}

// The cost families of polygon_crossings_test, copied: the convex chain, the comb, the rings
// (the spiral's), and the thin bands.
// Closed: the parabola's chain from (0,0), and the chord back. The chord lies above the chain, so
// the contour is simple and convex.
std::vector<polygon_edge> convex_chain(std::int64_t n) {
    std::vector<polygon_edge> list;
    list.reserve(static_cast<std::size_t>(n) + 1);
    for (std::int64_t i = 0; i < n; ++i) {
        list.push_back(
            polygon_edge{{double(i), double(i * i)}, {double(i + 1), double((i + 1) * (i + 1))}});
    }
    list.push_back(polygon_edge{{double(n), double(n * n)}, {0.0, 0.0}});
    return list;
}
// Closed serpentine comb: teeth of height 10 at the even x, a base at y = -1 closing the contour.
std::vector<polygon_edge> comb_teeth(std::int64_t n) {
    std::vector<gltfx_vec2_world> pts = {{0, 0}};
    for (std::int64_t i = 0; i < n; ++i) {
        pts.push_back({double(2 * i), 10.0});
        pts.push_back({double(2 * i + 1), 10.0});
        pts.push_back({double(2 * i + 1), 0.0});
        pts.push_back({double(2 * i + 2), 0.0});
    }
    pts.push_back({double(2 * n), -1.0});
    pts.push_back({0.0, -1.0});
    std::vector<polygon_edge> list;
    list.reserve(pts.size());
    for (std::size_t i = 0; i < pts.size(); ++i) {
        list.push_back(polygon_edge{pts[i], pts[(i + 1) % pts.size()]});
    }
    return list;
}

std::vector<polygon_edge> rings(std::int64_t count) {
    std::vector<polygon_edge> list;
    list.reserve(static_cast<std::size_t>(4 * count));
    for (std::int64_t k = 1; k <= count; ++k) {
        const auto K = static_cast<double>(k);
        list.push_back(polygon_edge{{-K, -K}, {K, -K}});
        list.push_back(polygon_edge{{K, -K}, {K, K}});
        list.push_back(polygon_edge{{K, K}, {-K, K}});
        list.push_back(polygon_edge{{-K, K}, {-K, -K}});
    }
    return list;
}

std::vector<polygon_edge> bands(std::int64_t count) {
    std::vector<polygon_edge> list;
    list.reserve(static_cast<std::size_t>(4 * count));
    const double w = 1048576.0; // 2^20
    for (std::int64_t k = 0; k < count; ++k) {
        const double y = static_cast<double>(2 * k);
        list.push_back(polygon_edge{{0, y}, {w, y}});
        list.push_back(polygon_edge{{w, y}, {w, y + 1}});
        list.push_back(polygon_edge{{w, y + 1}, {0, y + 1}});
        list.push_back(polygon_edge{{0, y + 1}, {0, y}});
    }
    return list;
}

// Floor of the angular sort, derived from the scene: Σ (k - 1) over the points, k the edge ends
// that meet there (a sort of k items makes at least k - 1 comparisons).
std::uint64_t angular_floor(const std::vector<filled_edge> &edges) {
    std::uint64_t floor = 0;
    for (gltfx_vec2_world v : points_of(edges)) {
        std::uint64_t k = 0;
        for (const filled_edge &e : edges) {
            k += (same_point(e.left, v) ? 1u : 0u) + (same_point(e.right, v) ? 1u : 0u);
        }
        floor += k > 0 ? k - 1 : 0;
    }
    return floor;
}

// Runs the corners on one family and checks the cost against 32 m ceil(log2(m + 2)), with m the
// number of filled edges, the floors of the scene, and the family's claimed size. Returns the
// family's input + m, for the record's sum.
std::uint64_t check_cost(std::string_view name, const std::vector<polygon_edge> &list,
                         bool must_move, const family_size &claim) {
    const batch_allocator alloc = default_batch_allocator();
    pod_buffer<polygon_edge> edges;
    for (const polygon_edge &e : list) {
        if (!ensure_room(alloc, edges, 1)) {
            count_check(false, name);
            return 0;
        }
        edges.data[edges.size++] = e;
    }
    pod_buffer<polygon_piece> pieces;
    crossing_report report;
    const bool swept =
        glintfx::draw2d::split_polygon_edges(alloc, edges, pieces, report) == crossing_status::ok;
    count_check(swept, name);
    const std::vector<polygon_piece> piece_copy(pieces.data, pieces.data + pieces.size);
    alloc.release(edges.data);
    alloc.release(pieces.data);
    built b;
    b.pieces = piece_copy;
    bool filled_ok = false;
    const std::vector<filled_edge> filled = boundary_of(b, gltfx_fill_rule::nonzero, filled_ok);
    count_check(filled_ok, name);
    const corner_run r = run_corners(filled, default_batch_allocator());
    std::println("polygon_corners_test: {} status={} filled={} pieces={} swept={}", name,
                 static_cast<int>(r.status), filled.size(), b.pieces.size(), swept);
    count_check(r.status == boundary_status::ok, name);
    const std::uint64_t input = list.size();
    const std::uint64_t m = filled.size();
    count_check(input == by_mode(claim.input_full, claim.input_asan), name);
    count_check(m == by_mode(claim.m_full, claim.m_asan), name);
    const std::uint64_t limit = 32 * m * ceil_log2_of(m + 2);
    const std::uint64_t floor = angular_floor(filled);
    std::println(
        "polygon_corners_test: custo {} entrada={} m={} custo={} limite={} piso_ordenacao={} "
        "ordenacao={} predicados={}",
        name, input, m, r.report.cost, limit, floor, r.report.sort_steps, r.report.predicate_calls);
    count_check(r.report.cost > 0 && r.report.cost <= limit, name);
    count_check(r.report.sort_steps >= floor, name);
    count_check(r.report.cost == r.report.sort_steps + r.report.predicate_calls, name);
    if (must_move) {
        count_check(floor > 0 && r.report.sort_steps > 0, name);
    }
    return input + m;
}

} // namespace

// The cost records (Emenda 31). One executable, three ctest entries (--shard=i/3), each one a fixed
// set of whole families: _shard_0 = convexo 2^16; _shard_1 = pente 2^14; _shard_2 = espiral 2^12
// and faixas 2^13. The floors are decided per record: 9, 9 and 18 cases, which add up to the 36
// cases of the four families (Emenda 33 added the two size claims of each family and one sum per
// record). The other 303 cases stay in polygon_corners_test, and the total is 339.
// The sanitizer subset (Emenda 32): under AddressSanitizer every family runs at 1/16 of its size,
// with the same claims and the same floors. The subset is the build's own macro (MSVC defines it
// too).
// Emenda 33: the claims are exact by build mode. Each record also claims the sum of its families:
// one process runs one record, so the sum across records is the sum of the three records' claims
// (131074 + 131078 + 81924 in full, 8194 + 8198 + 5124 under ASan).

constexpr std::size_t k_cost_shards = 3;
constexpr int k_cost_floor[k_cost_shards] = {9, 9, 18};
static_assert(k_cost_floor[0] + k_cost_floor[1] + k_cost_floor[2] == 36);

// The shard of this process (--shard=i/3). A process with another count runs nothing and fails
// (GL-40): the test is registered only as the three records.
GLINTFX_TEST(corners_cost_families) {
    const glintfx::test::shard_spec shard = glintfx::test::current_shard();
    std::println(
        "{}", k_built_under_asan
                  ? "modo sanitizer: subconjunto declarado, tamanho dividido por 16 em cada familia"
                  : "modo completo: tamanho cheio");
    if (shard.count != k_cost_shards || shard.index >= k_cost_shards) {
        std::println("polygon_corners_cost_test: FALHOU registro {}/{} fora dos {} registros",
                     shard.index, shard.count, k_cost_shards);
        GLINTFX_CHECK(false);
        return;
    }
    switch (shard.index) {
    case 0: {
        const std::uint64_t sum =
            check_cost("convexo_2^16", convex_chain(k_sanitizer_subset ? 4096 : 65536), false,
                       family_size{65537, 4097, 65537, 4097});
        count_check(sum == by_mode<std::uint64_t>(131074, 8194), "registro_convexo_soma");
        break;
    }
    case 1: {
        const std::uint64_t sum =
            check_cost("pente_2^14", comb_teeth(k_sanitizer_subset ? 1024 : 16384), false,
                       family_size{65539, 4099, 65539, 4099});
        count_check(sum == by_mode<std::uint64_t>(131078, 8198), "registro_pente_soma");
        break;
    }
    default: {
        const std::uint64_t rings_sum =
            check_cost("espiral_aneis_2^12", rings(k_sanitizer_subset ? 256 : 4096), false,
                       family_size{16384, 1024, 4, 4});
        const std::uint64_t bands_sum =
            check_cost("faixas_2^13", bands(k_sanitizer_subset ? 512 : 8192), true,
                       family_size{32768, 2048, 32768, 2048});
        count_check(rings_sum + bands_sum == by_mode<std::uint64_t>(81924, 5124),
                    "registro_espiral_faixas_soma");
        break;
    }
    }
    std::println("polygon_corners_cost_test: registro={} casos={}", shard.index, g_checks);
    const int expected = k_cost_floor[shard.index];
    if (g_checks != expected) {
        std::println(
            "polygon_corners_cost_test: FALHOU piso de casos do registro {}, {} em vez de {}",
            shard.index, g_checks, expected);
    }
    GLINTFX_CHECK(g_checks == expected);
}
