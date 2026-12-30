// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include <glintfx/core/angle.hpp>
#include <glintfx/core/color.hpp>
#include <glintfx/core/err.hpp>
#include <glintfx/core/image_view.hpp>
#include <glintfx/core/quad.hpp>
#include <glintfx/core/rect.hpp>
#include <glintfx/draw2d/clip_shape.hpp>
#include <glintfx/draw2d/draw_layer.hpp>
#include <glintfx/draw2d/frame_2d_report.hpp>
#include <glintfx/draw2d/renderer_2d.hpp>
#include <glintfx/platform/gl/context.hpp>
#include <glintfx/platform/window/display.hpp>
#include <glintfx/platform/window/window.hpp>

// draw2d_clip_parity_test.cpp - R2D-CLIP-RECT C3b (docs/plano cto-clip-c3.md sec. 5, P1-P10, and
// cto-clip-rect.md sec. 6, P1-P7): push_clip_rect() and pop_clip() through the PUBLIC API only,
// READ BACK AS PIXELS from a real surface. Like its sister fixtures (draw2d_shadow_parity_test) it
// runs in both values of srgb_framebuffer, and a mode the driver refuses is declared and counted.
//
// THE CRITERIA ARE FIXED BEFORE THE DATA EXISTS (lei global L-43 of ~/.claude/GODS_LAWS.md). The
// surface starts white.
// Each case probes a grid of pixels (every 8th, at 4 + 8k, so no probe sits on a clip edge, which
// are all multiples of 8). A probe INSIDE the case's region must show the expected colour, and a
// probe OUTSIDE it must show the expected colour too. Every case prints its inside and outside
// counts; a mismatch fails; a case that probed nothing fails (GODS_LAWS.md GL-40).
//
// The cases:
//   P1 a clip in a corner, a full-surface rectangle: inside red, outside white.
//   P2 two clips on two halves, the pieces submitted in reverse layer order: each half keeps its
//      own clip, so the clip follows the piece through the sort.
//   P3 a stencil planted dirty, then a shadow under clip A and a shadow under a disjoint clip B in
//      one segment: both halves darkened exactly once.
//   P4 a clip, flush(), a consumer clear (not clipped), then a piece: the clip survives the flush.
//   P5 an empty clip draws nothing, and the piece is still counted as drawn (not refused).
//   P6 two adjacent clips meet with no gap: a shadow under each, every probe darkened once.
//   P7 a one-pixel scissor planted by the consumer before the frame has no effect.
//   P8 the y flip on an asymmetric clip over a non-square surface.
//   P9 a nested push: the child is the intersection with its parent, and a pop returns to the
//   parent. P10 a release pass under a clip: a shadow, an opaque piece under clip C, a second
//   shadow. Inside
//      C the piece is darkened once; outside C the ground is darkened once, not twice.
//
// Geometry assumes a scale factor of 1 (as the sister fixtures). The surface is 320 by 240.

namespace {

using gl_enum = unsigned int;
using gl_uint = unsigned int;
using gl_int = int;
using gl_sizei = int;

constexpr gl_enum k_gl_viewport = 0x0BA2;
constexpr gl_enum k_gl_scissor_test = 0x0C11;
constexpr gl_enum k_gl_rgba = 0x1908;
constexpr gl_enum k_gl_unsigned_byte = 0x1401;
constexpr gl_enum k_gl_color_buffer_bit = 0x00004000;
constexpr gl_enum k_gl_stencil_buffer_bit = 0x00000400;

// The GL entry points the cases need, resolved through the PUBLIC gltfx_gl_context::proc_address().
struct gl_api {
    void (*get_integerv)(gl_enum, gl_int *) = nullptr;
    void (*read_pixels)(gl_int, gl_int, gl_sizei, gl_sizei, gl_enum, gl_enum, void *) = nullptr;
    void (*enable)(gl_enum) = nullptr;
    void (*disable)(gl_enum) = nullptr;
    void (*scissor)(gl_int, gl_int, gl_sizei, gl_sizei) = nullptr;
    void (*clear)(gl_enum) = nullptr;
    void (*clear_color)(float, float, float, float) = nullptr;
    void (*clear_stencil)(gl_int) = nullptr;
    void (*stencil_mask)(gl_uint) = nullptr;
};

template <typename F> bool resolve(glintfx::gltfx_gl_context &context, const char *name, F &out) {
    void *address = context.proc_address(name);
    if (address == nullptr) {
        (void)std::fprintf(stderr, "draw2d_clip_parity_test: FAIL %s nao resolvido pelo contexto\n",
                           name);
        return false;
    }
    out = reinterpret_cast<F>(address);
    return true;
}

bool load_gl(glintfx::gltfx_gl_context &context, gl_api &gl) {
    return resolve(context, "glGetIntegerv", gl.get_integerv) &&
           resolve(context, "glReadPixels", gl.read_pixels) &&
           resolve(context, "glEnable", gl.enable) && resolve(context, "glDisable", gl.disable) &&
           resolve(context, "glScissor", gl.scissor) && resolve(context, "glClear", gl.clear) &&
           resolve(context, "glClearColor", gl.clear_color) &&
           resolve(context, "glClearStencil", gl.clear_stencil) &&
           resolve(context, "glStencilMask", gl.stencil_mask);
}

struct pixel {
    int red = 0;
    int green = 0;
    int blue = 0;
};

// What one probe must show, as encoded levels (see level_of()).
struct expected {
    double red = 0.0;
    double green = 0.0;
    double blue = 0.0;
};

// Everything one case needs: the renderer under test, the context, the GL entry points, the mode of
// the surface and its size (glReadPixels counts rows from the BOTTOM, the drawing from the TOP).
struct cells_context {
    glintfx::gltfx_renderer_2d &renderer;
    glintfx::gltfx_gl_context &context;
    const gl_api &gl;
    bool srgb = false;
    int width = 0;
    int height = 0;
    const char *mode = ""; // "off" or "on", for the messages
};

int g_cells = 0;
int g_failures = 0;

void report(const cells_context &c, const std::string &name, bool ok) {
    ++g_cells;
    if (!ok) {
        ++g_failures;
        (void)std::fprintf(stderr, "draw2d_clip_parity_test: FAIL [srgb=%s] %s\n", c.mode,
                           name.c_str());
    }
}

pixel read_at(const cells_context &c, int x, int y) {
    unsigned char rgba[4] = {0, 0, 0, 0};
    c.gl.read_pixels(x, c.height - 1 - y, 1, 1, k_gl_rgba, k_gl_unsigned_byte, rgba);
    return pixel{rgba[0], rgba[1], rgba[2]};
}

// One channel at linear `light`, as the surface holds it: encoded in on, the same level in off.
double level_of(const cells_context &c, double light) {
    if (!c.srgb) {
        return 255.0 * light;
    }
    const double encoded =
        light <= 0.0031308 ? 12.92 * light : 1.055 * std::pow(light, 1.0 / 2.4) - 0.055;
    return 255.0 * encoded;
}

// Within two levels per channel: one of rounding, one of the driver's.
bool near_pixel(const pixel &got, const expected &want) {
    return std::abs(got.red - want.red) <= 2.0 && std::abs(got.green - want.green) <= 2.0 &&
           std::abs(got.blue - want.blue) <= 2.0;
}

expected rgb(const cells_context &c, double red, double green, double blue) {
    return expected{level_of(c, red), level_of(c, green), level_of(c, blue)};
}

// A rectangle of the surface in pixels: [x0, x1) by [y0, y1).
struct region {
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;

    [[nodiscard]] bool contains(int x, int y) const noexcept {
        return x >= x0 && x < x1 && y >= y0 && y < y1;
    }
};

struct sweep_count {
    int inside = 0;
    int outside = 0;
    int bad_inside = 0;
    int bad_outside = 0;
};

// Probes every 8th pixel, at 4 + 8k. `expected_at(x, y)` gives what the probe must show; `inside`
// only decides which probes are counted as inside and which as outside.
template <typename F>
sweep_count sweep(const cells_context &c, const region &inside, F expected_at) {
    sweep_count s;
    for (int y = 4; y < c.height; y += 8) {
        for (int x = 4; x < c.width; x += 8) {
            const pixel got = read_at(c, x, y);
            const bool bad = !near_pixel(got, expected_at(x, y));
            if (inside.contains(x, y)) {
                ++s.inside;
                s.bad_inside += bad ? 1 : 0;
            } else {
                ++s.outside;
                s.bad_outside += bad ? 1 : 0;
            }
        }
    }
    return s;
}

// The case's verdict: its inside and outside counts are printed, and each side must have swept
// something and matched.
template <typename F>
void check_probes(const cells_context &c, const std::string &name, const region &inside,
                  F expected_at) {
    const sweep_count s = sweep(c, inside, expected_at);
    (void)std::fprintf(
        stdout,
        "draw2d_clip_parity_test: PIXELS [srgb=%s] %s: dentro=%d (ruins %d) fora=%d (ruins %d)\n",
        c.mode, name.c_str(), s.inside, s.bad_inside, s.outside, s.bad_outside);
    report(c, name + ": dentro", s.inside > 0 && s.bad_inside == 0);
    // A region that covers the whole surface has no outside probes: nothing to check there.
    if (s.outside > 0) {
        report(c, name + ": fora", s.bad_outside == 0);
    }
}

glintfx::gltfx_rect_screen clip_rect(float x, float y, float w, float h) {
    return glintfx::gltfx_rect_screen{glintfx::gltfx_vec2_screen{x, y},
                                      glintfx::gltfx_vec2_screen{w, h}};
}

glintfx::gltfx_quad_world box(double x0, double y0, double x1, double y1) {
    return glintfx::gltfx_quad_world{{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
}

// The whole surface, as a quad.
glintfx::gltfx_quad_world whole() { return box(0.0, 0.0, 320.0, 240.0); }

const glintfx::gltfx_rgba k_white{1.0F, 1.0F, 1.0F, 1.0F};
const glintfx::gltfx_rgba k_red{1.0F, 0.0F, 0.0F, 1.0F};
const glintfx::gltfx_rgba k_blue{0.0F, 0.0F, 1.0F, 1.0F};
const glintfx::gltfx_rgba k_green{0.0F, 1.0F, 0.0F, 1.0F};
const glintfx::gltfx_rgba k_shade{0.0F, 0.0F, 0.0F, 0.5F};

// Starts a frame on a white surface.
void begin_white(const cells_context &c) {
    glintfx::gltfx_frame_2d_desc desc;
    desc.clear_color = k_white;
    c.renderer.begin_frame(desc);
}

// Closes the frame and returns its report when it closed with no error and nothing refused.
std::optional<glintfx::gltfx_frame_2d_report> close_clean(const cells_context &c) {
    const auto finished = c.renderer.finish_frame();
    if (!finished.has_value() || finished.value().pieces_refused != 0) {
        return std::nullopt;
    }
    return finished.value();
}

glintfx::gltfx_draw_layer layer_of(std::int32_t key) { return glintfx::gltfx_draw_layer{key}; }

void case_p1_clip_in_a_corner(const cells_context &c) {
    begin_white(c);
    c.renderer.push_clip_rect(clip_rect(0.0F, 0.0F, 96.0F, 80.0F));
    c.renderer.fill_quad(whole(), k_red, layer_of(0));
    c.renderer.pop_clip();
    report(c, "P1: quadro termina", close_clean(c).has_value());
    const region inside{0, 0, 96, 80};
    check_probes(c, "P1 canto", inside, [&](int x, int y) {
        return inside.contains(x, y) ? rgb(c, 1.0, 0.0, 0.0) : rgb(c, 1.0, 1.0, 1.0);
    });
}

void case_p2_two_clips_reverse_layers(const cells_context &c) {
    begin_white(c);
    c.renderer.push_clip_rect(clip_rect(0.0F, 0.0F, 160.0F, 240.0F));
    c.renderer.fill_quad(whole(), k_red, layer_of(1));
    c.renderer.pop_clip();
    c.renderer.push_clip_rect(clip_rect(160.0F, 0.0F, 160.0F, 240.0F));
    c.renderer.fill_quad(whole(), k_blue, layer_of(0));
    c.renderer.pop_clip();
    report(c, "P2: quadro termina", close_clean(c).has_value());
    const region left{0, 0, 160, 240};
    check_probes(c, "P2 metades com camadas invertidas", left, [&](int x, int) {
        return x < 160 ? rgb(c, 1.0, 0.0, 0.0) : rgb(c, 0.0, 0.0, 1.0);
    });
}

void case_p3_shadows_under_disjoint_clips(const cells_context &c) {
    begin_white(c);
    // The consumer plants a dirty stencil between barriers; the shadows must not be fooled by it.
    c.gl.stencil_mask(0xFFU);
    c.gl.clear_stencil(7);
    c.gl.clear(k_gl_stencil_buffer_bit);
    c.renderer.push_clip_rect(clip_rect(0.0F, 0.0F, 160.0F, 240.0F));
    c.renderer.fill_shadow(whole(), k_shade, layer_of(0));
    c.renderer.pop_clip();
    c.renderer.push_clip_rect(clip_rect(160.0F, 0.0F, 160.0F, 240.0F));
    c.renderer.fill_shadow(whole(), k_shade, layer_of(0));
    c.renderer.pop_clip();
    report(c, "P3: quadro termina", close_clean(c).has_value());
    const region left{0, 0, 160, 240};
    const expected half = rgb(c, 0.5, 0.5, 0.5);
    check_probes(c, "P3 sombras em clipes disjuntos (uma vez cada)", left,
                 [&](int, int) { return half; });
}

void case_p4_clip_survives_flush(const cells_context &c) {
    begin_white(c);
    c.renderer.push_clip_rect(clip_rect(0.0F, 0.0F, 160.0F, 240.0F));
    c.renderer.fill_quad(whole(), k_red, layer_of(0));
    c.renderer.flush();
    // The consumer's own clear, between barriers, is not clipped: the whole surface turns blue.
    c.gl.clear_color(0.0F, 0.0F, 1.0F, 1.0F);
    c.gl.clear(k_gl_color_buffer_bit);
    c.renderer.fill_quad(whole(), k_green, layer_of(0));
    c.renderer.pop_clip();
    report(c, "P4: quadro termina", close_clean(c).has_value());
    const region left{0, 0, 160, 240};
    check_probes(
        c, "P4 clip sobrevive ao flush; clear do consumidor sem clip", left,
        [&](int x, int) { return x < 160 ? rgb(c, 0.0, 1.0, 0.0) : rgb(c, 0.0, 0.0, 1.0); });
}

void case_p5_empty_clip_draws_nothing(const cells_context &c) {
    begin_white(c);
    c.renderer.push_clip_rect(clip_rect(16.0F, 16.0F, 0.0F, 0.0F));
    c.renderer.fill_quad(whole(), k_red, layer_of(0));
    c.renderer.pop_clip();
    const auto finished = close_clean(c);
    report(c, "P5: quadro termina sem recusa", finished.has_value());
    // A zero-size clip is a valid clip: the piece is counted as drawn, under the empty clip.
    report(c, "P5: a peca conta como desenhada",
           finished.has_value() && finished.value().pieces_drawn == 1);
    // Every probe of the surface must stay white: the empty clip covers nothing.
    check_probes(c, "P5 recorte vazio: nada pintado", region{0, 0, 320, 240},
                 [&](int, int) { return rgb(c, 1.0, 1.0, 1.0); });
}

void case_p6_adjacent_clips_meet(const cells_context &c) {
    begin_white(c);
    c.renderer.push_clip_rect(clip_rect(0.0F, 0.0F, 160.0F, 240.0F));
    c.renderer.fill_shadow(whole(), k_shade, layer_of(0));
    c.renderer.pop_clip();
    c.renderer.push_clip_rect(clip_rect(160.0F, 0.0F, 160.0F, 240.0F));
    c.renderer.fill_shadow(whole(), k_shade, layer_of(0));
    c.renderer.pop_clip();
    report(c, "P6: quadro termina", close_clean(c).has_value());
    const region everything{0, 0, 320, 240};
    check_probes(c, "P6 dois clipes lado a lado: sem falha e sem sobreposicao", everything,
                 [&](int, int) { return rgb(c, 0.5, 0.5, 0.5); });
    // The seam itself: the probes miss columns 159 and 160, so read them directly.
    bool seam_ok = true;
    for (int y = 8; y < 240; y += 40) {
        seam_ok = seam_ok && near_pixel(read_at(c, 159, y), rgb(c, 0.5, 0.5, 0.5)) &&
                  near_pixel(read_at(c, 160, y), rgb(c, 0.5, 0.5, 0.5));
    }
    report(c, "P6 a junta, colunas 159 e 160", seam_ok);
}

void case_p7_planted_scissor_has_no_effect(const cells_context &c) {
    // The consumer leaves a one-pixel scissor on before the frame: the library must not obey it.
    c.gl.scissor(0, 0, 1, 1);
    c.gl.enable(k_gl_scissor_test);
    begin_white(c);
    c.renderer.fill_quad(whole(), k_red, layer_of(0));
    report(c, "P7: quadro termina", close_clean(c).has_value());
    c.gl.disable(k_gl_scissor_test);
    check_probes(c, "P7 tesoura plantada de 1 pixel nao corta", region{0, 0, 320, 240},
                 [&](int, int) { return rgb(c, 1.0, 0.0, 0.0); });
}

void case_p8_y_flip_on_a_non_square_surface(const cells_context &c) {
    begin_white(c);
    c.renderer.push_clip_rect(clip_rect(40.0F, 32.0F, 96.0F, 48.0F));
    c.renderer.fill_quad(whole(), k_red, layer_of(0));
    c.renderer.pop_clip();
    report(c, "P8: quadro termina", close_clean(c).has_value());
    const region inside{40, 32, 136, 80};
    check_probes(c, "P8 inversao de y, clipe assimetrico", inside, [&](int x, int y) {
        return inside.contains(x, y) ? rgb(c, 1.0, 0.0, 0.0) : rgb(c, 1.0, 1.0, 1.0);
    });
}

void case_p9_nested_clip(const cells_context &c) {
    // Frame one: the child is the intersection of the two clips: [96, 224) by [96, 224).
    begin_white(c);
    c.renderer.push_clip_rect(clip_rect(24.0F, 24.0F, 200.0F, 200.0F));
    c.renderer.push_clip_rect(clip_rect(96.0F, 96.0F, 200.0F, 200.0F));
    c.renderer.fill_quad(whole(), k_red, layer_of(0));
    c.renderer.pop_clip();
    c.renderer.pop_clip();
    report(c, "P9: quadro um termina", close_clean(c).has_value());
    const region intersection{96, 96, 224, 224};
    check_probes(c, "P9 filho e a interseccao com o pai", intersection, [&](int x, int y) {
        return intersection.contains(x, y) ? rgb(c, 1.0, 0.0, 0.0) : rgb(c, 1.0, 1.0, 1.0);
    });
    // Frame two: after the pop of the child, the parent is in force again and covers its whole
    // area.
    begin_white(c);
    c.renderer.push_clip_rect(clip_rect(24.0F, 24.0F, 200.0F, 200.0F));
    c.renderer.push_clip_rect(clip_rect(96.0F, 96.0F, 200.0F, 200.0F));
    c.renderer.pop_clip();
    c.renderer.fill_quad(whole(), k_blue, layer_of(0));
    c.renderer.pop_clip();
    report(c, "P9: quadro dois termina", close_clean(c).has_value());
    const region parent{24, 24, 224, 224};
    check_probes(c, "P9 depois do pop, o pai volta a valer", parent, [&](int x, int y) {
        return parent.contains(x, y) ? rgb(c, 0.0, 0.0, 1.0) : rgb(c, 1.0, 1.0, 1.0);
    });
}

void case_p10_release_pass_under_a_clip(const cells_context &c) {
    begin_white(c);
    c.renderer.fill_shadow(whole(), k_shade, layer_of(0));
    c.renderer.push_clip_rect(clip_rect(96.0F, 64.0F, 128.0F, 96.0F));
    c.renderer.fill_quad(whole(), k_red, layer_of(0));
    c.renderer.pop_clip();
    c.renderer.fill_shadow(whole(), k_shade, layer_of(0));
    report(c, "P10: quadro termina", close_clean(c).has_value());
    const region clip{96, 64, 224, 160};
    check_probes(c, "P10 passagem de liberacao sob clipe", clip, [&](int x, int y) {
        // Inside C: the piece is red, then darkened once by the second shadow. Outside C: the
        // ground is darkened once, by the first shadow only.
        return clip.contains(x, y) ? rgb(c, 0.5, 0.0, 0.0) : rgb(c, 0.5, 0.5, 0.5);
    });
}

// ---------------------------------------------------------------------------------------------------------
// R2D-CLIP-SHAPE F5: push_clip_shape() read back as pixels, every pixel of a 320 by 240 window.
//
// THE ORACLE is written here, apart from the library: the signed distance from a pixel centre to
// the rounded, turned rectangle (the straight sides analytically, each corner arc by bisection on
// the angle). Nothing of the library's own distance code is used.
//   - HARD edge: a pixel at d <= -k_margin shows the piece, one at d >= k_margin shows the ground;
//     nearer the edge than that it is counted and not judged.
//   - SMOOTH edge: every pixel is judged against coverage clamp(0.5 - d, 0, 1), within k_cov_slack
//     of coverage and two levels.
// ---------------------------------------------------------------------------------------------------------

constexpr double k_margin = 0.25;
constexpr double k_cov_slack = 0.06;
constexpr double k_pi = 3.14159265358979323846;

struct radius_pair {
    double rx = 0.0;
    double ry = 0.0;
};

struct oracle_shape {
    double x = 0.0;
    double y = 0.0;
    double w = 0.0;
    double h = 0.0;
    std::array<radius_pair, 4> r{}; // top left, top right, bottom right, bottom left
    double turn = 0.0;

    // The same radius pair on the four corners.
    oracle_shape(double x_in, double y_in, double w_in, double h_in, double rx, double ry,
                 double turn_in)
        : x(x_in), y(y_in), w(w_in), h(h_in), r{{{rx, ry}, {rx, ry}, {rx, ry}, {rx, ry}}},
          turn(turn_in) {}

    // One radius pair per corner, none of which the CSS rule scales.
    oracle_shape(double x_in, double y_in, double w_in, double h_in,
                 const std::array<radius_pair, 4> &corners)
        : x(x_in), y(y_in), w(w_in), h(h_in), r(corners) {}
};

// Distance from (u, v), measured from the corner's centre towards the corner, to the quarter arc:
// the angle of the closest point is bisected on the sign of the derivative.
double arc_distance(const radius_pair &r, double u, double v) {
    double lo = 0.0;
    double hi = 0.5 * k_pi;
    for (int i = 0; i < 60; ++i) {
        const double a = 0.5 * (lo + hi);
        const double slope = (r.rx * std::cos(a) - u) * (-r.rx * std::sin(a)) +
                             (r.ry * std::sin(a) - v) * (r.ry * std::cos(a));
        (slope > 0.0 ? hi : lo) = a;
    }
    const double a = 0.5 * (lo + hi);
    return std::hypot(u - r.rx * std::cos(a), v - r.ry * std::sin(a));
}

// The least of the four straight sides and the four arcs, negative inside. A point is inside when
// it is in the rectangle and inside EVERY corner's ellipse where that corner reaches it.
double oracle_distance(const oracle_shape &s, double px, double py) {
    const double hw = s.w * 0.5;
    const double hh = s.h * 0.5;
    const double dx = px - (s.x + hw);
    const double dy = py - (s.y + hh);
    const double lx = std::cos(s.turn) * dx + std::sin(s.turn) * dy;
    const double ly = -std::sin(s.turn) * dx + std::cos(s.turn) * dy;
    constexpr std::array<std::array<double, 2>, 4> side{
        {{-1.0, -1.0}, {1.0, -1.0}, {1.0, 1.0}, {-1.0, 1.0}}};
    bool inside = std::fabs(lx) <= hw && std::fabs(ly) <= hh;
    // The four straight sides, each from the end of one arc to the start of the next.
    const auto side_of = [](double along, double from, double to, double across) {
        return std::hypot(along - std::clamp(along, from, to), across);
    };
    double best = std::min({side_of(lx, -hw + s.r[0].rx, hw - s.r[1].rx, ly + hh),
                            side_of(ly, -hh + s.r[1].ry, hh - s.r[2].ry, lx - hw),
                            side_of(lx, -hw + s.r[3].rx, hw - s.r[2].rx, ly - hh),
                            side_of(ly, -hh + s.r[0].ry, hh - s.r[3].ry, lx + hw)});
    for (std::size_t i = 0; i < 4; ++i) {
        const radius_pair r = s.r[i];
        const double qx = side[i][0] * lx;
        const double qy = side[i][1] * ly;
        const double end_x = hw - r.rx;
        const double end_y = hh - r.ry;
        if (r.rx <= 0.0 || r.ry <= 0.0) {
            continue;
        }
        const double u = qx - end_x;
        const double v = qy - end_y;
        best = std::min(best, arc_distance(r, u, v));
        if (u > 0.0 && v > 0.0) {
            inside = inside && (u / r.rx) * (u / r.rx) + (v / r.ry) * (v / r.ry) <= 1.0;
        }
    }
    return inside ? -best : best;
}

glintfx::gltfx_clip_radius radius_of(const radius_pair &r) {
    return glintfx::gltfx_clip_radius{static_cast<float>(r.rx), static_cast<float>(r.ry)};
}

glintfx::gltfx_clip_shape clip_of(const oracle_shape &s, glintfx::gltfx_clip_edge edge) {
    return glintfx::gltfx_clip_shape{
        clip_rect(static_cast<float>(s.x), static_cast<float>(s.y), static_cast<float>(s.w),
                  static_cast<float>(s.h)),
        glintfx::gltfx_clip_corners{radius_of(s.r[0]), radius_of(s.r[1]), radius_of(s.r[2]),
                                    radius_of(s.r[3])},
        glintfx::gltfx_angle{s.turn}, edge};
}

// The whole 320 by 240 drawing, top row first.
std::vector<unsigned char> read_image(const cells_context &c) {
    std::vector<unsigned char> raw(std::size_t{320} * 240U * 4U);
    c.gl.read_pixels(0, c.height - 240, 320, 240, k_gl_rgba, k_gl_unsigned_byte, raw.data());
    std::vector<unsigned char> image(raw.size());
    for (std::size_t row = 0; row < 240; ++row) {
        std::memcpy(&image[row * 1280], &raw[(239 - row) * 1280], 1280);
    }
    return image;
}

pixel at(const std::vector<unsigned char> &image, int x, int y) {
    const std::size_t i = (static_cast<std::size_t>(y) * 320 + static_cast<std::size_t>(x)) * 4;
    return pixel{image[i], image[i + 1], image[i + 2]};
}

// What a channel of the ground (white) shows under red of coverage `cov`, within the slack.
bool red_over_white_fits(const cells_context &c, const pixel &got, double cov) {
    const double lo = level_of(c, std::clamp(1.0 - cov - k_cov_slack, 0.0, 1.0)) - 2.0;
    const double hi = level_of(c, std::clamp(1.0 - cov + k_cov_slack, 0.0, 1.0)) + 2.0;
    return got.red >= 253 && got.green >= lo && got.green <= hi && got.blue >= lo && got.blue <= hi;
}

struct shape_count {
    int inside = 0;
    int outside = 0;
    int band = 0;
    int bad_inside = 0;
    int bad_outside = 0;
    int bad_band = 0;
};

void report_shape(const cells_context &c, const std::string &name, const shape_count &n,
                  const std::string &tail = {}) {
    (void)std::fprintf(stdout,
                       "draw2d_clip_parity_test: PIXELS [srgb=%s] %s: dentro=%d (ruins %d) fora=%d "
                       "(ruins %d) faixa=%d (ruins %d)%s\n",
                       c.mode, name.c_str(), n.inside, n.bad_inside, n.outside, n.bad_outside,
                       n.band, n.bad_band, tail.c_str());
    report(c, name + ": dentro", n.inside > 0 && n.bad_inside == 0);
    report(c, name + ": fora", n.outside > 0 && n.bad_outside == 0);
    report(c, name + ": faixa", n.band > 0 && n.bad_band == 0);
}

// Judges the image against the oracle. `full` and `none` are what a pixel shows inside and
// outside; `band_fits(got, d)` judges a pixel between them.
template <typename D, typename B>
shape_count judge(const std::vector<unsigned char> &image, D distance, const expected &full,
                  const expected &none, double margin, B band_fits) {
    shape_count n;
    for (int y = 0; y < 240; ++y) {
        for (int x = 0; x < 320; ++x) {
            const double d = distance(x + 0.5, y + 0.5);
            const pixel got = at(image, x, y);
            if (d <= -margin) {
                ++n.inside;
                n.bad_inside += near_pixel(got, full) ? 0 : 1;
            } else if (d >= margin) {
                ++n.outside;
                n.bad_outside += near_pixel(got, none) ? 0 : 1;
            } else {
                ++n.band;
                n.bad_band += band_fits(got, d) ? 0 : 1;
            }
        }
    }
    return n;
}

// One red rectangle over the white ground under `pushes` pushes of the same shape.
std::vector<unsigned char> draw_under(const cells_context &c, const std::string &name,
                                      const glintfx::gltfx_clip_shape &shape, int pushes = 1) {
    begin_white(c);
    for (int i = 0; i < pushes; ++i) {
        c.renderer.push_clip_shape(shape);
    }
    c.renderer.fill_quad(whole(), k_red, layer_of(0));
    for (int i = 0; i < pushes; ++i) {
        c.renderer.pop_clip();
    }
    const auto finished = close_clean(c);
    report(c, name + ": quadro sem recusa",
           finished.has_value() && finished.value().clip_calls_refused == 0);
    return read_image(c);
}

// A hard shape: the band is not judged.
void check_hard(const cells_context &c, const std::string &name, const oracle_shape &s) {
    const auto image = draw_under(c, name, clip_of(s, glintfx::gltfx_clip_edge::hard));
    report_shape(c, name,
                 judge(
                     image, [&](double x, double y) { return oracle_distance(s, x, y); },
                     rgb(c, 1.0, 0.0, 0.0), rgb(c, 1.0, 1.0, 1.0), k_margin,
                     [](const pixel &, double) { return true; }));
}

// A smooth shape pushed `pushes` times: the coverages multiply.
void check_smooth(const cells_context &c, const std::string &name, const oracle_shape &s,
                  int pushes = 1) {
    const auto image = draw_under(c, name, clip_of(s, glintfx::gltfx_clip_edge::smooth), pushes);
    report_shape(c, name,
                 judge(
                     image, [&](double x, double y) { return oracle_distance(s, x, y); },
                     rgb(c, 1.0, 0.0, 0.0), rgb(c, 1.0, 1.0, 1.0), 0.75,
                     [&](const pixel &got, double d) {
                         const double cov = std::clamp(0.5 - d, 0.0, 1.0);
                         return red_over_white_fits(c, got, pushes == 1 ? cov : cov * cov);
                     }));
}

void cases_p11_to_p13_and_p18(const cells_context &c) {
    const double sixth = k_pi / 6.0;
    check_hard(c, "P11 cantos redondos, borda dura", {40, 30, 240, 180, 40, 40, 0.0});
    check_hard(c, "P11 cantos elipticos, borda dura", {40, 30, 240, 180, 60, 24, 0.0});
    check_hard(c, "P12 girado 30 graus", {100, 60, 120, 60, 12, 12, sixth});
    check_hard(c, "P12 girado e enorme", {160.0 - 50000.0, 100, 100000, 40, 0, 0, sixth});
    check_smooth(c, "P13 borda suave, lados e cantos", {40.25, 30.25, 239.5, 179.5, 40, 40, 0.0});
    check_smooth(c, "P13 canto muito eliptico 40 por 3", {20.25, 40.25, 280, 100, 40, 3, 0.0});
    check_smooth(c, "P13 canto muito eliptico 140 por 2", {20.25, 40.25, 280, 100, 140, 2, 0.0});
    check_smooth(c, "P13 suave e girado", {90, 70, 140, 90, 30, 18, sixth});
    check_smooth(c, "P18 o mesmo recorte duas vezes multiplica",
                 {40.25, 30.25, 239.5, 179.5, 40, 40, 0.0}, 2);
}

// P14, the smooth band (renderer_2d.hpp:434-435 and :1213-1215), written before the first run. With
// cov = clamp(0.5 - d, 0, 1):
//   - IDEAL, the piece darkened once and the ground once: R = 0.5, G = B = 0.5 * (1 - cov);
//   - UNSHADED, the second shadow not reaching the piece: R = cov + 0.5 * (1 - cov), same G and B.
// A pixel with alpha under 1 does not release the mark, so "darkens the band less" is every channel
// between the two, within k_cov_slack and two levels. Darker than the ideal (the ground darkened
// twice) or lighter than the unshaded is a finding about the product.
bool between_ideal_and_unshaded(const cells_context &c, const pixel &got, double cov) {
    const double ground = 0.5 * (1.0 - cov);
    const auto fits = [&](int channel, double ideal, double unshaded) {
        const double low = std::clamp(std::min(ideal, unshaded) - k_cov_slack, 0.0, 1.0);
        const double high = std::clamp(std::max(ideal, unshaded) + k_cov_slack, 0.0, 1.0);
        return channel >= level_of(c, low) - 2.0 && channel <= level_of(c, high) + 2.0;
    };
    return fits(got.red, 0.5, cov + ground) && fits(got.green, ground, ground) &&
           fits(got.blue, ground, ground);
}

// P14: a shadow, an opaque piece under a rounded clip, a shadow. Away from the edge, the piece is
// darkened once and so is the ground, in both edge modes. In the smooth band the piece is darkened
// less, and some pixel there must show it: lighter than the ideal.
void case_p14_shadows_around_a_shaped_piece(const cells_context &c, glintfx::gltfx_clip_edge edge,
                                            const std::string &name) {
    const oracle_shape s{96, 64, 128, 96, 30, 30, 0.0};
    begin_white(c);
    c.renderer.fill_shadow(whole(), k_shade, layer_of(0));
    c.renderer.push_clip_shape(clip_of(s, edge));
    c.renderer.fill_quad(whole(), k_red, layer_of(0));
    c.renderer.pop_clip();
    c.renderer.fill_shadow(whole(), k_shade, layer_of(0));
    report(c, name + ": quadro termina", close_clean(c).has_value());
    // The hard band is not judged: a hard edge has no partly painted pixel to promise.
    const bool smooth = edge == glintfx::gltfx_clip_edge::smooth;
    const double ideal_ceiling = level_of(c, 0.5 + k_cov_slack) + 2.0;
    int lighter = 0;
    const shape_count n = judge(
        read_image(c), [&](double x, double y) { return oracle_distance(s, x, y); },
        rgb(c, 0.5, 0.0, 0.0), rgb(c, 0.5, 0.5, 0.5), 0.75,
        [&](const pixel &got, double d) {
            if (!smooth) {
                return true;
            }
            lighter += got.red > ideal_ceiling ? 1 : 0;
            return between_ideal_and_unshaded(c, got, std::clamp(0.5 - d, 0.0, 1.0));
        });
    report_shape(c, name, n, smooth ? " mais_claras=" + std::to_string(lighter) : std::string{});
    if (smooth) {
        report(c, name + ": faixa escurece menos", lighter > 0);
    }
}

// P15: a turned shape inside a rounded one inside a rectangle: nothing outside the intersection.
void case_p15_nested_shapes(const cells_context &c) {
    const oracle_shape rect{60, 40, 200, 160, 0, 0, 0.0};
    const oracle_shape rounded{40, 20, 180, 180, 50, 50, 0.0};
    const oracle_shape turned{80, 50, 160, 120, 10, 10, k_pi / 9.0};
    begin_white(c);
    c.renderer.push_clip_rect(clip_rect(60.0F, 40.0F, 200.0F, 160.0F));
    c.renderer.push_clip_shape(clip_of(rounded, glintfx::gltfx_clip_edge::hard));
    c.renderer.push_clip_shape(clip_of(turned, glintfx::gltfx_clip_edge::hard));
    c.renderer.fill_quad(whole(), k_red, layer_of(0));
    c.renderer.pop_clip();
    c.renderer.pop_clip();
    c.renderer.pop_clip();
    report(c, "P15: quadro termina", close_clean(c).has_value());
    const auto worst = [&](double x, double y) {
        return std::max({oracle_distance(rect, x, y), oracle_distance(rounded, x, y),
                         oracle_distance(turned, x, y)});
    };
    report_shape(c, "P15 aninhados: intersecao exata",
                 judge(read_image(c), worst, rgb(c, 1.0, 0.0, 0.0), rgb(c, 1.0, 1.0, 1.0), k_margin,
                       [](const pixel &, double) { return true; }));
}

// P17: a pixel-art texture under a turned hard clip shows, inside, the texels it shows with no
// clip.
void case_p17_texture_under_a_turned_clip(const cells_context &c) {
    std::array<std::uint8_t, std::size_t{8} * 8 * 4> bytes{};
    for (std::size_t i = 0; i < 64; ++i) {
        const bool odd = ((i % 8) + (i / 8)) % 2 != 0;
        bytes[i * 4] = odd ? 255 : 0;
        bytes[i * 4 + 1] = static_cast<std::uint8_t>(i % 8 * 36);
        bytes[i * 4 + 2] = odd ? 0 : 255;
        bytes[i * 4 + 3] = 255;
    }
    const glintfx::gltfx_image_view image{.pixels = std::as_bytes(std::span(bytes)),
                                          .width = 8,
                                          .height = 8,
                                          .bytes_per_row = 32,
                                          .pixel_format =
                                              glintfx::gltfx_pixel_format::rgba8_srgb_straight};
    glintfx::gltfx_texture_2d_desc desc;
    desc.filter = glintfx::gltfx_texture_filter::pixel_art;
    auto made = c.renderer.create_texture(image, desc);
    report(c, "P17: textura criada", made.has_value());
    if (made.has_error()) {
        return;
    }
    const glintfx::gltfx_texture_paint paint{
        glintfx::gltfx_texture_region{glintfx::gltfx_rect_texel{{0.0, 0.0}, {8.0, 8.0}},
                                      glintfx::gltfx_texture_mirror::none},
        k_white};
    const glintfx::gltfx_rect_world where{{0.0, 0.0}, {320.0, 240.0}};
    const oracle_shape s{100, 60, 120, 90, 0, 0, k_pi / 7.0};
    const auto draw = [&](bool clipped) {
        begin_white(c);
        if (clipped) {
            c.renderer.push_clip_shape(clip_of(s, glintfx::gltfx_clip_edge::hard));
        }
        c.renderer.draw_texture(made.value(), paint, where);
        if (clipped) {
            c.renderer.pop_clip();
        }
        report(c, "P17: quadro termina", close_clean(c).has_value());
        return read_image(c);
    };
    const auto plain = draw(false);
    const auto clipped = draw(true);
    shape_count n;
    for (int y = 0; y < 240; ++y) {
        for (int x = 0; x < 320; ++x) {
            const double d = oracle_distance(s, x + 0.5, y + 0.5);
            const pixel got = at(clipped, x, y);
            const pixel want = at(plain, x, y);
            if (d <= -k_margin) {
                ++n.inside;
                n.bad_inside +=
                    got.red == want.red && got.green == want.green && got.blue == want.blue ? 0 : 1;
            } else if (d >= k_margin) {
                ++n.outside;
                n.bad_outside += near_pixel(got, rgb(c, 1.0, 1.0, 1.0)) ? 0 : 1;
            } else {
                ++n.band;
            }
        }
    }
    report_shape(c, "P17 textura sob recorte girado", n);
}

// P19: a hard shape with no turn and no radius is, pixel by pixel, push_clip_rect.
void case_p19_plain_hard_shape_is_the_rect(const cells_context &c) {
    const oracle_shape s{40.3, 32.7, 95.6, 47.9, 0, 0, 0.0};
    const auto shaped = draw_under(c, "P19 forma", clip_of(s, glintfx::gltfx_clip_edge::hard));
    begin_white(c);
    c.renderer.push_clip_rect(clip_of(s, glintfx::gltfx_clip_edge::hard).rect);
    c.renderer.fill_quad(whole(), k_red, layer_of(0));
    c.renderer.pop_clip();
    report(c, "P19: quadro do retangulo termina", close_clean(c).has_value());
    report(c, "P19 forma dura sem giro nem raio igual ao retangulo", shaped == read_image(c));
}

// P20: four different corners, one radius above half the side: the arc of one corner crosses the
// middle of the shape.
void cases_p20_unequal_corners(const cells_context &c) {
    const std::array<radius_pair, 4> one{{{200, 200}, {0, 0}, {0, 0}, {0, 0}}};
    const std::array<radius_pair, 4> four{{{150, 150}, {40, 40}, {60, 60}, {20, 20}}};
    check_hard(c, "P20 um canto maior que meio lado", {60, 20, 200, 200, one});
    check_hard(c, "P20 quatro cantos diferentes", {60.25, 20.25, 200, 200, four});
    check_smooth(c, "P20 quatro cantos diferentes, suave", {60.25, 20.25, 200, 200, four});
}

// P21: the radius ceiling of the public text, 65536 pixels, on the card: the arc crosses the
// window. The flat and the thin ellipse keep a flat arc within half a pixel past the corner's
// centre line, one along a row and the other along a column.
void cases_p21_radius_ceiling(const cells_context &c) {
    constexpr double r = 65536.0;
    const double back = r * (1.0 - std::cos(k_pi / 4.0));
    const oracle_shape circle{160.3 - back, 120.7 - back, 2.0 * r, 2.0 * r, r, r, 0.0};
    const oracle_shape flat{20.25, 40.3, 2.0 * r, 100, r, 2.0, 0.0};
    const oracle_shape thin{20.25, 40.3, 100, 2.0 * r, 2.0, r, 0.0};
    check_hard(c, "P21 circulo no teto, borda dura", circle);
    check_smooth(c, "P21 circulo no teto, borda suave", circle);
    check_hard(c, "P21 elipse no teto por 2, borda dura", flat);
    check_smooth(c, "P21 elipse no teto por 2, borda suave", flat);
    check_hard(c, "P21 elipse de 2 por o teto, borda dura", thin);
    check_smooth(c, "P21 elipse de 2 por o teto, borda suave", thin);
}

// P22: a minor-axis coordinate at round-off level: a flat ellipse turned by a multiple of a
// quarter turn (the leftover of cos and sin is that small), and a centre line a hair past a row of
// pixel centres. The smooth edge showed half covered pixels well inside the shape.
void cases_p22_round_off_on_the_axis(const cells_context &c) {
    const oracle_shape half_turn{20, 100, 281, 5, 140.5, 2.5, k_pi};
    const oracle_shape quarter_turn{20, 100, 281, 5, 140.5, 2.5, k_pi / 2.0};
    const oracle_shape hairline{20, 1.5 + 0x1p-23 - 2.0, 280, 4, 140, 2, 0.0};
    check_smooth(c, "P22 elipse chata a meia volta", half_turn);
    check_smooth(c, "P22 elipse chata a um quarto de volta", quarter_turn);
    check_smooth(c, "P22 linha do centro um fio depois da fileira", hairline);
    check_hard(c, "P22 elipse chata a meia volta, borda dura", half_turn);
}

void run_shape_cases(const cells_context &c) {
    cases_p11_to_p13_and_p18(c);
    cases_p20_unequal_corners(c);
    cases_p21_radius_ceiling(c);
    cases_p22_round_off_on_the_axis(c);
    case_p14_shadows_around_a_shaped_piece(c, glintfx::gltfx_clip_edge::hard,
                                           "P14 sombras, borda dura");
    case_p14_shadows_around_a_shaped_piece(c, glintfx::gltfx_clip_edge::smooth,
                                           "P14 sombras, borda suave");
    case_p15_nested_shapes(c);
    case_p17_texture_under_a_turned_clip(c);
    case_p19_plain_hard_shape_is_the_rect(c);
}

void run_cases(const cells_context &c) {
    case_p1_clip_in_a_corner(c);
    case_p2_two_clips_reverse_layers(c);
    case_p3_shadows_under_disjoint_clips(c);
    case_p4_clip_survives_flush(c);
    case_p5_empty_clip_draws_nothing(c);
    case_p6_adjacent_clips_meet(c);
    case_p7_planted_scissor_has_no_effect(c);
    case_p8_y_flip_on_a_non_square_surface(c);
    case_p9_nested_clip(c);
    case_p10_release_pass_under_a_clip(c);
    run_shape_cases(c);
}

enum class mode_result : std::uint8_t { ran, absent, fatal };

std::optional<glintfx::gltfx_gl_context> open_context(glintfx::gltfx_window &window, bool srgb,
                                                      mode_result &result) {
    const glintfx::gltfx_gfx_option_entry options[] = {
        {.id = glintfx::gltfx_gfx_option::srgb_framebuffer, .value = srgb ? 1 : 0}};
    const glintfx::gltfx_gl_context_desc desc{.options = options, .option_count = 1};
    glintfx::gltfx_rslt<glintfx::gltfx_gl_context> opened =
        glintfx::gltfx_gl_context::open(window, desc);
    if (opened.has_value()) {
        return std::move(opened.value());
    }
    if (srgb && opened.err().code() == glintfx::gltfx_err_code::unsupported &&
        opened.err().rejected_value() == "srgb_framebuffer") {
        (void)std::fprintf(stdout, "draw2d_clip_parity_test: AUSENCIA DECLARADA: "
                                   "srgb_framebuffer=on nao e suportado aqui\n");
        result = mode_result::absent;
        return std::nullopt;
    }
    (void)std::fprintf(stderr,
                       "draw2d_clip_parity_test: FAIL gltfx_gl_context::open(srgb=%d): %s\n",
                       srgb ? 1 : 0, std::string(opened.err().rejected_value()).c_str());
    result = mode_result::fatal;
    return std::nullopt;
}

// The renderer over a current context, the surface size checked, then every case.
mode_result run_with_context(glintfx::gltfx_gl_context &context, bool srgb) {
    gl_api gl;
    if (context.make_current().has_error() || !load_gl(context, gl)) {
        return mode_result::fatal;
    }
    glintfx::gltfx_rslt<glintfx::gltfx_renderer_2d> opened =
        glintfx::gltfx_renderer_2d::open(context, glintfx::gltfx_renderer_2d_desc{});
    if (opened.has_error()) {
        (void)std::fprintf(stderr, "draw2d_clip_parity_test: FAIL renderer_2d::open(srgb=%d)\n",
                           srgb ? 1 : 0);
        return mode_result::fatal;
    }
    glintfx::gltfx_renderer_2d renderer = std::move(opened.value());
    renderer.begin_frame(glintfx::gltfx_frame_2d_desc{});
    (void)renderer.finish_frame();
    gl_int viewport[4] = {0, 0, 0, 0};
    gl.get_integerv(k_gl_viewport, viewport);
    if (viewport[2] < 320 || viewport[3] < 240) {
        (void)std::fprintf(stderr,
                           "draw2d_clip_parity_test: FAIL superficie menor que a geometria\n");
        return mode_result::fatal;
    }
    run_cases(
        cells_context{renderer, context, gl, srgb, viewport[2], viewport[3], srgb ? "on" : "off"});
    return mode_result::ran;
}

mode_result run_mode(glintfx::gltfx_display &display, bool srgb) {
    const glintfx::gltfx_window_desc window_desc{
        .title = "janela de paridade dos recortes",
        .application_id = "org.glintfx.draw2d_clip_parity_test",
        .logical_size = {.width = 320, .height = 240},
    };
    glintfx::gltfx_rslt<glintfx::gltfx_window> window_opened =
        glintfx::gltfx_window::open(display, window_desc);
    if (window_opened.has_error()) {
        (void)std::fprintf(stderr, "draw2d_clip_parity_test: FAIL gltfx_window::open()\n");
        return mode_result::fatal;
    }
    glintfx::gltfx_window window = std::move(window_opened.value());
    mode_result result = mode_result::ran;
    std::optional<glintfx::gltfx_gl_context> context = open_context(window, srgb, result);
    if (!context.has_value()) {
        return result;
    }
    return run_with_context(*context, srgb);
}

int fail(const char *why) {
    (void)std::fprintf(stderr, "draw2d_clip_parity_test: FAIL %s\n", why);
    return EXIT_FAILURE;
}

} // namespace

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
int main() {
    (void)std::setvbuf(stdout, nullptr, _IONBF, 0);
    glintfx::gltfx_rslt<glintfx::gltfx_display> display_opened = glintfx::gltfx_display::open();
    if (display_opened.has_error()) {
        return fail("gltfx_display::open()");
    }
    glintfx::gltfx_display display = std::move(display_opened.value());
    if (run_mode(display, false) != mode_result::ran) {
        return fail("o modo srgb_framebuffer=off (o padrao) tem de rodar em todo driver");
    }
    const mode_result on = run_mode(display, true);
    if (on == mode_result::fatal) {
        return fail(
            "o modo srgb_framebuffer=on falhou por outro motivo que nao a falta de suporte");
    }
    (void)std::fprintf(stdout, "MEASURED draw2d_clip_parity_test.srgb_on_cases_absent=%d\n",
                       on == mode_result::absent ? 1 : 0);
    (void)std::fprintf(stdout, "draw2d_clip_parity_test: %d verificacao(oes), %d reprovada(s)\n",
                       g_cells, g_failures);
    // Piso de varredura nao-vazia (GODS_LAWS.md GL-40): a run that checked nothing is not a pass.
    // Each mode runs 142 checks (22 of the rectangle, 120 of the shapes); the floor is the off
    // mode's count, so a run that lost cases of the only mode it has also fails.
    if (g_cells < 142) {
        return fail("menos verificacoes do que o piso (varredura quebrada)");
    }
    return g_failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
