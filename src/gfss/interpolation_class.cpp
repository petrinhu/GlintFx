// SPDX-License-Identifier: AGPL-3.0-or-later
#include "gfss/interpolation_class.hpp"

#include <cstddef>

#include "gfss/property_value_contract.hpp"

// interpolation_class.cpp - ANIM-INTERPOLATE IN-1. The class of a
// property is read from its registry contract (the "tipo" column,
// property_value_contract.hpp), never copied: one source of truth.
//
// Order of the rules matters: a colour is checked before the raw
// composites, a time before the plain numbers (a <time>-list contract
// also carries number/integer natures, so `number` would otherwise win).
// The raw composites enumerated as interpolable are only the shadow
// lists (<shadow>#, the ANIM-INTERPOLATE amendment of 12/10/2026); every
// other raw composite is discrete until the CTO decides it.

namespace glintfx::style::detail {

namespace {

constexpr unsigned k_interpolable_numeric_natures =
    k_nature_length | k_nature_percentage | k_nature_number | k_nature_integer | k_nature_angle;

} // namespace

interpolation_class interpolation_class_of(gltfx_gfss_property property) noexcept {
    // Fail-safe for a value outside the registry (never an out-of-bounds read).
    if (static_cast<std::size_t>(property) >= gltfx_gfss_property_count) {
        return interpolation_class::discrete;
    }
    const property_value_contract &contract = property_value_contract_for(property);
    if (contract.is_color) {
        return interpolation_class::interpolable_color;
    }
    if (contract.raw_composite) {
        if (property == gltfx_gfss_property::box_shadow ||
            property == gltfx_gfss_property::text_shadow) {
            return interpolation_class::interpolable_shadow_list;
        }
        return interpolation_class::discrete;
    }
    if ((contract.accepted_natures & k_nature_time) != 0) {
        return interpolation_class::interpolable_time;
    }
    if ((contract.accepted_natures & k_interpolable_numeric_natures) != 0) {
        return interpolation_class::interpolable_number;
    }
    // Keyword-only property (no numeric nature): swaps at the midpoint.
    return interpolation_class::discrete;
}

} // namespace glintfx::style::detail
