// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/polygon_cross_point.hpp"

namespace glintfx::draw2d {

namespace {

double cross_xy(double ux, double uy, double vx, double vy) noexcept { return ux * vy - uy * vx; }

// The parameter t along a-b of the crossing with c-d, clamped to [0, 1]; a zero denominator gives
// 0.
double clamped_parameter(glintfx::gltfx_vec2_world a, glintfx::gltfx_vec2_world b,
                         glintfx::gltfx_vec2_world c, glintfx::gltfx_vec2_world d) noexcept {
    const double ux = b.x - a.x;
    const double uy = b.y - a.y;
    const double vx = d.x - c.x;
    const double vy = d.y - c.y;
    const double den = cross_xy(ux, uy, vx, vy);
    if (den == 0.0) {
        return 0.0;
    }
    const double t = cross_xy(c.x - a.x, c.y - a.y, vx, vy) / den;
    if (t < 0.0) {
        return 0.0;
    }
    return t > 1.0 ? 1.0 : t;
}

} // namespace

glintfx::gltfx_vec2_world crossing_point_single(glintfx::gltfx_vec2_world a,
                                                glintfx::gltfx_vec2_world b,
                                                glintfx::gltfx_vec2_world c,
                                                glintfx::gltfx_vec2_world d) noexcept {
    const double t = clamped_parameter(a, b, c, d);
    const double x = a.x + t * (b.x - a.x);
    const double y = a.y + t * (b.y - a.y);
    return glintfx::gltfx_vec2_world{static_cast<double>(static_cast<float>(x)),
                                     static_cast<double>(static_cast<float>(y))};
}

} // namespace glintfx::draw2d
