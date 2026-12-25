// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// walk.cpp - the walk example: a square the keys move. The lesson is walker.hpp; this file opens
// the
// window and runs the framework's loop, as first_window does.
//
// THE SCENE: a green square of 32 by 32 pixels, its centre at walker.x, walker.y, on the
// background.
// It starts at the centre of the 640x480 window and stays there until a key moves it. The capture
// has
// no keys, so its probes are fixed (tests/fixtures/walk_probes.txt).
//
// USAGE: walk [--frames N]   Escape ends the run. Without --frames it runs until the system asks to
// close the window. EXIT: 0 done; 1 a step of the framework failed; 2 bad usage.

#include <cstdint>
#include <optional>
#include <string_view>

#include <glintfx/core/err.hpp>
#include <glintfx/core/rect.hpp>
#include <glintfx/draw2d/frame_2d_desc.hpp>
#include <glintfx/draw2d/renderer_2d.hpp>
#include <glintfx/draw2d/renderer_2d_desc.hpp>
#include <glintfx/platform/gl/context.hpp>
#include <glintfx/platform/input/physical_key.hpp>
#include <glintfx/platform/loop/loop.hpp>
#include <glintfx/platform/loop/loop_bind.hpp>
#include <glintfx/platform/window/display.hpp>
#include <glintfx/platform/window/window.hpp>

#include "../common/example_harness.hpp"
#include "walker.hpp"

namespace {

using glintfx_examples::frame_tally;

constexpr std::string_view k_example = "walk";

constexpr glintfx::gltfx_window_desc k_window_desc{
    .title = "GlintFx example: walk",
    .application_id = "org.glintfx.examples.walk",
    .logical_size = {.width = 640, .height = 480},
};

constexpr glintfx::gltfx_rgba k_background{.red = 0.2F, .green = 0.2F, .blue = 0.2F, .alpha = 1.0F};

// The square's half side: the square is drawn from its centre.
constexpr double k_half_side = 16.0;

// ---- The lesson is in walker.hpp; here the scene is drawn and the loop is run ----

void draw_scene(glintfx::gltfx_renderer_2d &renderer, const walk_example::walker &walker) {
    renderer.begin_frame(glintfx::gltfx_frame_2d_desc{.clear_color = k_background});
    const glintfx::gltfx_rect_world square{{walker.x - k_half_side, walker.y - k_half_side},
                                           {2.0 * k_half_side, 2.0 * k_half_side}};
    renderer.fill_rect(square, {0.0F, 1.0F, 0.0F, 1.0F}, {0});
}

// Everything one run of the loop needs, and the two callbacks the loop calls on it.
struct example_state {
    glintfx::gltfx_renderer_2d &renderer;
    const glintfx::gltfx_input &window_input;
    frame_tally tally;
    walk_example::walker walker;
    bool on_frame(const glintfx::gltfx_frame_tick &tick) noexcept;
    void on_render(const glintfx::gltfx_frame_tick & /*tick*/) noexcept;
};

// Runs every tick: moves the square by the keys of the step, prints the ready line once, and ends
// the loop on Escape or after the last frame. The keys are read here, not in on_render, so a frame
// that is not drawn still counts its keys.
bool example_state::on_frame(const glintfx::gltfx_frame_tick &tick) noexcept {
    const glintfx::gltfx_input &input = window_input;
    walker.update(input, tick.elapsed);
    tally.announce_first_frame(tick);
    const bool escape_pressed =
        input.key_presses_this_step(glintfx::gltfx_physical_key::escape_key) > 0;
    return !escape_pressed && !tally.all_frames_drawn();
}

void example_state::on_render(const glintfx::gltfx_frame_tick & /*tick*/) noexcept {
    ++tally.frames_drawn;
    draw_scene(renderer, walker);
    tally.count_frame(renderer.finish_frame());
}

int run_example(std::optional<std::uint64_t> frames_to_draw) {
    auto display = glintfx::gltfx_display::open();
    if (display.has_error()) {
        return glintfx_examples::fail(k_example, "display", display.err());
    }
    auto window = glintfx::gltfx_window::open(display.value(), k_window_desc);
    if (window.has_error()) {
        return glintfx_examples::fail(k_example, "window", window.err());
    }
    auto context =
        glintfx::gltfx_gl_context::open(window.value(), glintfx::gltfx_gl_context_desc{});
    if (context.has_error()) {
        return glintfx_examples::fail(k_example, "context", context.err());
    }
    auto renderer =
        glintfx::gltfx_renderer_2d::open(context.value(), glintfx::gltfx_renderer_2d_desc{});
    if (renderer.has_error()) {
        return glintfx_examples::fail(k_example, "renderer", renderer.err());
    }
    auto loop = glintfx::gltfx_loop::open(display.value(), window.value(), context.value());
    if (loop.has_error()) {
        return glintfx_examples::fail(k_example, "loop", loop.err());
    }
    example_state state{.renderer = renderer.value(),
                        .window_input = window.value().input(),
                        .tally = {.example = k_example, .frames_to_draw = frames_to_draw},
                        .walker = {}};
    const glintfx::gltfx_rslt<void> ran = loop.value().run(
        glintfx::gltfx_bind_loop_callbacks<&example_state::on_frame, &example_state::on_render>(
            state));
    if (ran.has_error()) {
        return glintfx_examples::fail(k_example, "run", ran.err());
    }
    return state.tally.report();
}

} // namespace

int main(int argc, char **argv) {
    const glintfx_examples::command_line args = glintfx_examples::read_command_line(argc, argv);
    if (!args.valid) {
        return glintfx_examples::print_usage(k_example);
    }
    return run_example(args.frames_to_draw);
}
