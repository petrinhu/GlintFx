// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <print>
#include <string_view>
#include <vector>

#include <glintfx/core/vec2.hpp>

#include "draw2d/exact_cross.hpp"
#include "draw2d/polygon_crossings.hpp"
#include "draw2d/polygon_edges.hpp"

#include "harness/check.hpp"
#include "harness/slow_build.hpp"
#include "harness/test_registry.hpp"

// polygon_crossings_hostile_test.cpp - R2D-FILL-POLYGON, P4: the measurement of D-WP1-0253 under
// the amendments D-WP1-0281 (geometry v2 of H1 and H2, ratified), D-WP1-0282 (acceptance) and
// D-WP1-0285.
//
// Question: how many points does the sweep CREATE by rounding, beyond the crossings between the
// input edges? R = created points minus the input crossings counted by brute force (O(n^2),
// exact_cross). The geometry is written in units of ulp(M) from M, as integers, so the guards do
// not depend on the sweep. Every family is measured once; nothing here is tuned after a run.
//
// Guards (a red guard stops the measurement; it does not trigger the refusal rule):
//   G1 input crossings of the first wave equal the brute force; G2 R = 0 exactly in H1 v1 and H2
//   v1; G3 the two magnitudes of each v2 family give equal counts; G4 the calibration of v2 (at
//   least 1 incidence in H1 v2 and 64 in H2 v2); G5 cost within 64 * (n + c) * ceil(log2(n + c +
//   2)) in every call; G6 the internal order fault never appears.
// Conditions (D-WP1-0282, 1 to 4): every call accepted; input <= 65536; R_max <= 16384 per family;
// R_max > 0 in H1 v2, H2 v2 and H3 v1. Condition 5 (the same table in every CI leg) is the CI's.

using glintfx::gltfx_vec2_world;
using glintfx::draw2d::crossing_report;
using glintfx::draw2d::crossing_status;
using glintfx::draw2d::default_batch_allocator;
using glintfx::draw2d::exact_cross;
using glintfx::draw2d::k_polygon_internal_crossing_ceiling;
using glintfx::draw2d::pod_buffer;
using glintfx::draw2d::polygon_edge;
using glintfx::draw2d::polygon_piece;
using glintfx::draw2d::split_polygon_edges;

namespace {

int g_cases = 0;

// A buffer that gives its block back on every exit path. The product hands the blocks it gives to
// its caller, so a test that drops one is a leak the sanitizer counts (the same rule as 9e008c9a).
template <typename T> struct owned_buffer : pod_buffer<T> {
    owned_buffer() = default;
    owned_buffer(const owned_buffer &) = delete;
    owned_buffer &operator=(const owned_buffer &) = delete;
    owned_buffer &operator=(owned_buffer &&) = delete;
    owned_buffer(owned_buffer &&other) noexcept {
        this->data = other.data;
        this->size = other.size;
        this->capacity = other.capacity;
        other.data = nullptr;
        other.size = 0;
        other.capacity = 0;
    }
    ~owned_buffer() { default_batch_allocator().release(this->data); }
};
using owned_edges = owned_buffer<polygon_edge>;
using owned_pieces = owned_buffer<polygon_piece>;

void count_case(bool ok, std::string_view name) {
    ++g_cases;
    if (!ok) {
        std::println("polygon_crossings_hostile_test: FALHOU {}", name);
    }
    GLINTFX_CHECK(ok);
}

constexpr std::uint64_t k_floor_inputs = 65536;
constexpr std::int64_t k_ceiling_r = 16384;
// The sanitizer subset (Emenda 26, Emenda 28): under AddressSanitizer the middle magnitudes and the
// extra seeds go out, so the two extremes of M remain with one seed each; the brute-force checks of
// every call stay. Off the sanitizer every magnitude and seed runs, as before.
using glintfx::test::k_build_is_slow;
using glintfx::test::k_slow_build_subset;
constexpr bool k_sanitizer_subset = k_slow_build_subset;

// Case floor (Emenda 26, condition 3): the hostile test counts its checks, so the floor is the
// count of checks. 147 in the full leg (Release), 30 in the slow leg (Debug and ASan: one M per
// sweep, G3 declared; measured on 07/12/2026).
constexpr int k_full_cases = 147;
constexpr int k_slow_cases = 30;

// The single precision ulp of M (a power of two): M * 2^-23, exact in double.
double ulp_of(double m) { return m * std::ldexp(1.0, -23); }

// The float-exact coordinate M + n * ulp(M).
double at(double m, std::int64_t n) { return m + static_cast<double>(n) * ulp_of(m); }

// An edge in units of ulp(M) from M: integer endpoints, so the guards never read the doubles.
struct unit_edge {
    std::int64_t ax;
    std::int64_t ay;
    std::int64_t bx;
    std::int64_t by;
};

std::vector<polygon_edge> to_edges(double m, const std::vector<unit_edge> &units) {
    std::vector<polygon_edge> out;
    out.reserve(units.size());
    for (const unit_edge &u : units) {
        out.push_back(polygon_edge{gltfx_vec2_world{at(m, u.ax), at(m, u.ay)},
                                   gltfx_vec2_world{at(m, u.bx), at(m, u.by)}});
    }
    return out;
}

bool strictly_between(gltfx_vec2_world p, gltfx_vec2_world u, gltfx_vec2_world v) {
    const bool u_first = glintfx::draw2d::point_before(u, v);
    const gltfx_vec2_world lo = u_first ? u : v;
    const gltfx_vec2_world hi = u_first ? v : u;
    return glintfx::draw2d::point_before(lo, p) && glintfx::draw2d::point_before(p, hi);
}

int orient(gltfx_vec2_world a, gltfx_vec2_world b, gltfx_vec2_world p) {
    return exact_cross(a, b, a, p).sign;
}

// The sweep's unit for one pair of input edges, by exact orientation (the brute force of the
// floor).
std::uint64_t pair_count(const polygon_edge &e, const polygon_edge &f) {
    const int s1 = orient(e.from, e.to, f.from);
    const int s2 = orient(e.from, e.to, f.to);
    const int s3 = orient(f.from, f.to, e.from);
    const int s4 = orient(f.from, f.to, e.to);
    if (s1 == 0 && s2 == 0) {
        return static_cast<std::uint64_t>(strictly_between(f.from, e.from, e.to)) +
               strictly_between(f.to, e.from, e.to) + strictly_between(e.from, f.from, f.to) +
               strictly_between(e.to, f.from, f.to);
    }
    if (s1 * s2 > 0 || s3 * s4 > 0) {
        return 0;
    }
    if (s1 * s2 < 0 && s3 * s4 < 0) {
        return 1;
    }
    std::uint64_t n = 0;
    if (s1 == 0 && strictly_between(f.from, e.from, e.to)) {
        ++n;
    }
    if (s2 == 0 && strictly_between(f.to, e.from, e.to)) {
        ++n;
    }
    if (s3 == 0 && strictly_between(e.from, f.from, f.to)) {
        ++n;
    }
    if (s4 == 0 && strictly_between(e.to, f.from, f.to)) {
        ++n;
    }
    return n;
}

std::uint64_t brute_input_count(const std::vector<polygon_edge> &list) {
    std::uint64_t total = 0;
    for (std::size_t i = 0; i < list.size(); ++i) {
        for (std::size_t j = i + 1; j < list.size(); ++j) {
            total += pair_count(list[i], list[j]);
        }
    }
    return total;
}

owned_edges to_buffer(const std::vector<polygon_edge> &list) {
    owned_edges out;
    for (const polygon_edge &e : list) {
        const bool room = glintfx::draw2d::ensure_room(default_batch_allocator(), out, 1);
        GLINTFX_CHECK(room);
        out.data[out.size++] = e;
    }
    return out;
}

// Wall time of the test's own work, per phase, in ms (D-WP1-0304): the brute force of the input
// count, the guard G4 calibration, and the sweep itself. Printed at the end; never asserted.
std::int64_t g_ms_brute = 0;
std::int64_t g_ms_calib = 0;
std::int64_t g_ms_sweep = 0;

// The cost limit of D-WP1-0280, item 2: 64 * (n + c) * ceil(log2(n + c + 2)).
std::uint64_t cost_limit(std::uint64_t n, std::uint64_t c) {
    const std::uint64_t s = n + c + 2;
    std::uint64_t lg = 0;
    while ((std::uint64_t{1} << lg) < s) {
        ++lg;
    }
    return 64 * (n + c) * lg;
}

struct call_result {
    std::uint64_t n = 0;
    std::uint64_t input = 0;
    std::uint64_t created = 0; // refused: the internal ceiling, as D-WP1-0280 item 2 says
    std::int64_t r = 0;
    std::uint64_t rounds = 0;
    std::uint64_t comparisons = 0;
    std::uint64_t limit = 0;
    crossing_status st = crossing_status::ok;
};

// One call: the sweep, the brute count, the cost against its limit. Guards G1, G5 and G6 are
// checked here, in every call.
call_result measure_call(const std::vector<polygon_edge> &list, const char *family, double m,
                         std::uint32_t seed) {
    const owned_edges edges = to_buffer(list);
    owned_pieces pieces;
    crossing_report report;
    const auto t0 = std::chrono::steady_clock::now();
    const crossing_status st =
        split_polygon_edges(default_batch_allocator(), edges, pieces, report);
    const auto t1 = std::chrono::steady_clock::now();
    call_result out;
    out.n = list.size();
    const auto tb0 = std::chrono::steady_clock::now();
    out.input = brute_input_count(list);
    g_ms_brute += std::chrono::duration_cast<std::chrono::milliseconds>(
                      std::chrono::steady_clock::now() - tb0)
                      .count();
    out.st = st;
    out.rounds = report.rounds;
    out.comparisons = report.comparisons;
    out.created = st == crossing_status::ok
                      ? report.created_points
                      : static_cast<std::uint64_t>(k_polygon_internal_crossing_ceiling);
    out.r = static_cast<std::int64_t>(out.created) - static_cast<std::int64_t>(out.input);
    out.limit = cost_limit(out.n, out.created);
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    g_ms_sweep += ms;
    std::println("{} M={:.0f} seed={} n={} entrada={} criados={} R={} ondas={} limite_ondas={} "
                 "custo={} limite={} ms={} aceita={}",
                 family, m, seed, out.n, out.input, out.created, out.r, out.rounds,
                 report.wave_limit_hit ? 1 : 0, out.comparisons, out.limit, ms,
                 st == crossing_status::ok ? 1 : 0);
    count_case(report.input_crossings == out.input,
               "G1: contagem da primeira onda igual à força bruta");
    count_case(!report.order_fault, "G6: falha interna de ordem nunca aparece");
    count_case(st == crossing_status::ok || st == crossing_status::too_many_crossings,
               "status: so ok ou too_many_crossings");
    // A refusal must say why: the waves did not settle (wave_limit_hit) or the piece count passed
    // the internal ceiling. A refusal with neither reason would be a defect, and the count below
    // catches it.
    const bool reason =
        report.wave_limit_hit ||
        report.created_points > static_cast<std::uint64_t>(k_polygon_internal_crossing_ceiling);
    if (st != crossing_status::ok) {
        std::println("  recusa {} motivo: {}", family,
                     report.wave_limit_hit ? "wave_limit_hit" : "created_points_above_ceiling");
    }
    count_case(st == crossing_status::ok || reason, "toda recusa tem motivo impresso");
    count_case(out.comparisons <= out.limit,
               "G5: custo dentro de 64 (n + c) ceil(log2(n + c + 2))");
    return out;
}

// H1 v1 (controle): slopes 1/2 and 2 at a 16-unit step. Exact zero R is the theorem of D-WP1-0281.
std::vector<unit_edge> make_h1_v1(std::uint32_t) {
    std::vector<unit_edge> list;
    for (std::int64_t i = 0; i < 256; ++i) {
        list.push_back({-4096, -2048 + 16 * i, 4096, 2048 + 16 * i});
        list.push_back({-2048 + 16 * i, -4096, 2048 + 16 * i, 4096});
    }
    return list;
}

// H2 v1 (controle): every edge passes through one point at half an ulp: R = 0 by construction.
std::vector<unit_edge> make_h2_v1(std::uint32_t) {
    std::vector<unit_edge> list;
    for (std::int64_t k = 0; k < 256; ++k) {
        const std::int64_t a = k - 128;
        list.push_back({-1000, a, 1000, 1 - a});
    }
    return list;
}

// H1 v2 (D-WP1-0281): inclined grid, step 1 ulp, exactly 65536 crossings of input.
std::vector<unit_edge> make_h1_v2(std::uint32_t) {
    std::vector<unit_edge> list;
    list.reserve(512);
    for (std::int64_t i = 0; i < 256; ++i) {
        list.push_back({-4096, i - 1543, 4096, i + 1543});
    }
    for (std::int64_t j = 0; j < 256; ++j) {
        list.push_back({j - 1543, -4096, j + 1543, 4096});
    }
    return list;
}

// H2 v2 (D-WP1-0281): a wide fan, with many edges within one ulp of the same crossing.
std::vector<unit_edge> make_h2_v2(std::uint32_t) {
    std::vector<unit_edge> list;
    list.reserve(256);
    for (std::int64_t k = 0; k < 256; ++k) {
        list.push_back({-1000 - k, k - 128, 1000, 1 - (k - 128)});
    }
    return list;
}

// H3 v1 (unchanged geometry): 256 nearly parallel long edges from a fixed LCG. The four draws of
// each edge are taken in a fixed order: the order of the arguments of one call is unspecified in
// C++, and the table must be the same in every CI leg.
std::vector<unit_edge> make_h3(std::uint32_t seed) {
    std::vector<unit_edge> list;
    std::uint32_t s = seed;
    const auto next = [&s]() {
        s = s * 1664525u + 1013904223u;
        return static_cast<std::int64_t>((s >> 8) % 129) - 64;
    };
    for (int k = 0; k < 256; ++k) {
        const std::int64_t y0 = next();
        const std::int64_t y1 = next();
        const std::int64_t x0 = -3000 + next();
        const std::int64_t x1 = 3000 + next();
        list.push_back({x0, y0, x1, y1});
    }
    return list;
}

using units_maker = std::vector<unit_edge> (*)(std::uint32_t seed);

struct measured {
    const char *family = nullptr;
    double m = 0.0;
    std::uint32_t seed = 0;
    call_result c;
};

std::vector<measured> collect(const char *family, const std::vector<double> &magnitudes,
                              std::uint32_t seeds, units_maker make) {
    std::vector<measured> out;
    for (const double m : magnitudes) {
        for (std::uint32_t seed = 1; seed <= seeds; ++seed) {
            const std::vector<polygon_edge> list = to_edges(m, make(seed));
            out.push_back(measured{family, m, seed, measure_call(list, family, m, seed)});
        }
    }
    return out;
}

std::int64_t worst_r(const std::vector<measured> &calls) {
    std::int64_t worst = std::numeric_limits<std::int64_t>::min();
    for (const measured &x : calls) {
        if (x.c.r > worst) {
            worst = x.c.r;
        }
    }
    return worst;
}

bool all_accepted(const std::vector<measured> &calls) {
    for (const measured &x : calls) {
        if (x.c.st != crossing_status::ok) {
            return false;
        }
    }
    return true;
}

bool input_within_floor(const std::vector<measured> &calls) {
    for (const measured &x : calls) {
        if (x.c.input > k_floor_inputs) {
            return false;
        }
    }
    return true;
}

// Guard G4, independent of the sweep: the most edges that pass strictly within one ulp of one input
// crossing, computed in double on the integer unit coordinates (the values stay below 2^13).
std::uint64_t hot_incidences_max(const std::vector<unit_edge> &u) {
    std::uint64_t best = 0;
    const double eps = 1e-9;
    for (std::size_t i = 0; i < u.size(); ++i) {
        for (std::size_t j = i + 1; j < u.size(); ++j) {
            const double ax = static_cast<double>(u[i].ax);
            const double ay = static_cast<double>(u[i].ay);
            const double dx1 = static_cast<double>(u[i].bx - u[i].ax);
            const double dy1 = static_cast<double>(u[i].by - u[i].ay);
            const double cx = static_cast<double>(u[j].ax);
            const double cy = static_cast<double>(u[j].ay);
            const double dx2 = static_cast<double>(u[j].bx - u[j].ax);
            const double dy2 = static_cast<double>(u[j].by - u[j].ay);
            const double denom = dx1 * dy2 - dy1 * dx2;
            if (denom == 0.0) {
                continue;
            }
            const double t = ((cx - ax) * dy2 - (cy - ay) * dx2) / denom;
            const double s = ((cx - ax) * dy1 - (cy - ay) * dx1) / denom;
            if (!(t > eps && t < 1.0 - eps && s > eps && s < 1.0 - eps)) {
                continue;
            }
            const double px = ax + t * dx1;
            const double py = ay + t * dy1;
            std::uint64_t hot = 0;
            for (std::size_t k = 0; k < u.size(); ++k) {
                if (k == i || k == j) {
                    continue;
                }
                const double gx = static_cast<double>(u[k].ax);
                const double gy = static_cast<double>(u[k].ay);
                const double gdx = static_cast<double>(u[k].bx - u[k].ax);
                const double gdy = static_cast<double>(u[k].by - u[k].ay);
                const double len = std::hypot(gdx, gdy);
                const double d = std::fabs(gdx * (py - gy) - gdy * (px - gx)) / len;
                if (d > eps && d < 1.0 - eps) {
                    ++hot;
                }
            }
            if (hot > best) {
                best = hot;
            }
        }
    }
    return best;
}

} // namespace

namespace {

// The three shards (Emenda 29 and 30, D-WP1-0310). Each shard runs whole families, and each family
// sits in exactly one shard: shard 0 holds H1 v2; shard 1 holds H2 v2 and H3 v1; shard 2 holds H1
// v1 and H2 v1, with G2 whole (it compares both). The floors are decided per shard, and they add up
// to the totals below: 30 in the slow leg, 147 in the full leg (the total before the split).
constexpr std::size_t k_shard_count = 3;
constexpr int k_floor_full[k_shard_count] = {12, 94, 41};
constexpr int k_floor_slow[k_shard_count] = {6, 13, 11};
static_assert(k_floor_full[0] + k_floor_full[1] + k_floor_full[2] == k_full_cases);
static_assert(k_floor_slow[0] + k_floor_slow[1] + k_floor_slow[2] == k_slow_cases);
constexpr const char *k_shard_families[k_shard_count] = {"H1 v2", "H2 v2 e H3 v1", "H1 v1 e H2 v1"};

bool same_counts(const measured &x, const measured &y) {
    return x.c.input == y.c.input && x.c.created == y.c.created && x.c.r == y.c.r &&
           x.c.rounds == y.c.rounds && x.c.comparisons == y.c.comparisons;
}

// The G4 calibration of v2 (D-WP1-0281), timed into g_ms_calib: it is part of the shard's time.
std::uint64_t timed_hot(const std::vector<unit_edge> &u) {
    const auto t0 = std::chrono::steady_clock::now();
    const std::uint64_t hot = hot_incidences_max(u);
    g_ms_calib +=
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0)
            .count();
    return hot;
}

// Shard 0: H1 v2, with its G3 (both magnitudes agree) and its G4 (calibration), and its R table.
void shard_h1v2(const std::vector<double> &two) {
    const std::vector<measured> h1v2 = collect("H1v2", two, 1, make_h1_v2);
    if (h1v2.size() > 1) {
        count_case(same_counts(h1v2[0], h1v2[1]),
                   "G3: H1 v2 com as mesmas contagens em 2^24 e 2^40");
    } else {
        std::println("G3 declarada (modo lento, um M): H1 v2 so em 2^40");
    }
    const std::uint64_t hot1 = timed_hot(make_h1_v2(1));
    std::println("calibracao v2: H1 v2 incidencias_max={}", hot1);
    count_case(hot1 >= 1, "G4: H1 v2 com ao menos 1 incidencia quente");
    const std::int64_t r1v2 = worst_r(h1v2);
    std::println("R_max H1v2={} (limite {})", r1v2, k_ceiling_r);
    std::println("condicoes D-WP1-0282 (H1 v2): 1 aceitas={} 2 entrada_piso={} 3 R_max_limite={}",
                 all_accepted(h1v2) ? 1 : 0, input_within_floor(h1v2) ? 1 : 0,
                 r1v2 <= k_ceiling_r ? 1 : 0);
}

// Shard 1: H2 v2 (G3, G4 with 64 hot incidences, R > 0) and H3 v1 (R > 0, the rounding family).
void shard_h2v2_h3v1(const std::vector<double> &two, const std::vector<double> &v1_magnitudes,
                     std::uint32_t h3_seeds) {
    const std::vector<measured> h2v2 = collect("H2v2", two, 1, make_h2_v2);
    const std::vector<measured> h3v1 = collect("H3v1", v1_magnitudes, h3_seeds, make_h3);
    if (h2v2.size() > 1) {
        count_case(same_counts(h2v2[0], h2v2[1]),
                   "G3: H2 v2 com as mesmas contagens em 2^24 e 2^40");
    } else {
        std::println("G3 declarada (modo lento, um M): H2 v2 so em 2^40");
    }
    const std::uint64_t hot2 = timed_hot(make_h2_v2(1));
    std::println("calibracao v2: H2 v2 incidencias_max={}", hot2);
    count_case(hot2 >= 64, "G4: H2 v2 com ao menos 64 incidencias quentes");
    const std::int64_t r2v2 = worst_r(h2v2);
    const std::int64_t r3v1 = worst_r(h3v1);
    std::println("R_max H2v2={} H3v1={} (limite {})", r2v2, r3v1, k_ceiling_r);
    std::println(
        "condicoes D-WP1-0282 (H2 v2 e H3 v1): 1 aceitas={} 2 entrada_piso={} 3 R_max_limite={} "
        "4 R_max_positivo={}",
        (all_accepted(h2v2) && all_accepted(h3v1)) ? 1 : 0,
        (input_within_floor(h2v2) && input_within_floor(h3v1)) ? 1 : 0,
        (r2v2 <= k_ceiling_r && r3v1 <= k_ceiling_r) ? 1 : 0, (r2v2 > 0 && r3v1 > 0) ? 1 : 0);
    // D-WP1-0300: only the positive R of H2 v2 and H3 v1 is asserted, as before the split.
    count_case(r2v2 > 0, "R > 0 em H2 v2");
    count_case(r3v1 > 0, "R > 0 em H3 v1");
}

// Shard 2: H1 v1 and H2 v1, with G2 whole: exact zero in every call of both families.
void shard_h1v1_h2v1(const std::vector<double> &v1_magnitudes) {
    const std::vector<measured> h1v1 = collect("H1v1", v1_magnitudes, 1, make_h1_v1);
    const std::vector<measured> h2v1 = collect("H2v1", v1_magnitudes, 1, make_h2_v1);
    bool g2 = true;
    for (const measured &x : h1v1) {
        g2 = g2 && x.c.r == 0;
    }
    for (const measured &x : h2v1) {
        g2 = g2 && x.c.r == 0;
    }
    count_case(g2, "G2: R = 0 exato em H1 v1 e H2 v1");
    const std::int64_t r1v1 = worst_r(h1v1);
    const std::int64_t r2v1 = worst_r(h2v1);
    std::println("R_max H1v1={} H2v1={} (limite {})", r1v1, r2v1, k_ceiling_r);
    std::println(
        "condicoes D-WP1-0282 (H1 v1 e H2 v1): 1 aceitas={} 2 entrada_piso={} 3 R_max_limite={}",
        (all_accepted(h1v1) && all_accepted(h2v1)) ? 1 : 0,
        (input_within_floor(h1v1) && input_within_floor(h2v1)) ? 1 : 0,
        (r1v1 <= k_ceiling_r && r2v1 <= k_ceiling_r) ? 1 : 0);
}

} // namespace

// The shard of this process (--shard=i/3). A process with any other count runs nothing and fails
// (GL-40): the test is registered only as the three shards.
GLINTFX_TEST(polygon_crossings_hostile_families) {
    const glintfx::test::shard_spec shard = glintfx::test::current_shard();
    if (shard.count != k_shard_count || shard.index >= k_shard_count) {
        std::println("polygon_crossings_hostile_test: FALHOU shard {}/{} fora dos {} pedacos",
                     shard.index, shard.count, k_shard_count);
        GLINTFX_CHECK(false);
        return;
    }
    const std::vector<double> four = {std::ldexp(1.0, 24), std::ldexp(1.0, 30), std::ldexp(1.0, 36),
                                      std::ldexp(1.0, 40)};
    const std::vector<double> two_full = {std::ldexp(1.0, 24), std::ldexp(1.0, 40)};
    // Slow leg (Emenda 34): one M, 2^40, per sweep. The G3 comparison across magnitudes needs two,
    // so it is declared in the slow leg and asserted in the full one.
    const std::vector<double> one_m = {std::ldexp(1.0, 40)};
    const std::vector<double> &two = k_sanitizer_subset ? one_m : two_full;
    const std::vector<double> &v1_magnitudes = k_sanitizer_subset ? one_m : four;
    const std::uint32_t h3_seeds = k_sanitizer_subset ? 1 : 4;
    std::println("pedaco {}/{}: {}", shard.index, shard.count, k_shard_families[shard.index]);
    glintfx::test::announce_mode(k_sanitizer_subset, "um M (2^40) por varredura; G3 declarada",
                                 "os quatro M e G3 afirmada");

    switch (shard.index) {
    case 0:
        shard_h1v2(two);
        break;
    case 1:
        shard_h2v2_h3v1(two, v1_magnitudes, h3_seeds);
        break;
    default:
        shard_h1v1_h2v1(v1_magnitudes);
        break;
    }

    std::println("polygon_crossings_hostile_test: pedaco={} casos={}", shard.index, g_cases);
    const int expected_cases =
        k_build_is_slow ? k_floor_slow[shard.index] : k_floor_full[shard.index];
    if (g_cases != expected_cases) {
        std::println(
            "polygon_crossings_hostile_test: FALHOU piso de casos do pedaco {}, {} em vez de {}",
            shard.index, g_cases, expected_cases);
    }
    GLINTFX_CHECK(g_cases == expected_cases);
    std::println("tempos do pedaco {} (ms): forca_bruta={} calibracao={} varredura={}", shard.index,
                 g_ms_brute, g_ms_calib, g_ms_sweep);
    GLINTFX_CHECK(g_cases > 0);
}
