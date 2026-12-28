// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "core/easing_steps.hpp"

#include <cmath>

// core/easing_steps.cpp - ANIM-EASING: the CSS Level 1 step algorithm, read 05/12/2026 from
// https://raw.githubusercontent.com/w3c/csswg-drafts/main/css-easing-1/Overview.bs. Steps, in
// order: floor(input * n); plus one for jump-start and jump-both; zero when input >= 0 and the step
// is negative; the number of jumps J; a step above J is J when input <= 1 (the text, literally);
// the output is step / J.
namespace glintfx {
namespace {

// J: the number of jumps, which is the denominator of the output.
double jump_count(gltfx_easing_jump jump, double steps) noexcept {
    switch (jump) {
    case gltfx_easing_jump::jump_none:
        return steps - 1.0;
    case gltfx_easing_jump::jump_both:
        return steps + 1.0;
    case gltfx_easing_jump::jump_start:
    case gltfx_easing_jump::jump_end:
        return steps;
    }
    return steps;
}

// The step before the clamp to J (CSS steps 1 to 4).
double current_step(gltfx_easing_jump jump, double steps, double input) noexcept {
    double step = std::floor(input * steps);
    if (jump == gltfx_easing_jump::jump_start || jump == gltfx_easing_jump::jump_both) {
        step += 1.0;
    }
    if (input >= 0.0 && step < 0.0) {
        step = 0.0;
    }
    return step;
}

} // namespace

double steps_progress(const gltfx_easing &easing, double input) noexcept {
    const double steps = static_cast<double>(easing.steps());
    const double jumps = jump_count(easing.jump(), steps);
    double step = current_step(easing.jump(), steps, input);
    if (input <= 1.0 && step > jumps) {
        step = jumps;
    }
    return step / jumps;
}

} // namespace glintfx
