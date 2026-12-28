// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "gfss/value_interp.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

#include <glintfx/core/interpolate.hpp>

#include "gfss/color_interp.hpp"
#include "gfss/keyword_length.hpp"
#include "gfss/property_value_contract.hpp"
#include "gfss/value_blend.hpp"

// ANIM-INTERPOLATE IN-3 (cto-interp-in3.md, sections 2 E and 2 F): the value
// interpolation itself, after the pair has been classified as interpolable.
namespace glintfx::style::detail {
namespace {

using glintfx::style::gltfx_gfss_value;
using glintfx::style::gltfx_gfss_value_kind;

// Integers (CSS Values 4): the real interpolation, rounded to the nearest
// integer with the exact half going to +infinity. std::floor(x + 0.5), not
// std::round, which sends -1.5 to -2 (the standard says -1).
//
// The endpoints are answered from the integers themselves: a double cannot
// hold every long long above 2^53, so lerp of the converted endpoints would
// return a neighbour of `from` or `to`. NaN t falls through the comparisons
// to `from`, and so does an infinite t (gltfx_lerp answers NaN for it).
// A rounded result outside long long saturates at the bound: the cast is
// undefined behaviour when the value does not fit.
long long interpolate_integer(long long from, long long to, double t) noexcept {
    constexpr double k_two_pow_63 = 9223372036854775808.0; // exact in double
    if (t == 0.0) {
        return from;
    }
    if (t == 1.0) {
        return to;
    }
    const double real = gltfx_lerp(static_cast<double>(from), static_cast<double>(to), t);
    if (std::isnan(real)) {
        return from;
    }
    const double rounded = std::floor(real + 0.5);
    if (rounded >= k_two_pow_63) {
        return std::numeric_limits<long long>::max();
    }
    if (rounded < -k_two_pow_63) {
        return std::numeric_limits<long long>::min();
    }
    return static_cast<long long>(rounded);
}

gltfx_gfss_value integer_result(long long value) noexcept {
    gltfx_gfss_value out{};
    out.kind = gltfx_gfss_value_kind::integer;
    out.integer_value = value;
    return out;
}

// A keyword end becomes its length first (table A), then the same blend as
// any other length. Only reached for pairs that classify_value_pair already
// marked interpolable, so the keyword always resolves.
gltfx_gfss_value resolve_keyword_end(gltfx_gfss_property property,
                                     const gltfx_gfss_value &end) noexcept {
    return keyword_length_for(property, end).value_or(end);
}

// Clamps the result to the contract's range (CSS Values 4, section 3.1:
// the value is clamped to the range of the target context, after the
// interpolation). Applies to numbers and percentages, the natures a range
// is written for. clamp_range is not read here: a frame cannot be refused.
void clamp_to_contract_range(const glintfx::style::detail::property_value_contract &contract,
                             gltfx_gfss_value &value) noexcept {
    if (!contract.has_range) {
        return;
    }
    if (value.kind == gltfx_gfss_value_kind::number) {
        value.number = std::clamp(value.number, contract.range_min, contract.range_max);
    } else if (value.kind == gltfx_gfss_value_kind::percentage) {
        value.percentage = std::clamp(value.percentage, contract.range_min, contract.range_max);
    }
}

pair_reason reason_of(value_blend_error error) noexcept {
    return error == value_blend_error::mixed_units ? pair_reason::mixed_units
                                                   : pair_reason::mixed_natures;
}

} // namespace

std::expected<gltfx_gfss_value, pair_outcome> interpolate_value(gltfx_gfss_property property,
                                                                const gltfx_gfss_value &from,
                                                                const gltfx_gfss_value &to,
                                                                double t) noexcept {
    const pair_outcome outcome = classify_value_pair(property, from, to);
    if (outcome.verdict != pair_verdict::interpolable) {
        return std::unexpected(outcome);
    }
    if (from.kind == gltfx_gfss_value_kind::integer) {
        return integer_result(interpolate_integer(from.integer_value, to.integer_value, t));
    }
    const gltfx_gfss_value resolved_from = resolve_keyword_end(property, from);
    const gltfx_gfss_value resolved_to = resolve_keyword_end(property, to);
    auto blended = interpolate_scalar_value(resolved_from, resolved_to, t);
    if (!blended) {
        return std::unexpected(
            pair_outcome{pair_verdict::refused_pending, reason_of(blended.error())});
    }
    // operator* instead of value(): the error branch above already returned, and
    // value() may throw bad_expected_access, which must not leave this noexcept function.
    gltfx_gfss_value out = *blended;
    clamp_to_contract_range(property_value_contract_for(property), out);
    return out;
}

std::expected<gltfx_rgba, pair_outcome>
interpolate_color_value(const color_endpoint &from, const color_endpoint &to, double t) noexcept {
    if (from.is_current_color || to.is_current_color) {
        return std::unexpected(
            pair_outcome{pair_verdict::refused_pending, pair_reason::current_color});
    }
    return interpolate_color_oklab(from.value, to.value, t);
}

std::expected<gltfx_rgba, pair_outcome> interpolate_color_property(gltfx_gfss_property property,
                                                                   const color_endpoint &from,
                                                                   const color_endpoint &to,
                                                                   double t) noexcept {
    if (!property_value_contract_for(property).is_color) {
        return std::unexpected(
            pair_outcome{pair_verdict::refused_pending, pair_reason::not_a_color_property});
    }
    return interpolate_color_value(from, to, t);
}

} // namespace glintfx::style::detail
