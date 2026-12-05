// SPDX-License-Identifier: AGPL-3.0-or-later
#include <glintfx/core/easing.hpp>

#include <cmath>
#include <limits>

#include "core/easing_dispatch.hpp"

// core/easing.cpp - ANIM-EASING: the public entry. It answers the two inputs that every curve
// shares before the curve is chosen: a finite input is required (NaN otherwise), and the two ends
// are exact for every curve except steps(). The ends are exact by definition here, not by the
// formulas: the Penner formulas themselves give 0.999 at 1 for expo-out and 0.00098 at 0 for
// expo-in in double precision (docs/auditoria-api-easing.md, section 0).
namespace glintfx {

double gltfx_easing_progress(const gltfx_easing &easing, double input) noexcept {
    if (!std::isfinite(input)) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    if (easing.kind() != gltfx_easing_kind::steps) {
        if (input == 0.0) {
            return 0.0;
        }
        if (input == 1.0) {
            return 1.0;
        }
    }
    return curve_progress(easing, input);
}

} // namespace glintfx
