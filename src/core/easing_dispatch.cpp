// SPDX-License-Identifier: AGPL-3.0-or-later
#include "core/easing_dispatch.hpp"

#include <cassert>
#include <limits>

#include "core/easing_access.hpp"
#include "core/easing_bezier.hpp"
#include "core/easing_penner.hpp"
#include "core/easing_steps.hpp"

// core/easing_dispatch.cpp - ANIM-EASING: the choice of the curve by its kind, one line per group.
// The switch has NO default: a new enumerator in easing.hpp is a -Wswitch warning here, and under
// -Werror a build error, until its branch exists. The Penner kinds all go to penner_progress
// (easing_penner_dispatch.cpp). The test enumeration (tests/easing_test.cpp) is checked against the
// enum by a static_assert, so a kind cannot be left out of the tests either.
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
    case gltfx_easing_kind::count:
        // The sentinel is not a curve: no gltfx_easing carries it, so this is a build mistake.
        break;
    }
    // Unreachable while every enumerator has a branch above. A kind that gets here is a build
    // mistake: it trips the assert in a debug build, and a release build gets NaN, never a silent
    // curve.
    assert(false && "gltfx_easing_kind without a branch in curve_progress");
    return std::numeric_limits<double>::quiet_NaN();
}

} // namespace glintfx
