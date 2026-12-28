// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// walker.hpp - the lesson of the walk example: a square that the keys move. The same code the
// common test of both systems (input_parity_test) exercises with a real key, so the lesson is
// what is tested. The unit test of update() is tests/walker_update_test.cpp.
#pragma once

#include <numbers>

#include <glintfx/core/time.hpp>
#include <glintfx/platform/input/input.hpp>
#include <glintfx/platform/input/physical_key.hpp>

namespace walk_example {

// The speed, in pixels per second. It is the same at every frame rate: a step counts real time.
inline constexpr double k_pixels_per_second = 120.0;

// A short tap counts: a key that is down now, or that was pressed in this step. A slow frame can
// see a quick tap only as a press, and a test with the key held would miss it.
inline bool wants(const glintfx::gltfx_input &input, glintfx::gltfx_physical_key key) noexcept {
    return input.key_is_down(key) || input.key_presses_this_step(key) > 0;
}

struct walker {
    double x = 320.0; // the centre of the square, in pixels of the buffer
    double y = 240.0;

    // The part that does not read the keyboard: four directions as flags, and real seconds. The two
    // directions at once are not faster than one: both axes are scaled by sqrt(2)/2.
    void advance(bool right, bool left, bool down, bool up, double seconds) noexcept {
        double dx = double(right) - double(left);
        double dy = double(down) - double(up);
        if (dx != 0.0 && dy != 0.0) {
            dx *= std::numbers::sqrt2 / 2.0;
            dy *= std::numbers::sqrt2 / 2.0;
        }
        x += dx * k_pixels_per_second * seconds;
        y += dy * k_pixels_per_second * seconds;
    }

    // Reads the keys of the step: D or right arrow, A or left arrow, S or down arrow, W or up
    // arrow.
    void update(const glintfx::gltfx_input &input, glintfx::gltfx_duration elapsed) noexcept {
        using enum glintfx::gltfx_physical_key;
        advance(wants(input, letter_d) || wants(input, arrow_right),
                wants(input, letter_a) || wants(input, arrow_left),
                wants(input, letter_s) || wants(input, arrow_down),
                wants(input, letter_w) || wants(input, arrow_up),
                glintfx::gltfx_duration_to_seconds(elapsed));
    }
};

} // namespace walk_example
