// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "core/easing_dispatch.hpp"

#include <limits>

#include "core/easing_access.hpp"
#include "core/easing_bezier.hpp"
#include "core/easing_penner.hpp"
#include "core/easing_steps.hpp"

// core/easing_dispatch.cpp - ANIM-EASING: the choice of the curve by its kind, one line per group.
// The switch has a default (R4, docs/api-conventions.md): a kind this build does not know, from a
// newer version, gives NaN and never aborts the consumer. So a new enumerator with no branch here
// is not a -Wswitch warning; the guard against it is the test, which runs every listed kind against
// its reference values (tests/easing_test.cpp). The Penner kinds all go to penner_progress
// (easing_penner_dispatch.cpp).
namespace glintfx {

double curve_progress(const gltfx_easing &easing, double input) noexcept {
    switch (easing.kind()) {
    case gltfx_easing_kind::linear:
        return input;
    case gltfx_easing_kind::css_ease:
    case gltfx_easing_kind::css_ease_in:
    case gltfx_easing_kind::css_ease_out:
    case gltfx_easing_kind::css_ease_in_out:
    case gltfx_easing_kind::cubic_bezier:
        return bezier_progress(easing_access::points(easing), input);
    case gltfx_easing_kind::steps:
        return steps_progress(easing, input);
    case gltfx_easing_kind::sine_in:
    case gltfx_easing_kind::sine_out:
    case gltfx_easing_kind::sine_in_out:
    case gltfx_easing_kind::quad_in:
    case gltfx_easing_kind::quad_out:
    case gltfx_easing_kind::quad_in_out:
    case gltfx_easing_kind::cubic_in:
    case gltfx_easing_kind::cubic_out:
    case gltfx_easing_kind::cubic_in_out:
    case gltfx_easing_kind::quart_in:
    case gltfx_easing_kind::quart_out:
    case gltfx_easing_kind::quart_in_out:
    case gltfx_easing_kind::quint_in:
    case gltfx_easing_kind::quint_out:
    case gltfx_easing_kind::quint_in_out:
    case gltfx_easing_kind::expo_in:
    case gltfx_easing_kind::expo_out:
    case gltfx_easing_kind::expo_in_out:
    case gltfx_easing_kind::circ_in:
    case gltfx_easing_kind::circ_out:
    case gltfx_easing_kind::circ_in_out:
    case gltfx_easing_kind::back_in:
    case gltfx_easing_kind::back_out:
    case gltfx_easing_kind::back_in_out:
    case gltfx_easing_kind::elastic_in:
    case gltfx_easing_kind::elastic_out:
    case gltfx_easing_kind::elastic_in_out:
    case gltfx_easing_kind::bounce_in:
    case gltfx_easing_kind::bounce_out:
    case gltfx_easing_kind::bounce_in_out:
        return penner_progress(easing.kind(), input);
    default:
        // A kind with no branch here is unknown to this build (R4): NaN in every build, no abort.
        return std::numeric_limits<double>::quiet_NaN();
    }
}

} // namespace glintfx
