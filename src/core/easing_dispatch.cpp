// SPDX-License-Identifier: AGPL-3.0-or-later
#include "core/easing_dispatch.hpp"

#include "core/easing_access.hpp"
#include "core/easing_bezier.hpp"
#include "core/easing_penner.hpp"
#include "core/easing_steps.hpp"

// core/easing_dispatch.cpp - ANIM-EASING: the choice of the curve by its kind, one line per group.
// The Penner families are chosen by penner_progress (easing_penner_dispatch.cpp); the test
// enumeration (tests/easing_test.cpp) lists every enumerator, so a new kind cannot go unnoticed.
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
    default:
        break;
    }
    return penner_progress(easing.kind(), input);
}

} // namespace glintfx
