// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// loading_screen.cpp - the loading screen example (APP-EXAMPLES, part 1): the one-call port. main()
// hands a game to gltfx_run_app() and the framework runs the loop. The game loads a part of its
// scene per frame that is shown, so the loading screen stays on the screen while the parts come in.
//
// THE LESSON: keep on_start short and load a part in each on_frame instead, drawing the progress in
// on_render. The window is not on the screen when on_start runs, so a load in on_start shows a
// blank window until it ends. The rule of the progress is in loading_progress.hpp, with its own
// test.
//
// THE SCENE: while loading, a black bar at x 120..519, y 220..259, filled with green by 50 px per
// part. When all eight parts are loaded, the bar is gone and eight pieces of 48 x 48 appear, each
// one a texture made from pixels of a formula (piece i holds the bits of i as its colour).
//
// USAGE: loading_screen [--frames N]   Escape ends the run. EXIT: 0 done; 1 a step of the framework
// failed; 2 bad usage. The lines the capture tools read: "loading_screen: first frame presented",
// then "loading_screen: scene ready" when the scene is drawn, and one callbacks line at the end.

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

#include <glintfx/app/app.hpp>
#include <glintfx/app/app_bind.hpp>
#include <glintfx/core/image_view.hpp>
#include <glintfx/core/rect.hpp>
#include <glintfx/draw2d/frame_2d_desc.hpp>
#include <glintfx/draw2d/renderer_2d.hpp>
#include <glintfx/draw2d/texture_2d.hpp>
#include <glintfx/draw2d/texture_2d_desc.hpp>
#include <glintfx/draw2d/texture_region.hpp>
#include <glintfx/platform/input/input_event.hpp>
#include <glintfx/platform/input/physical_key.hpp>

#include "../common/example_harness.hpp"
#include "loading_progress.hpp"

namespace {

using glintfx_examples::frame_tally;
using loading_example::loading_progress;

constexpr std::string_view k_example = "loading_screen";
constexpr std::uint32_t k_parts = 8;
constexpr std::uint32_t k_piece_side = 48;

constexpr glintfx::gltfx_app_desc k_app_desc{
    .window = {.title = "GlintFx example: loading_screen",
               .application_id = "org.glintfx.examples.loading_screen",
               .logical_size = {.width = 640, .height = 480}},
};

constexpr glintfx::gltfx_rgba k_background{.red = 0.2F, .green = 0.2F, .blue = 0.2F, .alpha = 1.0F};
constexpr glintfx::gltfx_rect_world k_track{{120.0, 220.0}, {400.0, 40.0}};

// The piece i: R = FF if i & 4, G = FF if i & 2, B = FF if i & 1, alpha FF. Pixels are rgba8, sRGB,
// straight alpha, one row after another.
std::vector<std::byte> piece_pixels(std::uint32_t index) {
    std::vector<std::byte> pixels(static_cast<std::size_t>(k_piece_side) * k_piece_side * 4);
    const std::byte red = (index & 4U) != 0 ? std::byte{0xFF} : std::byte{0x00};
    const std::byte green = (index & 2U) != 0 ? std::byte{0xFF} : std::byte{0x00};
    const std::byte blue = (index & 1U) != 0 ? std::byte{0xFF} : std::byte{0x00};
    for (std::size_t texel = 0; texel < pixels.size(); texel += 4) {
        pixels[texel] = red;
        pixels[texel + 1] = green;
        pixels[texel + 2] = blue;
        pixels[texel + 3] = std::byte{0xFF};
    }
    return pixels;
}

// The game: its state, and the five callbacks the framework calls on it (bound by name).
class loading_game {
  public:
    // The frame count to stop at, or nothing for "until the window is closed".
    explicit loading_game(std::optional<std::uint64_t> frames_to_draw) noexcept
        : m_tally{.example = k_example, .frames_to_draw = frames_to_draw} {}

    // Short on purpose: nothing is loaded here.
    glintfx::gltfx_rslt<void> on_start(glintfx::gltfx_app & /*app*/) noexcept {
        ++m_start_calls;
        return glintfx::gltfx_rslt<void>::ok();
    }

    // One part per shown tick. The tick that shows the frame k loads the part k, before on_render
    // draws it, so the frame k shows k parts.
    void on_frame(glintfx::gltfx_app &app, const glintfx::gltfx_frame_tick &tick) noexcept {
        m_tally.announce_first_frame(tick);
        m_tally.announce_scene_ready(tick);
        const std::uint32_t before = m_progress.parts_loaded;
        m_progress.advance(tick.should_render);
        if (m_progress.parts_loaded == before) {
            return;
        }
        const auto view_pixels = piece_pixels(before);
        const glintfx::gltfx_image_view view{
            .pixels = std::span<const std::byte>(view_pixels),
            .width = k_piece_side,
            .height = k_piece_side,
            .bytes_per_row = static_cast<std::size_t>(k_piece_side) * 4,
            .pixel_format = glintfx::gltfx_pixel_format::rgba8_srgb_straight,
        };
        auto made =
            app.renderer().create_texture(view, {.filter = glintfx::gltfx_texture_filter::nearest});
        if (made.has_error()) {
            app.fail(made.err());
            return;
        }
        m_pieces.push_back(std::move(made.value()));
    }

    void on_render(glintfx::gltfx_app &app, const glintfx::gltfx_frame_tick & /*tick*/) noexcept {
        ++m_render_calls;
        glintfx::gltfx_renderer_2d &renderer = app.renderer();
        renderer.begin_frame(glintfx::gltfx_frame_2d_desc{.clear_color = k_background});
        if (!m_progress.done()) {
            renderer.fill_rect(k_track, {0.0F, 0.0F, 0.0F, 1.0F}, {0});
            const glintfx::gltfx_rect_world filled{
                {120.0, 220.0},
                {static_cast<double>(loading_example::filled_width_px(m_progress)), 40.0}};
            if (m_progress.parts_loaded > 0) {
                renderer.fill_rect(filled, {0.0F, 1.0F, 0.0F, 1.0F}, {0});
            }
        } else {
            for (std::uint32_t index = 0; index < m_pieces.size(); ++index) {
                const glintfx::gltfx_rect_world place{{40.0 + 72.0 * index, 360.0}, {48.0, 48.0}};
                renderer.draw_texture(m_pieces[index], {.region = {.source = whole_piece()}},
                                      place);
            }
            m_tally.scene_drawn = true;
        }
        m_tally.count_frame(renderer.finish_frame());
        ++m_tally.frames_drawn;
        if (m_tally.all_frames_drawn()) {
            app.quit(0);
        }
    }

    // Escape ends the run, and the line at the end says so.
    void on_event(glintfx::gltfx_app &app, const glintfx::gltfx_input_event &event) noexcept {
        if (event.kind == glintfx::gltfx_input_event_kind::key_pressed &&
            event.physical_key == glintfx::gltfx_physical_key::escape_key) {
            m_quit_by_escape = true;
            app.quit(0);
        }
    }

    void on_stop(glintfx::gltfx_app & /*app*/) noexcept {
        ++m_stop_calls;
        // The textures must die while the renderer that owns them is still open: on_stop runs
        // before the run closes the renderer, and this object outlives the run (ASan, Windows CI:
        // heap-use-after-free in the texture release, from main's destruction of the game).
        m_pieces.clear();
        (void)std::printf("%.*s: callbacks on_start=%u", static_cast<int>(k_example.size()),
                          k_example.data(), m_start_calls);
        if (m_tally.frames_to_draw.has_value()) {
            (void)std::printf(" on_render=%u", m_render_calls);
        }
        (void)std::printf(" on_stop=%u parts_loaded=%u", m_stop_calls, m_progress.parts_loaded);
        if (m_quit_by_escape) {
            (void)std::printf(" quit_by=escape");
        }
        (void)std::printf("\n");
        (void)std::fflush(stdout);
    }

    [[nodiscard]] const frame_tally &tally() const noexcept { return m_tally; }

  private:
    static glintfx::gltfx_rect_texel whole_piece() noexcept {
        return {{0.0, 0.0}, {static_cast<double>(k_piece_side), static_cast<double>(k_piece_side)}};
    }

    frame_tally m_tally;
    loading_progress m_progress{k_parts};
    std::vector<glintfx::gltfx_texture_2d> m_pieces;
    std::uint32_t m_start_calls = 0;
    std::uint32_t m_render_calls = 0;
    std::uint32_t m_stop_calls = 0;
    bool m_quit_by_escape = false;
};

} // namespace

int main(int argc, char **argv) {
    const glintfx_examples::command_line args = glintfx_examples::read_command_line(argc, argv);
    if (!args.valid) {
        return glintfx_examples::print_usage(k_example);
    }
    loading_game game(args.frames_to_draw);
    const glintfx::gltfx_rslt<int> ran =
        glintfx::gltfx_run_app(k_app_desc, glintfx::gltfx_bind_app_callbacks(game));
    if (ran.has_error()) {
        return glintfx_examples::fail(k_example, "run", ran.err());
    }
    if (game.tally().pieces_lost > 0 || game.tally().frame_failed) {
        return glintfx_examples::k_exit_failed;
    }
    return ran.value();
}
