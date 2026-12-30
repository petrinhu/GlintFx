// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <glintfx/app/app.hpp>
#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/core/image_view.hpp>
#include <glintfx/core/log/event.hpp>
#include <glintfx/core/log/severity.hpp>
#include <glintfx/core/log/sink.hpp>
#include <glintfx/draw2d/frame_2d_desc.hpp>
#include <glintfx/draw2d/renderer_2d.hpp>
#include <glintfx/draw2d/texture_2d.hpp>
#include <glintfx/draw2d/texture_2d_desc.hpp>
#include <glintfx/platform/gl/context.hpp>
#include <glintfx/platform/window/window.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// app_window_test.cpp - APP-RUN 2b, criteria 4b and 4c of os-app-run-2.md, with the REAL pieces.
// Runs only inside the Wayland container (GL-09): the window is never opened on the live session.
// The test is registered behind the container label, next to the other window tests; this file
// does not compile until gltfx_run_app and the app/ header exist (declared red, GL-20).
//
// 4b: the accessors app.window(), app.context() and app.renderer() give back the same pieces
// the run opened, open and stable for the whole callback sequence.
// 4c: the pixel read from the back buffer inside on_render is the background colour when the game
// draws nothing, or when it begins the frame with no clear colour; it is the game's colour when it
// clears with one. The read happens before present(), so it is the frame glintfx is about to show.

namespace {

using glintfx::gltfx_app;
using glintfx::gltfx_app_callbacks;
using glintfx::gltfx_app_desc;
using glintfx::gltfx_frame_2d_desc;
using glintfx::gltfx_frame_tick;
using glintfx::gltfx_rgba;
using glintfx::gltfx_rslt;
using glintfx::gltfx_run_app;
using glintfx::gltfx_window_size;

constexpr std::uint32_t k_size = 64;
constexpr int k_center = 32;

// The two GL calls this test needs, resolved through the context's own loader (proc_address).
using gl_read_pixels_fn = void (*)(int, int, int, int, unsigned int, unsigned int, void *);
using gl_finish_fn = void (*)();
constexpr unsigned int k_gl_rgba = 0x1908;
constexpr unsigned int k_gl_unsigned_byte = 0x1401;

// What one run saw. Filled by the callbacks, read by the case after the run returns.
struct probe {
    enum class mode : std::uint8_t { draw_nothing, clear_nullopt, clear_red, two_steps };
    mode how = mode::draw_nothing;
    glintfx::gltfx_window *window_at_start = nullptr;
    glintfx::gltfx_gl_context *context_at_start = nullptr;
    glintfx::gltfx_renderer_2d *renderer_at_start = nullptr;
    bool pieces_stable = true;
    bool pieces_open = false;
    unsigned char pixel[4] = {0, 0, 0, 0};
    bool pixel_read = false;
    int renders = 0;
};

void read_center(gltfx_app &app, probe &out) noexcept {
    auto read = reinterpret_cast<gl_read_pixels_fn>(app.context().proc_address("glReadPixels"));
    auto finish = reinterpret_cast<gl_finish_fn>(app.context().proc_address("glFinish"));
    if (read == nullptr || finish == nullptr) {
        return;
    }
    finish();
    // Rows are bottom-up in GL; the centre row is the same either way for a 64-pixel window.
    read(k_center, static_cast<int>(k_size) - 1 - k_center, 1, 1, k_gl_rgba, k_gl_unsigned_byte,
         out.pixel);
    out.pixel_read = true;
}

gltfx_rslt<void> on_start(void *context, gltfx_app &app) noexcept {
    auto &p = *static_cast<probe *>(context);
    p.window_at_start = &app.window();
    p.context_at_start = &app.context();
    p.renderer_at_start = &app.renderer();
    return gltfx_rslt<void>::ok();
}

void on_frame(void *context, gltfx_app &app, const gltfx_frame_tick &) noexcept {
    auto &p = *static_cast<probe *>(context);
    p.pieces_stable = p.pieces_stable && &app.window() == p.window_at_start &&
                      &app.context() == p.context_at_start &&
                      &app.renderer() == p.renderer_at_start;
    p.pieces_open = app.window().is_open() && app.context().is_open() && app.renderer().is_open();
}

// Two steps of one run (criterion 4c, case 4, D-CTO-1612-02). Step 1 draws red, finishes the frame
// and reads it back before the present; step 2 draws nothing and is the empty frame. Step 3 only
// ends the run when step 2 was presented: a refusal of step 2 ends the run first, at step 2.
void on_render_two_steps(probe &p, gltfx_app &app) noexcept {
    ++p.renders;
    if (p.renders == 1) {
        app.renderer().begin_frame(
            gltfx_frame_2d_desc{.clear_color = gltfx_rgba{1.0F, 0.0F, 0.0F, 1.0F}});
        static_cast<void>(app.renderer().finish_frame());
        read_center(app, p);
        return;
    }
    if (p.renders >= 3) {
        app.quit(0);
    }
}

void on_render(void *context, gltfx_app &app, const gltfx_frame_tick &) noexcept {
    auto &p = *static_cast<probe *>(context);
    if (p.how == probe::mode::two_steps) {
        on_render_two_steps(p, app);
        return;
    }
    switch (p.how) {
    case probe::mode::draw_nothing:
        break;
    case probe::mode::clear_nullopt:
        app.renderer().begin_frame(gltfx_frame_2d_desc{.clear_color = std::nullopt});
        break;
    case probe::mode::clear_red:
        app.renderer().begin_frame(
            gltfx_frame_2d_desc{.clear_color = gltfx_rgba{1.0F, 0.0F, 0.0F, 1.0F}});
        break;
    case probe::mode::two_steps:
        break;
    }
    read_center(app, p);
    app.quit(0);
}

// Runs the application once with the given game behaviour and default window (64x64).
void run_once(probe &p) {
    gltfx_app_desc desc{};
    desc.window.title = "app_window_test";
    desc.window.application_id = "glintfx.app_window_test";
    desc.window.logical_size = gltfx_window_size{.width = k_size, .height = k_size};
    gltfx_app_callbacks callbacks{};
    callbacks.context = &p;
    callbacks.on_start = &on_start;
    callbacks.on_frame = &on_frame;
    callbacks.on_render = &on_render;
    (void)gltfx_run_app(desc, callbacks);
}

// The background colour the descriptor carries by default: 0.2 linear on each channel, opaque.
// The written rule: the colour is linear light (include/glintfx/draw2d/frame_2d_desc.hpp:21-23),
// and with srgb_framebuffer off, which is the default of the context, it is encoded to sRGB before
// it reaches the surface (include/glintfx/draw2d/renderer_2d.hpp:91-95), by the IEC 61966-2-1
// formula. The expected byte is computed here from that formula, never read from the program.
double srgb_encode_channel(double linear) {
    return linear <= 0.0031308 ? 12.92 * linear : 1.055 * std::pow(linear, 1.0 / 2.4) - 0.055;
}

unsigned char expected_background_byte() {
    return static_cast<unsigned char>(std::lround(srgb_encode_channel(0.2) * 255.0));
}

// The read is allowed one step of rounding either way around the expected byte.
bool near_gray_background(const unsigned char (&pixel)[4]) {
    const unsigned char want = expected_background_byte();
    // Diagnostic only (APP-RUN 2b, criterion 4c): the byte the read gave, before any judgement.
    (void)std::fprintf(stderr, "app_window_test pixel read: r=%u g=%u b=%u a=%u\n", pixel[0],
                       pixel[1], pixel[2], pixel[3]);
    const auto near = [](unsigned char got, unsigned char want) {
        return got + 1U >= want && got <= want + 1U;
    };
    return near(pixel[0], want) && near(pixel[1], want) && near(pixel[2], want) && pixel[3] == 255;
}

bool is_pure_red(const unsigned char (&pixel)[4]) {
    return pixel[0] == 255 && pixel[1] == 0 && pixel[2] == 0 && pixel[3] == 255;
}

// The expectation of the apparatus for an empty frame: "presented", "refused", or absent. The
// preparation of each system declares it (GLINTFX_EMPTY_FRAME_EXPECT, see
// tests/parity/present_empty_frame_parity_test.cpp); outside CI an absent one passes both answers,
// inside CI (GITHUB_ACTIONS defined) an absent one reproves the case.
enum class expected_empty : std::uint8_t { none, presented, refused, malformed };

expected_empty empty_frame_expectation() {
    const char *declared = std::getenv("GLINTFX_EMPTY_FRAME_EXPECT");
    const char *in_ci = std::getenv("GITHUB_ACTIONS");
    if (declared == nullptr || declared[0] == '\0') {
        const bool is_ci = in_ci != nullptr && in_ci[0] != '\0';
        return is_ci ? expected_empty::malformed : expected_empty::none;
    }
    const std::string_view text{declared};
    if (text == "presented") {
        return expected_empty::presented;
    }
    if (text == "refused") {
        return expected_empty::refused;
    }
    return expected_empty::malformed;
}

} // namespace

// Criterion 4b: the three accessors return the pieces the run opened, and they stay the same ones.
GLINTFX_TEST(app_window_accessors_are_the_pieces_the_run_opened) {
    probe p;
    run_once(p);
    GLINTFX_CHECK(p.window_at_start != nullptr);
    GLINTFX_CHECK(p.context_at_start != nullptr);
    GLINTFX_CHECK(p.renderer_at_start != nullptr);
    GLINTFX_CHECK(p.pieces_stable);
    GLINTFX_CHECK(p.pieces_open);
}

// Criterion 4c, case 1: a game that draws nothing shows the background colour.
GLINTFX_TEST(app_background_shows_when_game_draws_nothing) {
    probe p;
    p.how = probe::mode::draw_nothing;
    run_once(p);
    GLINTFX_CHECK(p.pixel_read);
    GLINTFX_CHECK(near_gray_background(p.pixel));
}

// Criterion 4c, case 2: begin_frame with no clear colour draws over the background.
GLINTFX_TEST(app_background_shows_after_begin_frame_without_clear_color) {
    probe p;
    p.how = probe::mode::clear_nullopt;
    run_once(p);
    GLINTFX_CHECK(p.pixel_read);
    GLINTFX_CHECK(near_gray_background(p.pixel));
}

// Criterion 4c, case 3: begin_frame with a clear colour shows the game's colour, not the
// background.
GLINTFX_TEST(app_background_is_replaced_by_game_clear_color) {
    probe p;
    p.how = probe::mode::clear_red;
    run_once(p);
    GLINTFX_CHECK(p.pixel_read);
    GLINTFX_CHECK(is_pure_red(p.pixel));
}

// Criterion 4c, case 5 (paint_background off, the read side): app.hpp promises that with the field
// false "no background is painted". The background colour is the same grey as the painted case, and
// on_render draws nothing (mode draw_nothing), so the only difference from that case is the field:
// the pixel read must NOT be the grey byte. Only the field can explain the result.
GLINTFX_TEST(app_background_not_painted_does_not_show_the_background_colour) {
    probe p;
    p.how = probe::mode::draw_nothing;
    gltfx_app_desc desc{};
    desc.window.title = "app_window_test";
    desc.window.application_id = "glintfx.app_window_test";
    desc.window.logical_size = gltfx_window_size{.width = k_size, .height = k_size};
    desc.paint_background = false;
    desc.background_color = gltfx_rgba{0.2F, 0.2F, 0.2F, 1.0F}; // the same grey as the painted case
    gltfx_app_callbacks callbacks{};
    callbacks.context = &p;
    callbacks.on_frame = &on_frame;
    callbacks.on_render = &on_render;
    (void)gltfx_run_app(desc, callbacks);
    GLINTFX_CHECK(p.pixel_read);
    GLINTFX_CHECK(!near_gray_background(p.pixel));
}

// Log capture for case 4: the names of the events of the run, read after the run ends.
// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
static void capture_names(void *context, const glintfx::gltfx_log_event &event) noexcept {
    static_cast<std::vector<std::string> *>(context)->emplace_back(std::string(event.name()));
}

// Criterion 4c, case 4 (paint_background off), in two steps of one run (D-CTO-1612-02). Step 1
// draws and presents, and the log proves it was not skipped. Step 2 is the empty frame: the
// apparatus's expectation decides it, refused as platform_failure with a token, or presented as ok.
// Any other outcome reproves.
GLINTFX_TEST(app_empty_frame_after_a_presented_frame_follows_the_expectation) {
    probe p;
    p.how = probe::mode::two_steps;
    gltfx_app_desc desc{};
    desc.window.title = "app_window_test";
    desc.window.application_id = "glintfx.app_window_test";
    desc.window.logical_size = gltfx_window_size{.width = k_size, .height = k_size};
    desc.paint_background = false;
    gltfx_app_callbacks callbacks{};
    callbacks.context = &p;
    callbacks.on_frame = &on_frame;
    callbacks.on_render = &on_render;
    std::vector<std::string> names;
    const glintfx::gltfx_log_sink previous = glintfx::gltfx_log_set_sink(glintfx::gltfx_log_sink{
        .function = &capture_names,
        .context = &names,
        .minimum = glintfx::gltfx_log_severity::debug,
    });
    const glintfx::gltfx_rslt<int> ran = gltfx_run_app(desc, callbacks);
    glintfx::gltfx_log_set_sink(previous);
    const int skipped = static_cast<int>(
        std::count(names.begin(), names.end(), std::string("app_present_skipped")));
    const expected_empty expected = empty_frame_expectation();
    GLINTFX_CHECK(expected != expected_empty::malformed);
    // Step 1 drew the red and it was read back before its present.
    GLINTFX_CHECK(p.pixel_read);
    GLINTFX_CHECK(p.pixel[0] > 200 && p.pixel[1] < 50);
    // Step 2 was reached, so step 1 was not an error; and no step was skipped.
    GLINTFX_CHECK(p.renders >= 2);
    GLINTFX_CHECK_EQ(skipped, 0);
    if (expected == expected_empty::refused) {
        GLINTFX_CHECK(!ran.has_value());
        GLINTFX_CHECK(!ran.has_value() &&
                      ran.err().code() == glintfx::gltfx_err_code::platform_failure);
        GLINTFX_CHECK(!ran.has_value() && !ran.err().rejected_value().empty());
        GLINTFX_CHECK(!ran.has_value() &&
                      ran.err().rejected_value() != std::string_view("show_window"));
        GLINTFX_CHECK_EQ(p.renders, 2);
    } else if (expected == expected_empty::presented) {
        GLINTFX_CHECK(ran.has_value());
        GLINTFX_CHECK_EQ(p.renders, 3);
    } else {
        // No apparatus declared (a local run outside CI): either outcome, but only a refusal with a
        // token.
        GLINTFX_CHECK(ran.has_value() ||
                      (ran.err().code() == glintfx::gltfx_err_code::platform_failure &&
                       !ran.err().rejected_value().empty()));
    }
}

// Observation, not a criterion (D-CTO-1612-02): one frame, the run's first, with paint_background
// off. The system may present it or refuse it, and the two cannot be told apart from the run's
// result alone. Only ok or a platform_failure is acceptable, and the outcome is printed.
GLINTFX_TEST(app_single_empty_frame_is_observed_not_judged) {
    probe p;
    p.how = probe::mode::draw_nothing;
    gltfx_app_desc desc{};
    desc.window.title = "app_window_test";
    desc.window.application_id = "glintfx.app_window_test";
    desc.window.logical_size = gltfx_window_size{.width = k_size, .height = k_size};
    desc.paint_background = false;
    gltfx_app_callbacks callbacks{};
    callbacks.context = &p;
    callbacks.on_frame = &on_frame;
    callbacks.on_render = &on_render;
    const glintfx::gltfx_rslt<int> ran = gltfx_run_app(desc, callbacks);
    std::printf("MEASURED app_window_test.single_empty_frame=%s\n",
                ran.has_value() ? "ok" : "platform_failure");
    GLINTFX_CHECK(ran.has_value() || ran.err().code() == glintfx::gltfx_err_code::platform_failure);
}

namespace {

using gl_get_error_fn = unsigned int (*)();
constexpr unsigned int k_gl_no_error = 0;

// The game of criterion 4: it makes a texture in on_start and, at destroy_context, drops it while
// the renderer and the context are still open. The probe reads both facts there.
struct owned_probe {
    std::optional<glintfx::gltfx_texture_2d> texture;
    glintfx::gltfx_renderer_2d *renderer = nullptr;
    glintfx::gltfx_gl_context *context = nullptr;
    bool texture_made = false;
    bool destroy_ran = false;
    int destroy_calls = 0;
    int frames_rendered = 0;
    bool renderer_alive_at_destroy = false;
    unsigned int error_after_texture_gone = ~0U;
};

glintfx::gltfx_rslt<void> owned_on_start(void *context, glintfx::gltfx_app &app) noexcept {
    auto &p = *static_cast<owned_probe *>(context);
    p.renderer = &app.renderer();
    p.context = &app.context();
    static const std::byte texels[16] = {};
    const glintfx::gltfx_image_view image{.pixels = texels,
                                          .width = 2,
                                          .height = 2,
                                          .bytes_per_row = 8,
                                          .pixel_format =
                                              glintfx::gltfx_pixel_format::rgba8_srgb_straight};
    glintfx::gltfx_rslt<glintfx::gltfx_texture_2d> made =
        app.renderer().create_texture(image, glintfx::gltfx_texture_2d_desc{});
    if (made.has_error()) {
        return glintfx::gltfx_rslt<void>::err(made.err());
    }
    p.texture.emplace(std::move(made.value()));
    p.texture_made = true;
    return glintfx::gltfx_rslt<void>::ok();
}

void owned_on_frame(void *context, glintfx::gltfx_app &app,
                    const glintfx::gltfx_frame_tick &) noexcept {
    const auto &p = *static_cast<owned_probe *>(context);
    if (p.frames_rendered >= 1) {
        app.quit(0);
    }
}

// One clear counts as drawing, so the frame is not empty and the system presents it with the
// texture alive.
void owned_on_render(void *context, glintfx::gltfx_app &app,
                     const glintfx::gltfx_frame_tick &) noexcept {
    auto &p = *static_cast<owned_probe *>(context);
    app.renderer().begin_frame({});
    ++p.frames_rendered;
}

void owned_destroy_context(void *context) noexcept {
    auto &p = *static_cast<owned_probe *>(context);
    p.destroy_ran = true;
    ++p.destroy_calls;
    p.renderer_alive_at_destroy = p.renderer != nullptr && p.renderer->is_open();
    p.texture.reset(); // the game's texture goes first, while the renderer is still open
    if (p.context != nullptr) {
        auto get_error = reinterpret_cast<gl_get_error_fn>(p.context->proc_address("glGetError"));
        if (get_error != nullptr) {
            p.error_after_texture_gone = get_error();
        }
    }
}

} // namespace

// Criterion 4, on a real window: a texture the game made, dropped in destroy_context, leaves the
// renderer open and no GL error behind (os-app-run-2.md, criterion 4, test at :73).
GLINTFX_TEST(app_game_texture_is_dropped_while_the_renderer_is_open) {
    owned_probe p;
    gltfx_app_desc desc{};
    desc.window.title = "app_window_test";
    desc.window.application_id = "glintfx.app_window_test";
    desc.window.logical_size = gltfx_window_size{.width = k_size, .height = k_size};
    gltfx_app_callbacks callbacks{};
    callbacks.context = &p;
    callbacks.on_start = &owned_on_start;
    callbacks.on_frame = &owned_on_frame;
    callbacks.on_render = &owned_on_render;
    callbacks.destroy_context = &owned_destroy_context;
    const glintfx::gltfx_rslt<int> ran = gltfx_run_app(desc, callbacks);
    GLINTFX_CHECK(!ran.has_error());
    GLINTFX_CHECK(p.texture_made);
    GLINTFX_CHECK(p.frames_rendered >= 1);
    GLINTFX_CHECK(p.destroy_calls == 1);
    GLINTFX_CHECK(p.destroy_ran);
    GLINTFX_CHECK(p.renderer_alive_at_destroy);
    GLINTFX_CHECK(p.error_after_texture_gone == k_gl_no_error);
}

namespace {

struct abandon_probe {
    int ticks = 0;
    bool read = false;
    std::uint64_t worst = 0; // the largest frames_abandoned seen from the second tick on
};

void abandon_on_frame(void *context, glintfx::gltfx_app &app,
                      const glintfx::gltfx_frame_tick &) noexcept {
    auto &p = *static_cast<abandon_probe *>(context);
    ++p.ticks;
    // The report of the frame before this one: from the second tick on, every tick reads it.
    if (p.ticks >= 2) {
        p.read = true;
        const std::uint64_t seen = app.renderer().last_frame_report().frames_abandoned;
        if (seen > p.worst) {
            p.worst = seen;
        }
    }
    if (p.ticks == 3) {
        app.quit(0);
    }
}

void abandon_on_render(void *, glintfx::gltfx_app &, const glintfx::gltfx_frame_tick &) noexcept {}

// Runs three ticks with the given paint_background and returns what the reports said.
abandon_probe run_abandon(bool paint_background) {
    abandon_probe p;
    gltfx_app_desc desc{};
    desc.window.title = "app_window_test";
    desc.window.application_id = "glintfx.app_window_test";
    desc.window.logical_size = gltfx_window_size{.width = k_size, .height = k_size};
    desc.paint_background = paint_background;
    gltfx_app_callbacks callbacks{};
    callbacks.context = &p;
    callbacks.on_frame = &abandon_on_frame;
    callbacks.on_render = &abandon_on_render;
    (void)gltfx_run_app(desc, callbacks);
    return p;
}

} // namespace

// Criterion 4c (os-app-run-2.md:28): "nenhum quadro seja contado em frames_abandoned por causa da
// porta". Checked with the background painted and with it off. With it off, a run that the system
// refuses (platform_failure on Windows) has no report to read; the refusal case is the one above.
GLINTFX_TEST(app_background_frames_are_not_counted_as_abandoned) {
    const abandon_probe painted = run_abandon(true);
    GLINTFX_CHECK(painted.read);
    GLINTFX_CHECK(painted.worst == 0);
}

GLINTFX_TEST(app_unpainted_frames_are_not_counted_as_abandoned) {
    const abandon_probe unpainted = run_abandon(false);
    // The run may end in the apparatus's declared refusal before any report is read; then nothing
    // was counted, which is the other half of the criterion. Otherwise every read must be zero.
    GLINTFX_CHECK(!unpainted.read || unpainted.worst == 0);
}
