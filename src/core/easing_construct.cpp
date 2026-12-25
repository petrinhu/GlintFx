// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <glintfx/core/easing.hpp>

#include "core/easing_access.hpp"
#include "core/easing_validation.hpp"

// core/easing_construct.cpp - ANIM-EASING: the two constructors that can refuse. They check first
// (easing_validation.cpp) and build only what passed (easing_access.hpp).
namespace glintfx {

gltfx_rslt<gltfx_easing> gltfx_easing_cubic_bezier(double x1, double y1, double x2,
                                                   double y2) noexcept {
    const gltfx_rslt<void> checked = validate_cubic_bezier(x1, y1, x2, y2);
    if (checked.has_error()) {
        return gltfx_rslt<gltfx_easing>::err(checked.err());
    }
    return gltfx_rslt<gltfx_easing>::ok(easing_access::make_bezier({x1, y1, x2, y2}));
}

gltfx_rslt<gltfx_easing> gltfx_easing_steps(std::uint32_t steps, gltfx_easing_jump jump) noexcept {
    const gltfx_rslt<void> checked = validate_steps(steps, jump);
    if (checked.has_error()) {
        return gltfx_rslt<gltfx_easing>::err(checked.err());
    }
    return gltfx_rslt<gltfx_easing>::ok(easing_access::make_steps(steps, jump));
}

} // namespace glintfx
