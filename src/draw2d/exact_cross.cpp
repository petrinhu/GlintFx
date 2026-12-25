// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/exact_cross.hpp"

#include <algorithm>
#include <bit>
#include <climits>
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "draw2d/wide_int.hpp"

// draw2d/exact_cross.cpp - R2D-TEXTURE, fatia T4b-A-fix4: exact_cross() of exact_cross.hpp, in
// signed whole numbers of 32-bit limbs. The integers live in draw2d/wide_int.hpp since D-WP1-0283
// (shared with the crossing order); this file keeps only the leading digits and the product.
namespace glintfx::draw2d {

namespace {

using namespace wide_int;

constexpr int k_leading_bits = 63; // kept below 2^63, so the conversion is from a signed integer

// The leading 63 bits of w as m * 2^e, m in [2^62, 2^63); the bits below are dropped (an error
// below 2^-62 of the value), and the conversion of m to double rounds once (2^-53).
[[nodiscard]] exact_cross_value leading_of(const whole &w, int base) noexcept {
    if (w.size == 0) {
        return exact_cross_value{};
    }
    const std::uint32_t top = w.limb[w.size - 1];
    const int top_bits = k_limb_bits - std::countl_zero(top);
    const int length = (static_cast<int>(w.size) - 1) * k_limb_bits + top_bits;
    const int from = length - k_leading_bits;
    std::uint64_t digits = 0;
    for (int bit = length - 1; bit >= from; --bit) {
        digits = (digits << 1U) | bit_of(w, bit);
    }
    const double m = static_cast<double>(digits);
    return exact_cross_value{w.negative ? -1 : 1, w.negative ? -m : m, from + base};
}

} // namespace

exact_cross_value exact_cross(glintfx::gltfx_vec2_world a, glintfx::gltfx_vec2_world b,
                              glintfx::gltfx_vec2_world c, glintfx::gltfx_vec2_world d) noexcept {
    const std::array<double, 8> values{a.x, a.y, b.x, b.y, c.x, c.y, d.x, d.y};
    int base = INT_MAX;
    for (const double value : values) {
        base = value == 0.0 ? base : std::min(base, unit_exponent(value));
    }
    base = base == INT_MAX ? 0 : base;
    const whole bx_ax = add(whole_of(b.x, base), negated(whole_of(a.x, base)));
    const whole by_ay = add(whole_of(b.y, base), negated(whole_of(a.y, base)));
    const whole dx_cx = add(whole_of(d.x, base), negated(whole_of(c.x, base)));
    const whole dy_cy = add(whole_of(d.y, base), negated(whole_of(c.y, base)));
    const whole value = add(multiply(bx_ax, dy_cy), negated(multiply(by_ay, dx_cx)));
    return leading_of(value, 2 * base);
}

} // namespace glintfx::draw2d
