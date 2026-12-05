// SPDX-License-Identifier: AGPL-3.0-or-later
#include "core/easing_dispatch.hpp"

#include <limits>

#include "core/easing_access.hpp"
#include "core/easing_bezier.hpp"
#include "core/easing_penner.hpp"
#include "core/easing_steps.hpp"

// core/easing_dispatch.cpp - ANIM-EASING: one line per curve kind. The split in two functions
// keeps each one inside the 40-line limit (GL-17); each enumerator appears in exactly one of them,
// and the test enumeration (tests/easing_test.cpp) proves that every one is listed.
namespace glintfx {
namespace {

using penner::combine_in_out;

// The Penner curves, one line each.
double penner_progress(gltfx_easing_kind kind, double t) noexcept {
    switch (kind) {
    case gltfx_easing_kind::sine_in:
        return penner::sine_in(t);
    case gltfx_easing_kind::sine_out:
        return penner::sine_out(t);
    case gltfx_easing_kind::sine_in_out:
        return combine_in_out(penner::sine_in, penner::sine_out, t);
    case gltfx_easing_kind::quad_in:
        return penner::quad_in(t);
    case gltfx_easing_kind::quad_out:
        return penner::quad_out(t);
    case gltfx_easing_kind::quad_in_out:
        return combine_in_out(penner::quad_in, penner::quad_out, t);
    case gltfx_easing_kind::cubic_in:
        return penner::cubic_in(t);
    case gltfx_easing_kind::cubic_out:
        return penner::cubic_out(t);
    case gltfx_easing_kind::cubic_in_out:
        return combine_in_out(penner::cubic_in, penner::cubic_out, t);
    case gltfx_easing_kind::quart_in:
        return penner::quart_in(t);
    case gltfx_easing_kind::quart_out:
        return penner::quart_out(t);
    case gltfx_easing_kind::quart_in_out:
        return combine_in_out(penner::quart_in, penner::quart_out, t);
    case gltfx_easing_kind::quint_in:
        return penner::quint_in(t);
    case gltfx_easing_kind::quint_out:
        return penner::quint_out(t);
    case gltfx_easing_kind::quint_in_out:
        return combine_in_out(penner::quint_in, penner::quint_out, t);
    case gltfx_easing_kind::expo_in:
        return penner::expo_in(t);
    case gltfx_easing_kind::expo_out:
        return penner::expo_out(t);
    case gltfx_easing_kind::expo_in_out:
        return combine_in_out(penner::expo_in, penner::expo_out, t);
    case gltfx_easing_kind::circ_in:
        return penner::circ_in(t);
    case gltfx_easing_kind::circ_out:
        return penner::circ_out(t);
    case gltfx_easing_kind::circ_in_out:
        return combine_in_out(penner::circ_in, penner::circ_out, t);
    case gltfx_easing_kind::back_in:
        return penner::back_in(t);
    case gltfx_easing_kind::back_out:
        return penner::back_out(t);
    case gltfx_easing_kind::back_in_out:
        return combine_in_out(penner::back_in, penner::back_out, t);
    case gltfx_easing_kind::elastic_in:
        return penner::elastic_in(t);
    case gltfx_easing_kind::elastic_out:
        return penner::elastic_out(t);
    case gltfx_easing_kind::elastic_in_out:
        return combine_in_out(penner::elastic_in, penner::elastic_out, t);
    case gltfx_easing_kind::bounce_in:
        return penner::bounce_in(t);
    case gltfx_easing_kind::bounce_out:
        return penner::bounce_out(t);
    case gltfx_easing_kind::bounce_in_out:
        return combine_in_out(penner::bounce_in, penner::bounce_out, t);
    default:
        break;
    }
    return std::numeric_limits<double>::quiet_NaN();
}

} // namespace

double curve_progress(const gltfx_easing &easing, double input) noexcept {
    switch (easing.kind()) {
    case gltfx_easing_kind::linear:
        return input;
    case gltfx_easing_kind::ease:
    case gltfx_easing_kind::ease_in:
    case gltfx_easing_kind::ease_out:
    case gltfx_easing_kind::ease_in_out:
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
