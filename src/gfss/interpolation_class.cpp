// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "gfss/interpolation_class.hpp"

#include <cstddef>

#include "gfss/property_value_contract.hpp"

// interpolation_class.cpp - ANIM-INTERPOLATE IN-1. The class of a
// property is read from the registry's "tipo" column
// (property_value_contract.hpp) where that column decides it, never
// copied. Anything the column cannot decide is a NAMED exception below,
// and an exception is every rule that does not come out of the column
// mechanically:
//   - the 12 transition-* and animation-* properties: not_animatable
//     (CSS Transitions 1, CSS Animations 1);
//   - display and visibility: discrete_shown_wins (MDN);
//   - gltfx-Chaos_Seed: discrete, a NAME not a magnitude (CTO section 4.2);
//   - text-shadow and box-shadow: the <shadow># list, by the amendment of
//     12/10/2026;
//   - transform, filter and backdrop-filter, clip-path, transform-origin
//     and background-position, aspect-ratio: the composite classes of the
//     CTO decision, section 2.3.
// Everything else comes from the column: a colour contract is a colour,
// a numeric nature is a number, a raw composite left over is discrete,
// and a keyword-only contract is discrete.

namespace glintfx::style::detail {

namespace {

constexpr unsigned k_numeric_natures =
    k_nature_length | k_nature_percentage | k_nature_number | k_nature_integer | k_nature_angle;

} // namespace

interpolation_class interpolation_class_of(gltfx_gfss_property property) noexcept {
    // Fail-safe for a value outside the registry (never an out-of-bounds read).
    if (static_cast<std::size_t>(property) >= gltfx_gfss_property_count) {
        return interpolation_class::discrete;
    }

    // Named exceptions, the ones the column cannot decide.
    switch (property) {
    case gltfx_gfss_property::transition_property:
    case gltfx_gfss_property::transition_duration:
    case gltfx_gfss_property::transition_timing_function:
    case gltfx_gfss_property::transition_delay:
    case gltfx_gfss_property::animation_name:
    case gltfx_gfss_property::animation_duration:
    case gltfx_gfss_property::animation_timing_function:
    case gltfx_gfss_property::animation_delay:
    case gltfx_gfss_property::animation_iteration_count:
    case gltfx_gfss_property::animation_direction:
    case gltfx_gfss_property::animation_fill_mode:
    case gltfx_gfss_property::animation_play_state:
        return interpolation_class::not_animatable;
    case gltfx_gfss_property::display:
    case gltfx_gfss_property::visibility:
        return interpolation_class::discrete_shown_wins;
    case gltfx_gfss_property::gltfx_chaos_seed:
        return interpolation_class::discrete;
    case gltfx_gfss_property::text_shadow:
    case gltfx_gfss_property::box_shadow:
        return interpolation_class::interpolable_shadow_list;
    case gltfx_gfss_property::transform:
        return interpolation_class::interpolable_transform_list;
    case gltfx_gfss_property::filter:
    case gltfx_gfss_property::backdrop_filter:
        return interpolation_class::interpolable_filter_list;
    case gltfx_gfss_property::clip_path:
        return interpolation_class::interpolable_basic_shape;
    case gltfx_gfss_property::transform_origin:
    case gltfx_gfss_property::background_position:
        return interpolation_class::interpolable_position;
    case gltfx_gfss_property::aspect_ratio:
        return interpolation_class::interpolable_ratio;
    default:
        break;
    }

    // Mechanical rules, read from the registry's own contract.
    const property_value_contract &contract = property_value_contract_for(property);
    if (contract.is_color) {
        return interpolation_class::interpolable_color;
    }
    if (contract.raw_composite) {
        // A raw composite the exceptions above do not name (background-image,
        // border-image-source, font-family, content): discrete.
        return interpolation_class::discrete;
    }
    if ((contract.accepted_natures & k_numeric_natures) != 0) {
        return interpolation_class::interpolable_number;
    }
    // Keyword-only property (no numeric nature): swaps at the midpoint.
    return interpolation_class::discrete;
}

} // namespace glintfx::style::detail
