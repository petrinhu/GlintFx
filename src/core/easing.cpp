// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <glintfx/core/easing.hpp>

#include <cmath>
#include <limits>

#include "core/easing_dispatch.hpp"

// core/easing.cpp - ANIM-EASING: the public entry. It answers the inputs that every curve shares
// before the curve is chosen: a finite input is required (NaN otherwise), a kind this build does
// not know gives NaN too (R4: its number is not below gltfx_easing_kind_count()), and the two ends
// are exact for every curve except steps(). The ends are exact by definition here, not by the
// formulas: the Penner formulas themselves give 0.999 at 1 for expo-out and 0.00098 at 0 for
// expo-in in double precision (docs/reviews/auditoria-api-easing.md, section 0).
namespace glintfx {

double gltfx_easing_progress(const gltfx_easing &easing, double input) noexcept {
    if (!std::isfinite(input) ||
        static_cast<std::size_t>(easing.kind()) >= gltfx_easing_kind_count()) {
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

std::size_t gltfx_easing_kind_count() noexcept {
    // The last enumerator is the last curve. A curve appended to the enum must move this line to
    // the new last enumerator; easing_test.cpp counts every listed curve and fails until it does.
    return static_cast<std::size_t>(gltfx_easing_kind::bounce_in_out) + 1;
}

} // namespace glintfx
