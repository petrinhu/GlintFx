// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "gfss/value_interp.hpp"

#include "gfss/keyword_length.hpp"
#include "gfss/value_blend.hpp"
#include "gfss/value_list_interp.hpp"

// ANIM-INTERPOLATE IN-3 (cto-interp-in3.md, section 2): the classification
// of a pair of values. It answers BEFORE value_blend (IN-2, unchanged) is
// asked, so a discrete pair is never reported as a mixed-nature refusal.
namespace glintfx::style::detail {
namespace {

using glintfx::style::gltfx_gfss_length_unit;
using glintfx::style::gltfx_gfss_property;
using glintfx::style::gltfx_gfss_value;
using glintfx::style::gltfx_gfss_value_kind;

pair_outcome interpolable_outcome() noexcept {
    return pair_outcome{pair_verdict::interpolable, pair_reason::none};
}

pair_outcome discrete_outcome() noexcept {
    return pair_outcome{pair_verdict::discrete, pair_reason::none};
}

pair_outcome pending_outcome(pair_reason reason) noexcept {
    return pair_outcome{pair_verdict::refused_pending, reason};
}

bool is_length_or_percentage(gltfx_gfss_value_kind kind) noexcept {
    return kind == gltfx_gfss_value_kind::length || kind == gltfx_gfss_value_kind::percentage;
}

// A keyword pair: discrete, unless table A resolves the keyword to a length
// that the other side can be blended with (same unit, as value_blend asks).
pair_outcome classify_keyword_pair(gltfx_gfss_property property, const gltfx_gfss_value &from,
                                   const gltfx_gfss_value &to) noexcept {
    const bool from_is_keyword = from.kind == gltfx_gfss_value_kind::keyword;
    const bool to_is_keyword = to.kind == gltfx_gfss_value_kind::keyword;
    if (from_is_keyword && to_is_keyword) {
        return discrete_outcome();
    }
    const gltfx_gfss_value &keyword = from_is_keyword ? from : to;
    const gltfx_gfss_value &other = from_is_keyword ? to : from;
    const auto resolved = keyword_length_for(property, keyword);
    if (!resolved || other.kind != gltfx_gfss_value_kind::length) {
        return discrete_outcome();
    }
    if (other.length.unit != gltfx_gfss_length_unit::px) {
        return pending_outcome(pair_reason::mixed_units);
    }
    return interpolable_outcome();
}

// Integers (z-index, order) interpolate with each other, and nothing else.
pair_outcome classify_integer_pair(const gltfx_gfss_value &from,
                                   const gltfx_gfss_value &to) noexcept {
    if (from.kind == gltfx_gfss_value_kind::integer && to.kind == gltfx_gfss_value_kind::integer) {
        return interpolable_outcome();
    }
    return pending_outcome(pair_reason::mixed_natures);
}

// A number against a length or a percentage: the standard never mixes them
// (CSS Values 4), so the pair is discrete. A length against a percentage is
// interpolable in the standard, so it waits for the resolver.
pair_outcome classify_numeric_pair(const gltfx_gfss_value &from,
                                   const gltfx_gfss_value &to) noexcept {
    if (from.kind == to.kind) {
        if (!interpolate_scalar_value(from, to, 0.0).has_value()) {
            return pending_outcome(pair_reason::mixed_units);
        }
        return interpolable_outcome();
    }
    const bool number_against_dimension =
        (from.kind == gltfx_gfss_value_kind::number && is_length_or_percentage(to.kind)) ||
        (to.kind == gltfx_gfss_value_kind::number && is_length_or_percentage(from.kind));
    if (number_against_dimension) {
        return discrete_outcome();
    }
    if (is_length_or_percentage(from.kind) && is_length_or_percentage(to.kind)) {
        return pending_outcome(pair_reason::length_against_percentage);
    }
    return pending_outcome(pair_reason::mixed_natures);
}

} // namespace

pair_outcome classify_value_pair(gltfx_gfss_property property, const gltfx_gfss_value &from,
                                 const gltfx_gfss_value &to) noexcept {
    // A mark is not a value: a single component that is one cannot be blended
    // here, only the whole list can (value_list_interp.hpp). Named, never silent.
    if (is_list_mark(property, from) || is_list_mark(property, to)) {
        return pending_outcome(pair_reason::needs_value_list);
    }
    if (from.kind == gltfx_gfss_value_kind::keyword || to.kind == gltfx_gfss_value_kind::keyword) {
        return classify_keyword_pair(property, from, to);
    }
    if (from.kind == gltfx_gfss_value_kind::integer || to.kind == gltfx_gfss_value_kind::integer) {
        return classify_integer_pair(from, to);
    }
    return classify_numeric_pair(from, to);
}

} // namespace glintfx::style::detail
