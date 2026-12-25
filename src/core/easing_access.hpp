// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstdint>

#include <glintfx/core/easing.hpp>

// core/easing_access.hpp - ANIM-EASING. The only door to build a gltfx_easing and to read its
// private points, for the library's own files. Not under include/: internal, not frozen ABI.
// Every value built here is already valid: the callers check their parameters first
// (easing_validation.hpp).
namespace glintfx {

struct easing_access {
    [[nodiscard]] static gltfx_easing make_fixed(gltfx_easing_kind kind,
                                                 const std::array<double, 4> &points) noexcept {
        gltfx_easing value;
        value.kind_ = kind;
        value.points_ = points;
        return value;
    }

    [[nodiscard]] static gltfx_easing make_bezier(const std::array<double, 4> &points) noexcept {
        return make_fixed(gltfx_easing_kind::cubic_bezier, points);
    }

    [[nodiscard]] static gltfx_easing make_steps(std::uint32_t steps,
                                                 gltfx_easing_jump jump) noexcept {
        gltfx_easing value;
        value.kind_ = gltfx_easing_kind::steps;
        value.jump_ = jump;
        value.steps_ = steps;
        return value;
    }

    [[nodiscard]] static const std::array<double, 4> &points(const gltfx_easing &easing) noexcept {
        return easing.points_;
    }
};

} // namespace glintfx
