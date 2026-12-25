// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// manual_loop.cpp - the advanced path of the loop (APP-EXAMPLES, part 1): no port, no callbacks.
// The program opens the display, window, context, renderer and loop itself, then drives the loop
// with step() and present() in its own while. Use it when your engine owns the loop; a game that
// only wants the frames should use gltfx_run_app or gltfx_loop::run instead.
//
// THE SCENE: a grey background (0.2 linear), a red square at x 100..299, y 100..299, and a blue
// square at x 340..539, y 180..379. It is drawn only on a tick whose frame is shown
// (tick.should_render), and presented right after. The probes are in
// tests/fixtures/manual_loop_probes.txt.
//
// USAGE: manual_loop [--frames N]   Escape ends the run. Without --frames it runs until Escape.
// EXIT: 0 done; 1 a step of the framework failed; 2 bad usage.
// The line at the end: "manual_loop: presents=N frames_drawn=N".

#include <cstdint>
#include <cstdio>
#include <optional>
#include <string_view>

#include <glintfx/core/err.hpp>
#include <glintfx/core/rect.hpp>
#include <glintfx/draw2d/frame_2d_desc.hpp>
#include <glintfx/draw2d/renderer_2d.hpp>
#include <glintfx/draw2d/renderer_2d_desc.hpp>
#include <glintfx/platform/gl/context.hpp>
#include <glintfx/platform/input/input.hpp>
#include <glintfx/platform/input/physical_key.hpp>
#include <glintfx/platform/loop/loop.hpp>
#include <glintfx/platform/window/display.hpp>
#include <glintfx/platform/window/window.hpp>

#include "../common/example_harness.hpp"

namespace {

using glintfx_examples::frame_tally;

constexpr std::string_view k_example = "manual_loop";

constexpr glintfx::gltfx_window_desc k_window_desc{
    .title = "GlintFx example: manual loop",
    .application_id = "org.glintfx.examples.manual_loop",
    .logical_size = {.width = 640, .height = 480},
};

constexpr glintfx::gltfx_rgba k_background{.red = 0.2F, .green = 0.2F, .blue = 0.2F, .alpha = 1.0F};

void draw_scene(glintfx::gltfx_renderer_2d &renderer) {
    renderer.begin_frame(glintfx::gltfx_frame_2d_desc{.clear_color = k_background});
    renderer.fill_rect({{100.0, 100.0}, {200.0, 200.0}}, {1.0F, 0.0F, 0.0F, 1.0F}, {0});
    renderer.fill_rect({{340.0, 180.0}, {200.0, 200.0}}, {0.0F, 0.0F, 1.0F, 1.0F}, {0});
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
    const glintfx::gltfx_input &input = window.value().input();
    frame_tally tally{.example = k_example, .frames_to_draw = frames_to_draw};
    std::uint64_t presents = 0;
    while (!tally.all_frames_drawn()) {
        auto tick = loop.value().step();
        if (tick.has_error()) {
            return glintfx_examples::fail(k_example, "step", tick.err());
        }
        tally.announce_first_frame(tick.value());
        if (input.key_presses_this_step(glintfx::gltfx_physical_key::escape_key) > 0) {
            break;
        }
        // The hand-written loop answers the close request too: the framework's own loop does
        // (src/platform/loop/loop_engine.hpp), and this one must not run on a window the system
        // asked to close (Windows CI: the fixture was terminated 10 s after WM_CLOSE).
        if (window.value().close_requested()) {
            break;
        }
        if (!tick.value().should_render) {
            continue;
        }
        ++tally.frames_drawn;
        draw_scene(renderer.value());
        tally.count_frame(renderer.value().finish_frame());
        const auto presented = loop.value().present();
        if (presented.has_error()) {
            return glintfx_examples::fail(k_example, "present", presented.err());
        }
        ++presents;
    }
    (void)std::printf("%.*s: presents=%llu frames_drawn=%llu\n", static_cast<int>(k_example.size()),
                      k_example.data(), static_cast<unsigned long long>(presents),
                      static_cast<unsigned long long>(tally.frames_drawn));
    (void)std::fflush(stdout);
    return tally.pieces_lost > 0 || tally.frame_failed ? glintfx_examples::k_exit_failed
                                                       : glintfx_examples::k_exit_ok;
}

} // namespace

int main(int argc, char **argv) {
    const glintfx_examples::command_line args = glintfx_examples::read_command_line(argc, argv);
    if (!args.valid) {
        return glintfx_examples::print_usage(k_example);
    }
    return run_example(args.frames_to_draw);
}
