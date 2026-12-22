// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include <glintfx/gfss/property.hpp>

// interpolation_class.hpp - ANIM-INTERPOLATE, IN-1 (TODO.md, wave W9-B,
// line "ANIM-INTERPOLATE"; CTO plan section 3.B, criteria I1 and I5).
// INTERNAL: the public style facade is GFSS-API (W10), so nothing here
// is installed or promised in include/.
//
// The closed classification of every property of the v1 registry
// (property.hpp, 104 properties) as INTERPOLABLE by value type or
// DISCRETA (swaps at the midpoint). The class is read from the registry's
// own "tipo" column (property_value_contract.hpp), never retyped here:
// one source of truth, so a property cannot be classified in two places.
//
// The unit of an interpolable number (px against em, I3) and the pair
// keyword-against-number are NOT decided here: they belong to IN-2 and
// IN-3. This header only answers WHICH KIND of interpolation a property
// takes.

namespace glintfx::style::detail {

enum class interpolation_class : std::uint8_t {
    discrete,                 // swaps at the midpoint: start for t < 0.5, end for t >= 0.5
    interpolable_number,      // number, integer, length, percentage, angle (same magnitude)
    interpolable_time,        // <time>, in one unit
    interpolable_color,       // <color>, in the right colour space (IN-2 decides the space)
    interpolable_shadow_list, // <shadow># (offset, blur, spread, colour; list shape)
};

// Class of `property`. A value outside the registry returns `discrete`
// (the fail-safe default, the same convention as is_inherited()).
[[nodiscard]] interpolation_class interpolation_class_of(gltfx_gfss_property property) noexcept;

[[nodiscard]] constexpr bool is_interpolable(interpolation_class value) noexcept {
    return value != interpolation_class::discrete;
}

// Discrete rule (I5): the start value holds for t < 0.5, the end value
// from t >= 0.5, as the ANIM-INTERPOLATE line declares.
template <typename T>
[[nodiscard]] constexpr const T &discrete_value_at(const T &from, const T &to, double t) noexcept {
    return t < 0.5 ? from : to;
}

} // namespace glintfx::style::detail
