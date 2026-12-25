// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include <glintfx/gfss/property.hpp>

// interpolation_class.hpp - ANIM-INTERPOLATE, IN-1 (TODO.md, wave W9-B;
// CTO decision cto-in1-decisoes-2212, sections 1, 2.3, 4, 6.1 and 7).
// INTERNAL: the public style facade is GFSS-API (W10), so nothing here
// is installed or promised in include/.
//
// Classifies each of the 104 properties of the v1 registry by what
// happens between two values, and answers which of the classes applies
// to a given property. The normative source of each class is the one
// the CTO decision names for it (section 2.3): CSS Transitions 1 and CSS
// Animations 1 for not_animatable, the MDN "Animatable CSS properties"
// page for discrete_shown_wins and for the discrete rule, and the spec
// of each value type for the interpolable ones.
//
// not_animatable means "does not become an animated value". It does NOT
// mean "remove from a @keyframes block": animation-timing-function is
// not animatable, yet inside @keyframes it gives the easing of each step
// (CSS Animations 1). A future @keyframes reader must keep it.
//
// An interpolable class with no interpolator yet is a NAMED REFUSAL at
// dispatch (the operation is refused with a named error, never silently
// treated as discrete). Units and keyword-against-number pairs are
// decided in IN-2 and IN-3, not here.

namespace glintfx::style::detail {

enum class interpolation_class : std::uint8_t {
    not_animatable,              // not processed inside a keyframe, unaffected by transitions
    discrete,                    // swaps from start to end at the midpoint (t < 0.5, t >= 0.5)
    discrete_shown_wins,         // a shown end holds for 0 < t < 1 (visibility, display)
    interpolable_number,         // number, integer, length, percentage, angle (same magnitude)
    interpolable_color,          // colour, in the colour space IN-3 decides
    interpolable_shadow_list,    // <shadow># (offset, blur, spread, colour; list shape)
    interpolable_transform_list, // transform list, function by function
    interpolable_filter_list,    // filter function list, with the initial value to complete it
    interpolable_basic_shape,    // basic shape of the same kind and reference box only
    interpolable_position,       // one or two axis positions, component by component
    interpolable_ratio,          // ratio, interpolated on the logarithm of the value
};

// Class of `property`. A value outside the registry returns `discrete`
// (the fail-safe default, the same convention as is_inherited()).
[[nodiscard]] interpolation_class interpolation_class_of(gltfx_gfss_property property) noexcept;

// Animatable: the property becomes an animated value (every class except
// not_animatable). An animation or transition property is never animated.
[[nodiscard]] constexpr bool is_animatable(interpolation_class value) noexcept {
    return value != interpolation_class::not_animatable;
}

// Interpolable: intermediate values are computed (the eight interpolable_*
// classes). discrete, discrete_shown_wins and not_animatable are not.
[[nodiscard]] constexpr bool is_interpolable(interpolation_class value) noexcept {
    switch (value) {
    case interpolation_class::interpolable_number:
    case interpolation_class::interpolable_color:
    case interpolation_class::interpolable_shadow_list:
    case interpolation_class::interpolable_transform_list:
    case interpolation_class::interpolable_filter_list:
    case interpolation_class::interpolable_basic_shape:
    case interpolation_class::interpolable_position:
    case interpolation_class::interpolable_ratio:
        return true;
    case interpolation_class::not_animatable:
    case interpolation_class::discrete:
    case interpolation_class::discrete_shown_wins:
        return false;
    }
    return false;
}

// Discrete rule (I5): the start value holds for t < 0.5, the end value
// from t >= 0.5, as the ANIM-INTERPOLATE line declares.
template <typename T>
[[nodiscard]] constexpr T discrete_value_at(const T &from, const T &to, double t) noexcept {
    return t < 0.5 ? from : to;
}

// Shown-wins rule (I6, visibility and display): when exactly one end is
// "shown" (visible for visibility; not none for display), that shown end
// holds for 0 < t < 1; outside that interval the nearest end is used
// (t <= 0 gives from, t >= 1 gives to). When both ends are shown, or
// neither is, the midpoint rule applies.
template <typename T>
[[nodiscard]] constexpr T shown_wins_value_at(const T &from, const T &to, bool from_shown,
                                              bool to_shown, double t) noexcept {
    if (from_shown == to_shown) {
        return discrete_value_at(from, to, t);
    }
    if (t <= 0.0) {
        return from;
    }
    if (t >= 1.0) {
        return to;
    }
    return from_shown ? from : to;
}

} // namespace glintfx::style::detail
