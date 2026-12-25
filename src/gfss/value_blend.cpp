// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "gfss/value_blend.hpp"

#include <cmath>
#include <optional>

#include <glintfx/core/interpolate.hpp>

namespace glintfx::style::detail {
namespace {

// Names the reason two values cannot be interpolated, or nothing when
// they share nature and unit. Checked before any arithmetic, so a refused
// pair never produces a number.
std::optional<value_blend_error> refusal_of(const gltfx_gfss_value &from,
                                            const gltfx_gfss_value &to) {
    if (from.kind != to.kind) {
        return value_blend_error::mixed_natures;
    }
    switch (from.kind) {
    case gltfx_gfss_value_kind::number:
    case gltfx_gfss_value_kind::percentage:
        return std::nullopt;
    case gltfx_gfss_value_kind::length:
        if (from.length.unit != to.length.unit) {
            return value_blend_error::mixed_units;
        }
        return std::nullopt;
    case gltfx_gfss_value_kind::angle:
        if (from.angle.unit != to.angle.unit) {
            return value_blend_error::mixed_units;
        }
        return std::nullopt;
    case gltfx_gfss_value_kind::time:
        if (from.duration.unit != to.duration.unit) {
            return value_blend_error::mixed_units;
        }
        return std::nullopt;
    case gltfx_gfss_value_kind::keyword:
    case gltfx_gfss_value_kind::integer:
        return value_blend_error::not_scalar;
    }
    return value_blend_error::not_scalar;
}

// The magnitude a scalar value carries. Only reached for the five scalar
// natures, because refusal_of() has already turned keyword and integer away.
double magnitude_of(const gltfx_gfss_value &value) {
    switch (value.kind) {
    case gltfx_gfss_value_kind::number:
        return value.number;
    case gltfx_gfss_value_kind::percentage:
        return value.percentage;
    case gltfx_gfss_value_kind::length:
        return value.length.magnitude;
    case gltfx_gfss_value_kind::angle:
        return value.angle.magnitude;
    case gltfx_gfss_value_kind::time:
        return value.duration.magnitude;
    case gltfx_gfss_value_kind::keyword:
    case gltfx_gfss_value_kind::integer:
        return std::nan("");
    }
    return std::nan("");
}

// A copy of `like` (its nature and its unit) carrying `magnitude` in the
// field its own nature uses.
gltfx_gfss_value with_magnitude(const gltfx_gfss_value &like, double magnitude) {
    gltfx_gfss_value out = like;
    switch (like.kind) {
    case gltfx_gfss_value_kind::number:
        out.number = magnitude;
        break;
    case gltfx_gfss_value_kind::percentage:
        out.percentage = magnitude;
        break;
    case gltfx_gfss_value_kind::length:
        out.length.magnitude = magnitude;
        break;
    case gltfx_gfss_value_kind::angle:
        out.angle.magnitude = magnitude;
        break;
    case gltfx_gfss_value_kind::time:
        out.duration.magnitude = magnitude;
        break;
    case gltfx_gfss_value_kind::keyword:
    case gltfx_gfss_value_kind::integer:
        break;
    }
    return out;
}

} // namespace

std::expected<gltfx_gfss_value, value_blend_error>
interpolate_scalar_value(const gltfx_gfss_value &from, const gltfx_gfss_value &to,
                         double t) noexcept {
    if (const auto refusal = refusal_of(from, to)) {
        return std::unexpected(*refusal);
    }
    // gltfx_lerp, not a + t * (b - a): the far end is exact (core/interpolate.hpp).
    return with_magnitude(from, gltfx_lerp(magnitude_of(from), magnitude_of(to), t));
}

} // namespace glintfx::style::detail
