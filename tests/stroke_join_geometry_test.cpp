// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <print>

#include "draw2d/stroke_join_geometry.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// stroke_join_geometry_test.cpp - R2D-STROKE-PATH, fatia S1. Every expected value is written by
// hand from the geometry (a corner of 90 degrees has a miter ratio of sqrt 2, a corner of 120
// degrees has exactly 2, and so on), never read from the code. The enumeration is closed and its
// count is checked against a constant: zero cases swept reprova (GL-40). No GL, no window.

using glintfx::draw2d::join_corner;
using glintfx::draw2d::join_kind;
using glintfx::draw2d::join_point;
using glintfx::draw2d::join_style;
using glintfx::draw2d::join_unit;
using glintfx::draw2d::miter_tip;
using glintfx::draw2d::outer_point;
using glintfx::draw2d::outer_side;
using glintfx::draw2d::resolve_join_kind;
using glintfx::draw2d::round_arc_point;
using glintfx::draw2d::round_step_count;

namespace {

constexpr double k_tolerance = 1e-12;
constexpr double k_pi = 3.14159265358979323846;

[[nodiscard]] bool near_point(join_point got, double x, double y) {
    return std::abs(got.x - x) <= k_tolerance && std::abs(got.y - y) <= k_tolerance;
}

// The unit direction after a turn of `degrees`: left (counter-clockwise) or right.
[[nodiscard]] join_unit leaving(double degrees, bool left) {
    const double radians = degrees * k_pi / 180.0;
    return join_unit{std::cos(radians), left ? std::sin(radians) : -std::sin(radians)};
}

[[nodiscard]] join_corner corner_of(join_unit in, join_unit out, double half_width) {
    return join_corner{join_point{0.0, 0.0}, in, out, half_width};
}

constexpr join_unit k_east{1.0, 0.0};

struct kind_row {
    double degrees;
    double limit;
    join_style style;
    join_kind want;
};

// The closed enumeration: 16 rows (3 styles x 4 turns, with the miter rows at both limits) x 2
// sides = 32 cases. The kind of each is written here by hand. A miter is kept while its ratio 1 /
// cos(turn / 2) is at most the limit: 30 (1.035), 90 (1.414) and 135 (2.613) against limit 4; 30
// and 90 against limit 2; 135 and 180 are bevels against limit 2; 180 is a bevel always (ratio
// infinite).
constexpr kind_row k_kind_rows[] = {
    {30.0, 4.0, join_style::miter, join_kind::miter},
    {90.0, 4.0, join_style::miter, join_kind::miter},
    {135.0, 4.0, join_style::miter, join_kind::miter},
    {180.0, 4.0, join_style::miter, join_kind::bevel},
    {30.0, 2.0, join_style::miter, join_kind::miter},
    {90.0, 2.0, join_style::miter, join_kind::miter},
    {135.0, 2.0, join_style::miter, join_kind::bevel},
    {180.0, 2.0, join_style::miter, join_kind::bevel},
    {30.0, 4.0, join_style::bevel, join_kind::bevel},
    {90.0, 4.0, join_style::bevel, join_kind::bevel},
    {135.0, 4.0, join_style::bevel, join_kind::bevel},
    {180.0, 4.0, join_style::bevel, join_kind::bevel},
    {30.0, 4.0, join_style::round, join_kind::round},
    {90.0, 4.0, join_style::round, join_kind::round},
    {135.0, 4.0, join_style::round, join_kind::round},
    {180.0, 4.0, join_style::round, join_kind::round},
};
static_assert(std::size(k_kind_rows) == 16U);

} // namespace

GLINTFX_TEST(stroke_join_closed_table_of_kinds) {
    std::size_t counted = 0U;
    std::size_t wrong = 0U;
    for (const kind_row &r : k_kind_rows) {
        for (const bool left : {true, false}) {
            const join_corner c = corner_of(k_east, leaving(r.degrees, left), 1.0);
            const join_kind got = resolve_join_kind(c, r.style, r.limit);
            ++counted;
            if (got != r.want) {
                ++wrong;
                std::println("stroke_join_geometry_test: FALHOU style={} giro={} esquerda={} "
                             "limite={} resposta={} esperado={}",
                             static_cast<int>(r.style), r.degrees, left, r.limit,
                             static_cast<int>(got), static_cast<int>(r.want));
            }
        }
    }
    std::println("stroke_join_geometry_test: tabela casos={} erradas={}", counted, wrong);
    GLINTFX_CHECK_EQ(counted, std::size_t{32});
    GLINTFX_CHECK_EQ(wrong, std::size_t{0});
}

GLINTFX_TEST(stroke_join_miter_tip_sits_on_the_outer_side) {
    // Left turn of 90: the corner is at (1, -1) on the right of travel, half width 1.
    GLINTFX_CHECK(near_point(miter_tip(corner_of(k_east, leaving(90.0, true), 1.0)), 1.0, -1.0));
    // Right turn of 90: mirrored, (1, 1).
    GLINTFX_CHECK(near_point(miter_tip(corner_of(k_east, leaving(90.0, false), 1.0)), 1.0, 1.0));
    // Left turn of 135, half width 1: 1 + sqrt 2 along x and -1 along y (distance 2.613).
    const double root2 = std::sqrt(2.0);
    GLINTFX_CHECK(
        near_point(miter_tip(corner_of(k_east, leaving(135.0, true), 1.0)), 1.0 + root2, -1.0));
    // Half width 2 scales the tip: a left turn of 90 gives (2, -2).
    GLINTFX_CHECK(near_point(miter_tip(corner_of(k_east, leaving(90.0, true), 2.0)), 2.0, -2.0));
}

GLINTFX_TEST(stroke_join_miter_limit_boundary_and_bevel_on_failure) {
    // 90 degrees has ratio sqrt 2 = 1.414: a limit of 1.4 fails, 1.5 passes.
    const join_corner ninety = corner_of(k_east, leaving(90.0, true), 1.0);
    GLINTFX_CHECK(resolve_join_kind(ninety, join_style::miter, 1.4) == join_kind::bevel);
    GLINTFX_CHECK(resolve_join_kind(ninety, join_style::miter, 1.5) == join_kind::miter);
    // 120 degrees: the dot product of the directions is exactly -0.5 and the ratio is exactly 2.
    // Equality is a miter; just under it is a bevel.
    const join_corner onetwenty = corner_of(k_east, join_unit{-0.5, std::sqrt(3.0) / 2.0}, 1.0);
    GLINTFX_CHECK(resolve_join_kind(onetwenty, join_style::miter, 2.0) == join_kind::miter);
    GLINTFX_CHECK(resolve_join_kind(onetwenty, join_style::miter, 1.99) == join_kind::bevel);
    // The tip of that miter, at the limit with half width 1: the ratio 2 gives a distance of
    // exactly 2, and the tip is (sqrt 3, -1) on the outer (right) side of a left turn.
    const join_point onetwenty_tip = miter_tip(onetwenty);
    GLINTFX_CHECK(near_point(onetwenty_tip, std::sqrt(3.0), -1.0));
    GLINTFX_CHECK(std::abs(std::hypot(onetwenty_tip.x, onetwenty_tip.y) - 2.0) <= k_tolerance);
    // 160 degrees has ratio 5.76, past the default limit of 4.
    const join_corner onesixty = corner_of(k_east, leaving(160.0, true), 1.0);
    GLINTFX_CHECK(resolve_join_kind(onesixty, join_style::miter, 4.0) == join_kind::bevel);
    // A NaN limit is never a miter by accident.
    const double nan = std::numeric_limits<double>::quiet_NaN();
    GLINTFX_CHECK(resolve_join_kind(ninety, join_style::miter, nan) == join_kind::bevel);
}

GLINTFX_TEST(stroke_join_reversal_is_a_bevel_under_miter) {
    // A 180 degree reversal: the two outer offsets of a unit half width lie on one line, (0, 1) and
    // (0, -1), and no miter tip is ever made (the formula would divide by zero).
    const join_corner back = corner_of(k_east, join_unit{-1.0, 0.0}, 1.0);
    for (const double limit : {4.0, 1e9, std::numeric_limits<double>::infinity()}) {
        GLINTFX_CHECK(resolve_join_kind(back, join_style::miter, limit) == join_kind::bevel);
    }
    GLINTFX_CHECK(near_point(outer_point(back, k_east), 0.0, 1.0));
    GLINTFX_CHECK(near_point(outer_point(back, join_unit{-1.0, 0.0}), 0.0, -1.0));
    const join_point tip = miter_tip(back);
    GLINTFX_CHECK(std::isfinite(tip.x) && std::isfinite(tip.y));
}

GLINTFX_TEST(stroke_join_reversal_decided_by_cross_and_dot) {
    // The decision of a reversal reads both products. Exact reversal: the cross product is exactly
    // 0 and the dot product is exactly -1. The expected answer is a bevel for every limit.
    const join_unit back_dir{-1.0, 0.0};
    const double cross = (k_east.x * back_dir.y) - (k_east.y * back_dir.x);
    const double dot = (k_east.x * back_dir.x) + (k_east.y * back_dir.y);
    GLINTFX_CHECK(cross == 0.0);
    GLINTFX_CHECK(dot == -1.0);
    const join_corner back = corner_of(k_east, back_dir, 1.0);
    GLINTFX_CHECK(resolve_join_kind(back, join_style::miter, 4.0) == join_kind::bevel);
    GLINTFX_CHECK(resolve_join_kind(back, join_style::miter, 1e9) == join_kind::bevel);
    // Near reversal: cross still exactly 0, dot one ulp above -1. With a huge limit the scalar
    // test alone would keep a miter (1e18 * 1.1e-16 is about 111, not below 2); it must be a bevel.
    const join_unit almost{std::nextafter(-1.0, 0.0), 0.0};
    const double cross_almost = (k_east.x * almost.y) - (k_east.y * almost.x);
    const double dot_almost = (k_east.x * almost.x) + (k_east.y * almost.y);
    GLINTFX_CHECK(cross_almost == 0.0);
    GLINTFX_CHECK(dot_almost > -1.0 && dot_almost < 0.0);
    const join_corner nearly = corner_of(k_east, almost, 1.0);
    GLINTFX_CHECK(resolve_join_kind(nearly, join_style::miter, 1e9) == join_kind::bevel);
    // Round keeps round on a reversal: the decision above is for miter only.
    GLINTFX_CHECK(resolve_join_kind(back, join_style::round, 4.0) == join_kind::round);
}

GLINTFX_TEST(stroke_join_collinear_has_no_corner) {
    const join_corner straight = corner_of(k_east, k_east, 1.0);
    for (const join_style style : {join_style::miter, join_style::bevel, join_style::round}) {
        GLINTFX_CHECK(resolve_join_kind(straight, style, 4.0) == join_kind::none);
    }
    GLINTFX_CHECK_EQ(round_step_count(straight, 0.5), std::uint32_t{0});
}

GLINTFX_TEST(stroke_join_round_step_count_is_ceil_of_turn_over_step) {
    // Step 0.5 radians: 30 -> 0.524/0.5 = 1.05 -> 2; 90 -> 3.14 -> 4; 135 -> 4.71 -> 5;
    // 180 -> 6.28 -> 7.
    GLINTFX_CHECK_EQ(round_step_count(corner_of(k_east, leaving(30.0, true), 1.0), 0.5),
                     std::uint32_t{2});
    GLINTFX_CHECK_EQ(round_step_count(corner_of(k_east, leaving(90.0, true), 1.0), 0.5),
                     std::uint32_t{4});
    GLINTFX_CHECK_EQ(round_step_count(corner_of(k_east, leaving(135.0, true), 1.0), 0.5),
                     std::uint32_t{5});
    GLINTFX_CHECK_EQ(round_step_count(corner_of(k_east, join_unit{-1.0, 0.0}, 1.0), 0.5),
                     std::uint32_t{7});
    // A step that is not positive gives no segments, never a division by zero.
    GLINTFX_CHECK_EQ(round_step_count(corner_of(k_east, leaving(90.0, true), 1.0), 0.0),
                     std::uint32_t{0});
}

GLINTFX_TEST(stroke_join_round_arc_stays_on_the_circle_and_ends_on_the_offsets) {
    // Left turn of 90, half width 2, 4 segments: the ends are (0, -2) and (2, 0) exactly, and the
    // middle point is (sqrt 2, -sqrt 2), at distance 2 from the corner.
    const join_corner c = corner_of(k_east, leaving(90.0, true), 2.0);
    GLINTFX_CHECK(near_point(round_arc_point(c, 4U, 0U), 0.0, -2.0));
    GLINTFX_CHECK(near_point(round_arc_point(c, 4U, 4U), 2.0, 0.0));
    GLINTFX_CHECK(near_point(round_arc_point(c, 4U, 2U), std::sqrt(2.0), -std::sqrt(2.0)));
    for (std::uint32_t i = 1U; i < 4U; ++i) {
        const join_point p = round_arc_point(c, 4U, i);
        GLINTFX_CHECK(std::abs(std::hypot(p.x, p.y) - 2.0) <= k_tolerance);
    }
}

GLINTFX_TEST(stroke_join_round_180_midpoint_lies_ahead_of_the_corner) {
    // A reversal rounds ahead: with 2 segments the middle of the arc is at (1, 0) for a unit half
    // width, which is along the incoming direction, not behind it.
    const join_corner back = corner_of(k_east, join_unit{-1.0, 0.0}, 1.0);
    GLINTFX_CHECK(near_point(round_arc_point(back, 2U, 1U), 1.0, 0.0));
    GLINTFX_CHECK(near_point(round_arc_point(back, 2U, 0U), 0.0, 1.0));
    GLINTFX_CHECK(near_point(round_arc_point(back, 2U, 2U), 0.0, -1.0));
}

GLINTFX_TEST(stroke_join_round_sweep_counts_every_interior_point) {
    // Turns 30, 90, 135, 180 on both sides with step 0.5: interior points 1, 3, 4, 6 per side,
    // so 14 per side and 28 in all. Each interior point must lie on the circle of its half width.
    const double turns[] = {30.0, 90.0, 135.0, 180.0};
    std::size_t checked = 0U;
    std::size_t off_circle = 0U;
    for (const double degrees : turns) {
        for (const bool left : {true, false}) {
            const join_corner c = corner_of(k_east, leaving(degrees, left), 3.0);
            const std::uint32_t steps = round_step_count(c, 0.5);
            for (std::uint32_t i = 1U; i < steps; ++i) {
                const join_point p = round_arc_point(c, steps, i);
                ++checked;
                if (std::abs(std::hypot(p.x, p.y) - 3.0) > 1e-9) {
                    ++off_circle;
                }
            }
        }
    }
    std::println("stroke_join_geometry_test: arco pontos_internos={} fora_do_circulo={}", checked,
                 off_circle);
    GLINTFX_CHECK_EQ(checked, std::size_t{28});
    GLINTFX_CHECK_EQ(off_circle, std::size_t{0});
    GLINTFX_CHECK(outer_side(corner_of(k_east, leaving(90.0, true), 1.0)) == -1.0);
}
