// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "core/easing_validation.hpp"

#include <cmath>
#include <string_view>

#include <glintfx/core/err_code.hpp>

// core/easing_validation.cpp - ANIM-EASING: one check per field, the refused field's name in
// rejected_value(), invalid_argument as the code.
namespace glintfx {
namespace {

using check_result = gltfx_rslt<void>;

check_result refused(std::string_view field) noexcept {
    return check_result::err(
        gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value(field));
}

check_result check_unit_x(double value, std::string_view field) noexcept {
    if (!(std::isfinite(value) && value >= 0.0 && value <= 1.0)) {
        return refused(field);
    }
    return check_result::ok();
}

check_result check_finite(double value, std::string_view field) noexcept {
    if (!std::isfinite(value)) {
        return refused(field);
    }
    return check_result::ok();
}

bool is_known_jump(gltfx_easing_jump jump) noexcept {
    switch (jump) {
    case gltfx_easing_jump::jump_start:
    case gltfx_easing_jump::jump_end:
    case gltfx_easing_jump::jump_none:
    case gltfx_easing_jump::jump_both:
        return true;
    }
    return false;
}

} // namespace

gltfx_rslt<void> validate_cubic_bezier(double x1, double y1, double x2, double y2) noexcept {
    check_result first = check_unit_x(x1, "x1");
    if (first.has_error()) {
        return first;
    }
    check_result second = check_finite(y1, "y1");
    if (second.has_error()) {
        return second;
    }
    check_result third = check_unit_x(x2, "x2");
    if (third.has_error()) {
        return third;
    }
    return check_finite(y2, "y2");
}

gltfx_rslt<void> validate_steps(std::uint32_t steps, gltfx_easing_jump jump) noexcept {
    if (!is_known_jump(jump)) {
        return refused("jump");
    }
    if (steps == 0) {
        return refused("steps");
    }
    if (jump == gltfx_easing_jump::jump_none && steps < 2) {
        return refused("steps");
    }
    return check_result::ok();
}

} // namespace glintfx
