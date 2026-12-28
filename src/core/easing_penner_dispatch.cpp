// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "core/easing_penner.hpp"

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>

// core/easing_penner_dispatch.cpp - ANIM-EASING: the choice of a Penner curve by its kind. One row
// per family, in the enum's order, holding the in curve, the out curve and the in-out curve. The
// in-out of a generic family is combine_in_out of its in and out (family_in_out); back and elastic
// have their own in-out, which is not that combination (Penner's back in-out uses s * 1.525, the
// elastic in-out uses period 0.45). Within a family the variant is the position of the kind: in,
// out, then in-out. A new family is one row here and its enumerators in easing.hpp: the
// static_asserts below refuse a family the table does not list.
namespace glintfx {
namespace {

using penner::unit_curve;

// The in-out of a generic family, from its in and out.
template <unit_curve In, unit_curve Out> double family_in_out(double t) noexcept {
    return penner::combine_in_out(In, Out, t);
}

struct penner_family {
    unit_curve in;
    unit_curve out;
    unit_curve in_out;
};

constexpr std::array<penner_family, 10> k_families = {{
    {penner::sine_in, penner::sine_out, family_in_out<penner::sine_in, penner::sine_out>},
    {penner::quad_in, penner::quad_out, family_in_out<penner::quad_in, penner::quad_out>},
    {penner::cubic_in, penner::cubic_out, family_in_out<penner::cubic_in, penner::cubic_out>},
    {penner::quart_in, penner::quart_out, family_in_out<penner::quart_in, penner::quart_out>},
    {penner::quint_in, penner::quint_out, family_in_out<penner::quint_in, penner::quint_out>},
    {penner::expo_in, penner::expo_out, family_in_out<penner::expo_in, penner::expo_out>},
    {penner::circ_in, penner::circ_out, family_in_out<penner::circ_in, penner::circ_out>},
    {penner::back_in, penner::back_out, penner::back_in_out},
    {penner::elastic_in, penner::elastic_out, penner::elastic_in_out},
    {penner::bounce_in, penner::bounce_out, family_in_out<penner::bounce_in, penner::bounce_out>},
}};

constexpr std::size_t k_variants_per_family = 3;

constexpr std::size_t kind_index(gltfx_easing_kind kind) noexcept {
    return static_cast<std::size_t>(static_cast<std::uint8_t>(kind));
}

static_assert(kind_index(gltfx_easing_kind::bounce_in_out) -
                      kind_index(gltfx_easing_kind::sine_in) + 1 ==
                  k_families.size() * k_variants_per_family,
              "every Penner kind needs one row in k_families and no more");

} // namespace

double penner_progress(gltfx_easing_kind kind, double input) noexcept {
    const std::size_t index = kind_index(kind) - kind_index(gltfx_easing_kind::sine_in);
    if (index >= k_families.size() * k_variants_per_family) {
        // Only the Penner kinds reach here (curve_progress); any other kind is a build mistake.
        assert(false && "non-Penner gltfx_easing_kind passed to penner_progress");
        return std::numeric_limits<double>::quiet_NaN();
    }
    // The Penner formulas are not defined outside [0, 1]: the curve is held at its ends there.
    if (input < 0.0) {
        return 0.0;
    }
    if (input > 1.0) {
        return 1.0;
    }
    const penner_family &family = k_families[index / k_variants_per_family];
    switch (index % k_variants_per_family) {
    case 0:
        return family.in(input);
    case 1:
        return family.out(input);
    default:
        return family.in_out(input);
    }
}

} // namespace glintfx
