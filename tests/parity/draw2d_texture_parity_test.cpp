// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include <glintfx/core/atlas_allocator.hpp>
#include <glintfx/core/color.hpp>
#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/core/image_view.hpp>
#include <glintfx/core/quad.hpp>
#include <glintfx/core/rect.hpp>
#include <glintfx/draw2d/frame_2d_report.hpp>
#include <glintfx/draw2d/renderer_2d.hpp>
#include <glintfx/draw2d/texture_2d.hpp>
#include <glintfx/draw2d/texture_2d_desc.hpp>
#include <glintfx/draw2d/texture_atlas.hpp>
#include <glintfx/draw2d/texture_region.hpp>
#include <glintfx/platform/gl/context.hpp>
#include <glintfx/platform/gl/gfx_option.hpp>
#include <glintfx/platform/window/display.hpp>
#include <glintfx/platform/window/window.hpp>

// draw2d_texture_parity_test.cpp - R2D-TEXTURE, fatia T4b-B2 (D-W8-475 a 480): the textured drawing
// of the 2D layer through the PUBLIC API only, READ BACK AS PIXELS from a real surface. ONE file,
// no #if, no harness, the shape of draw2d_parity_test.cpp: the Windows side links it into an
// add_executable() target (tests/CMakeLists.txt, if(WIN32)); the Linux side runs it as a container
// fixture of this exact name, inside a nested compositor (GODS_LAWS.md GL-09), never on the live
// session.
//
// THE CRITERIA ARE FIXED HERE, BEFORE THE DATA EXISTS (GODS_LAWS.md L-43), asserted on both
// systems and in both values of the context option srgb_framebuffer (a declared, counted absence
// where a driver refuses ON, as in draw2d_parity_test.cpp). Every expected value comes from a
// formula written below, never from a reading of this code's own output:
//   - THE FILTER (D-W8-305): a 2 x 1 texture drawn into 200 x 4 pixels starting at x0. The pixel
//     x0 + k samples the texture at t = (k + 0.5) / 100 texels, and the right texel weighs
//     w = t - 0.5 there (0.495 at k = 99, 0.505 at k = 100).
//       * filter_nearest_edge: red | blue, nearest: k = 99 exactly red, k = 100 exactly blue;
//       * filter_linear_srgb_order: black | white, linear: 255 * srgb(w) +- 2 (186.7 at k = 99,
//         188.3 at k = 100), the same in both modes. A driver that converts sRGB AFTER the blend
//         reads about 127 and fails with its GL_RENDERER named;
//       * filter_linear_no_dark_halo: opaque red | transparent, linear, over black, at k = 100:
//         red 255 * (1 - w) = 126.2 +- 2 when the surface does not encode (the program encodes the
//         straight colour and blends encoded values) and 255 * srgb(1 - w) = 186.7 +- 2 when it
//         does; green and blue EXACTLY 0 in both (a straight-alpha texel would leave a dark halo).
//   - THE PROJECTIVE QUADRILATERAL (D-W8-463, D-W8-476): an 8 x 8 checkerboard, nearest, drawn into
//     the trapezoid (20,20) (300,20) (200,220) (120,220). The oracle is the square-to-quadrilateral
//     homography of Heckbert (1989), written here from its equations: for every pixel of an 8-pixel
//     grid whose centre maps, by the INVERSE homography, at least a quarter texel inside a square,
//     the pixel has that square's colour (white or black, exact). Among those pixels, the ones
//     whose AFFINE reading (each of the two triangles interpolated linearly, as a program that
//     ignores q would draw) falls, also a quarter texel inside, in a square of the OTHER colour are
//     counted: at least 10 of them, or the cell does not discriminate and fails.
//   - THE ATTRIBUTE OF q (D-W8-463, D-W8-477): among the program objects alive in the context
//     (names 1 to 4096, glIsProgram), the one with the uniform u_viewport_pixels is the library's;
//     its attribute a_texcoord_q has location 3. A driver may drop an attribute that never reaches
//     the output (location -1), so this is an AUXILIARY lock where the driver does that (llvmpipe
//     does); the trapezoid is the proof on every driver.
//   - THE ORDER (D-W8-13): textures A, B, A on the same layer, overlapping, are painted in that
//     order (the overlap of A and B is B, the overlap of B and the second A is A), and the report
//     says texture_switches 3; a solid piece, a textured one and a solid one say texture_switches 2
//     (D-W8-292: a change to or from no texture counts).
//   - THE MIRRORS (D-W8-297): a 2 x 2 texture red | green over blue | white, nearest, drawn into
//     40 x 40 with each of the four mirrors; the centre of each quarter reads the texel the mirror
//     puts there, exactly.
//   - THE TINT: an opaque white texel tinted white with alpha 0.5, over black: 128 +- 2 when the
//     surface does not encode, 188 +- 2 when it does (the premultiplied edge of
//     draw2d_parity_test).
//   - THE TEXTURED TRIANGLES (R2D-TEXTURE T5, D-W8-678): two indexed triangles of opposite
//     orientations over a 40 x 40 square, reading the whole of the 2 x 2 texture of the mirrors,
//     put each texel in its quarter, exactly, texel (0, 0) at the top left (TT1); one triangle
//     whose three vertices are white with alpha 0.5, over an opaque white texel and black, reads
//     the value of the tint cell, 128 or 188 +- 2 (TT2); a rectangle and a triangle of the same
//     texture, one after the other, read the texture (red, exact) and the report says draw_calls 1
//     and texture_switches 1 (TT3).
//   - THE ATLAS (R2D-TEXTURE T6-B1, texture_atlas.hpp): solid images in a linear atlas, each drawn
//     alone from texture() and region_of(); every pixel whose centre lies in the rectangle is the
//     image's colour EXACTLY (no neighbour's colour, no darker edge): a 4 x 4 red image next to a
//     blue one, margin 1, magnified 1.5 times at (100.3, 50.3), 36 pixels (AT1); 8 x 8 red next to
//     blue, one reduced level, margin 2, minified 0.5 times, 16 pixels (AT2); 8 x 8 red after a
//     1 x 8 blue, two reduced levels, margin 4, minified 0.25 times at (200.45, 50.45), 4 pixels
//     (AT3: without the rounding of the cells to a multiple of 4, a texel of level 2 would hold
//     blue); a 2 x 2 green image in the place of a released 4 x 4 red one, magnified 1.5 times, 9
//     pixels, and the new image in the released place (AT4); and the moves of LIFETIME through the
//     library: a moved-from atlas is not open, its texture() is not open, and add_image(),
//     region_of() and release_slot() are refused as "atlas"; the atlas moved into reads the
//     receipt; one that receives another by assignment refuses the receipt it had as
//     "slot_other_allocator" and reads the other's, and that other is left holding nothing (AT5).
//   - THE IMAGE OF A RECEIPT (R2D-TEXTURE T6-B2, draw_atlas_image() through the library): the four
//     mirrors of the 2 x 2 image, in a cell that does not start at the origin, each quarter exact
//     (AB1); the pixels of the image with no mirror against draw_texture() on atlas.texture() with
//     region_of(): the same, read pixel by pixel (AB2); a default, a released and another atlas's
//     receipt, and a moved-from atlas, each counted by its own reason and painting nothing, and a
//     receipt read by the atlas moved into (AB3); the positions the complaints name, every pixel
//     the image's colour exactly: half a pixel, unscaled, in both filters, a transform that moves
//     by a fraction of a pixel, and one texel stretched 64 times (AB4); two images of one atlas in
//     one draw call with one switch (AB5); the layer, the one above last whichever came first
//     (AB6); the tint, the default one included (AB7); a piece kept before the cell changes shows
//     what is there at the flush, and flush() first keeps what it was (AB8).
// MEASURED, PRINTED, NEVER ASSERTED EQUAL: the value read at k = 100 of filter_linear_srgb_order in
// each mode, and whether the ON mode was absent.
//
// Geometry assumes a scale factor of 1 (both fixtures run at 1). The surface is 320 by 240.

namespace {

using gl_enum = unsigned int;
using gl_uint = unsigned int;
using gl_int = int;
using gl_sizei = int;
using gl_bool = unsigned char;

constexpr gl_enum k_gl_viewport = 0x0BA2;
constexpr gl_enum k_gl_rgba = 0x1908;
constexpr gl_enum k_gl_unsigned_byte = 0x1401;
constexpr gl_enum k_gl_vendor = 0x1F00;
constexpr gl_enum k_gl_renderer = 0x1F01;
constexpr gl_enum k_gl_version = 0x1F02;

// The GL entry points the cells need, resolved through the PUBLIC gltfx_gl_context::proc_address().
struct gl_api {
    void (*get_integerv)(gl_enum, gl_int *) = nullptr;
    void (*read_pixels)(gl_int, gl_int, gl_sizei, gl_sizei, gl_enum, gl_enum, void *) = nullptr;
    void (*finish)() = nullptr;
    const unsigned char *(*get_string)(gl_enum) = nullptr;
    gl_bool (*is_program)(gl_uint) = nullptr;
    gl_int (*get_attrib_location)(gl_uint, const char *) = nullptr;
    gl_int (*get_uniform_location)(gl_uint, const char *) = nullptr;
};

template <typename F> bool resolve(glintfx::gltfx_gl_context &context, const char *name, F &out) {
    void *address = context.proc_address(name);
    if (address == nullptr) {
        (void)std::fprintf(
            stderr, "draw2d_texture_parity_test: FAIL %s nao resolvido pelo contexto\n", name);
        return false;
    }
    out = reinterpret_cast<F>(address);
    return true;
}

bool load_gl(glintfx::gltfx_gl_context &context, gl_api &gl) {
    return resolve(context, "glGetIntegerv", gl.get_integerv) &&
           resolve(context, "glReadPixels", gl.read_pixels) &&
           resolve(context, "glFinish", gl.finish) &&
           resolve(context, "glGetString", gl.get_string) &&
           resolve(context, "glIsProgram", gl.is_program) &&
           resolve(context, "glGetAttribLocation", gl.get_attrib_location) &&
           resolve(context, "glGetUniformLocation", gl.get_uniform_location);
}

struct pixel {
    int red = 0;
    int green = 0;
    int blue = 0;
};

// Everything one cell needs: the renderer under test, the GL entry points, the mode of the surface
// and its height (glReadPixels counts rows from the BOTTOM, the drawing from the TOP).
struct cells_context {
    glintfx::gltfx_renderer_2d &renderer;
    const gl_api &gl;
    bool srgb = false;
    int height = 0;
    const char *mode = ""; // "off" or "on", for the messages
};

int g_cells = 0;
int g_failures = 0;

void report(const cells_context &c, const char *cell, bool ok, const std::string &detail = {}) {
    ++g_cells;
    if (!ok) {
        ++g_failures;
        (void)std::fprintf(stderr, "draw2d_texture_parity_test: FAIL [srgb=%s] %s %s\n", c.mode,
                           cell, detail.c_str());
    } else if (!detail.empty()) {
        // GL-40: a passing cell says what it read (the counts), so an empty scan cannot pass
        // silently.
        (void)std::fprintf(stdout, "draw2d_texture_parity_test: ok [srgb=%s] %s %s\n", c.mode, cell,
                           detail.c_str());
    }
}

pixel read_at(const cells_context &c, int x, int y) {
    unsigned char rgba[4] = {0, 0, 0, 0};
    c.gl.read_pixels(x, c.height - 1 - y, 1, 1, k_gl_rgba, k_gl_unsigned_byte, rgba);
    return pixel{rgba[0], rgba[1], rgba[2]};
}

// The pixels of a rectangle at (x0, y0) of the given size, row by row, read back from the surface.
std::vector<pixel> read_block(const cells_context &c, int x0, int y0, double width, double height) {
    std::vector<pixel> out;
    for (int y = 0; y < static_cast<int>(height); ++y) {
        for (int x = 0; x < static_cast<int>(width); ++x) {
            out.push_back(read_at(c, x0 + x, y0 + y));
        }
    }
    return out;
}

std::string text_of(pixel p) {
    return "lido (" + std::to_string(p.red) + "," + std::to_string(p.green) + "," +
           std::to_string(p.blue) + ")";
}

bool is_exact(pixel p, int red, int green, int blue) {
    return p.red == red && p.green == green && p.blue == blue;
}

bool within(int got, double want, double tolerance) {
    return static_cast<double>(got) >= want - tolerance &&
           static_cast<double>(got) <= want + tolerance;
}

std::string code_name(const glintfx::gltfx_err &error) {
    return std::string(glintfx::gltfx_err_code_name(error.code()));
}

int fail(const char *what) {
    (void)std::fprintf(stderr, "draw2d_texture_parity_test: FAIL %s\n", what);
    return EXIT_FAILURE;
}

// The sRGB encoding of IEC 61966-2-1, as a fraction (0 to 1): the expected values are computed with
// it here, never read from the library.
double srgb_encode(double linear) {
    return linear <= 0.0031308 ? 12.92 * linear : 1.055 * std::pow(linear, 1.0 / 2.4) - 0.055;
}

glintfx::gltfx_rect_world rect(double x, double y, double width, double height) {
    return glintfx::gltfx_rect_world{{x, y}, {width, height}};
}

// ---------------------------------------------------------------------------------------------------------
// Textures, made through the public create_texture() from straight sRGB bytes.
// ---------------------------------------------------------------------------------------------------------
using rgba = std::array<std::uint8_t, 4>;

constexpr rgba k_px_red{255, 0, 0, 255};
constexpr rgba k_px_green{0, 255, 0, 255};
constexpr rgba k_px_blue{0, 0, 255, 255};
constexpr rgba k_px_white{255, 255, 255, 255};
constexpr rgba k_px_black{0, 0, 0, 255};
constexpr rgba k_px_clear{0, 0, 0, 0};

std::optional<glintfx::gltfx_texture_2d> make_texture(const cells_context &c, std::uint32_t width,
                                                      std::uint32_t height,
                                                      const std::vector<rgba> &texels,
                                                      glintfx::gltfx_texture_filter filter,
                                                      std::uint32_t mipmap_levels = 0) {
    std::vector<std::byte> bytes;
    bytes.reserve(texels.size() * 4);
    for (const rgba &texel : texels) {
        for (const std::uint8_t channel : texel) {
            bytes.push_back(static_cast<std::byte>(channel));
        }
    }
    const glintfx::gltfx_image_view image{.pixels = bytes,
                                          .width = width,
                                          .height = height,
                                          .bytes_per_row = static_cast<std::size_t>(width) * 4,
                                          .pixel_format =
                                              glintfx::gltfx_pixel_format::rgba8_srgb_straight};
    glintfx::gltfx_texture_2d_desc desc;
    desc.filter = filter;
    desc.mipmap_levels = mipmap_levels;
    glintfx::gltfx_rslt<glintfx::gltfx_texture_2d> made = c.renderer.create_texture(image, desc);
    if (made.has_error()) {
        report(c, "create_texture da celula", false, code_name(made.err()));
        return std::nullopt;
    }
    return std::move(made.value());
}

glintfx::gltfx_texture_paint
whole(std::uint32_t width, std::uint32_t height,
      glintfx::gltfx_texture_mirror mirror = glintfx::gltfx_texture_mirror::none,
      glintfx::gltfx_rgba tint = {1.0F, 1.0F, 1.0F, 1.0F}) {
    return glintfx::gltfx_texture_paint{
        glintfx::gltfx_texture_region{
            glintfx::gltfx_rect_texel{{0.0, 0.0},
                                      {static_cast<double>(width), static_cast<double>(height)}},
            mirror},
        tint};
}

// One textured rectangle alone in a frame cleared to black; the frame's report.
std::optional<glintfx::gltfx_frame_2d_report> draw_alone(const cells_context &c,
                                                         const glintfx::gltfx_texture_2d &texture,
                                                         const glintfx::gltfx_texture_paint &paint,
                                                         const glintfx::gltfx_rect_world &where) {
    c.renderer.begin_frame(
        glintfx::gltfx_frame_2d_desc{.clear_color = glintfx::gltfx_rgba{0.0F, 0.0F, 0.0F, 1.0F}});
    c.renderer.draw_texture(texture, paint, where);
    const auto finished = c.renderer.finish_frame();
    c.gl.finish();
    if (finished.has_error()) {
        return std::nullopt;
    }
    return finished.value();
}

// ---------------------------------------------------------------------------------------------------------
// D-W8-305: the three filter cells.
// ---------------------------------------------------------------------------------------------------------
constexpr int k_filter_x0 = 60;
constexpr int k_filter_y0 = 40;

// The weight of the RIGHT texel at the pixel x0 + k (see the header).
double right_weight(int k) { return (static_cast<double>(k) + 0.5) / 100.0 - 0.5; }

void cell_filter_nearest_edge(const cells_context &c) {
    const auto texture =
        make_texture(c, 2, 1, {k_px_red, k_px_blue}, glintfx::gltfx_texture_filter::nearest);
    if (!texture.has_value()) {
        return;
    }
    const auto drawn = draw_alone(c, *texture, whole(2, 1), rect(k_filter_x0, k_filter_y0, 200, 4));
    report(c, "F1 filter_nearest_edge: o quadro termina com valor", drawn.has_value());
    const pixel left = read_at(c, k_filter_x0 + 99, k_filter_y0 + 1);
    const pixel right = read_at(c, k_filter_x0 + 100, k_filter_y0 + 1);
    report(c, "F1 filter_nearest_edge: k = 99 vermelho exato", is_exact(left, 255, 0, 0),
           text_of(left));
    report(c, "F1 filter_nearest_edge: k = 100 azul exato", is_exact(right, 0, 0, 255),
           text_of(right));
}

void cell_filter_linear_srgb_order(const cells_context &c) {
    const auto texture =
        make_texture(c, 2, 1, {k_px_black, k_px_white}, glintfx::gltfx_texture_filter::linear);
    if (!texture.has_value()) {
        return;
    }
    const auto drawn = draw_alone(c, *texture, whole(2, 1), rect(k_filter_x0, k_filter_y0, 200, 4));
    report(c, "F2 filter_linear_srgb_order: o quadro termina com valor", drawn.has_value());
    const char *driver = reinterpret_cast<const char *>(c.gl.get_string(k_gl_renderer));
    const std::string named =
        std::string("(o driver converte sRGB depois do filtro? GL_RENDERER: ") +
        (driver != nullptr ? driver : "?") + ")";
    for (const int k : {99, 100}) {
        const pixel got = read_at(c, k_filter_x0 + k, k_filter_y0 + 1);
        const double want = 255.0 * srgb_encode(right_weight(k));
        const bool ok = within(got.red, want, 2.0) && within(got.green, want, 2.0) &&
                        within(got.blue, want, 2.0);
        const std::string what = "F2 filter_linear_srgb_order em k = " + std::to_string(k);
        report(c, what.c_str(), ok,
               text_of(got) + " esperado " + std::to_string(want) + " +-2 " + named);
        if (k == 100) {
            (void)std::fprintf(
                stdout, "MEASURED draw2d_texture_parity_test.srgb_filter_midpoint_srgb_%s=%d\n",
                c.mode, got.red);
        }
    }
}

// ---------------------------------------------------------------------------------------------------------
// R2D-TEXTURE-FILTER-PIXELART (D-WP1-0261): the pixel_art cells. The phrases they prove are in
// texture_2d_desc.hpp; a phrase with no cell here is not written there.
// ---------------------------------------------------------------------------------------------------------
constexpr int k_pa_x0 = 20;
constexpr int k_pa_y0 = 20;

constexpr int k_pa_side = 4;
// The 4 x 4 checkerboard of the pixel_art cells: 16 distinct colours, the red step names the
// column and the green step names the row, so a seam across a row changes only red and a seam
// down a column changes only green.
[[nodiscard]] std::vector<rgba> pixel_art_checker() {
    std::vector<rgba> texels;
    for (int row = 0; row < k_pa_side; ++row) {
        for (int column = 0; column < k_pa_side; ++column) {
            texels.push_back(rgba{static_cast<std::uint8_t>(32 + 64 * column),
                                  static_cast<std::uint8_t>(32 + 64 * row), 128, 255});
        }
    }
    return texels;
}

// Phrase 2: the centre of each block has the colour of its texel, at scales 2, 2.5 and 3.7, with
// and without reduced levels.
void cell_pixel_art_block_centres(const cells_context &c) {
    const std::vector<rgba> texels = pixel_art_checker();
    std::size_t blocks = 0;
    for (const std::uint32_t levels : {0U, glintfx::gltfx_all_mipmap_levels}) {
        for (const double scale : {2.0, 2.5, 3.7}) {
            const auto texture =
                make_texture(c, 4, 4, texels, glintfx::gltfx_texture_filter::pixel_art, levels);
            std::optional<glintfx::gltfx_frame_2d_report> drawn;
            if (texture.has_value()) {
                drawn = draw_alone(c, *texture, whole(4, 4),
                                   rect(k_pa_x0, k_pa_y0, 4.0 * scale, 4.0 * scale));
            }
            report(c, "PA2 block_centres: a textura e o quadro existem", drawn.has_value());
            if (!drawn.has_value()) {
                continue; // the count below comes out short and fails
            }
            for (int row = 0; row < k_pa_side; ++row) {
                for (int column = 0; column < k_pa_side; ++column) {
                    const int x = static_cast<int>(std::floor(k_pa_x0 + scale * (column + 0.5)));
                    const int y = static_cast<int>(std::floor(k_pa_y0 + scale * (row + 0.5)));
                    const pixel got = read_at(c, x, y);
                    const rgba want =
                        texels[static_cast<std::size_t>(row) * static_cast<std::size_t>(k_pa_side) +
                               static_cast<std::size_t>(column)];
                    const bool ok = within(got.red, want[0], 1.0) &&
                                    within(got.green, want[1], 1.0) &&
                                    within(got.blue, want[2], 1.0);
                    blocks += ok ? 1U : 0U;
                    report(c, "PA2 block_centres: centro do bloco = cor do texel", ok,
                           "escala " + std::to_string(scale) + " niveis " + std::to_string(levels) +
                               " bloco " + std::to_string(row) + "," + std::to_string(column) +
                               " " + text_of(got));
                }
            }
        }
    }
    (void)std::fprintf(stdout, "MEASURED draw2d_texture_parity_test.pixel_art_blocks_checked=%zu\n",
                       blocks);
    // 16 blocks x 3 scales x 2 level settings, in each sRGB mode.
    report(c, "PA2 block_centres: 96 blocos certos", blocks == 96U, std::to_string(blocks));
}

struct seam_tally {
    std::size_t seams = 0;
    std::size_t pure = 0;
    std::size_t strict = 0;
};

// One line of the checkerboard: across (along x, at texel row `line`) or down (along y, at texel
// column `line`). t is the texel coordinate of a pixel centre, `seam` the nearest inner seam (1, 2
// or 3) and s the distance to it in screen pixels. Out of the band (s >= 0.5) the pixel is its own
// texel; in it, each channel lies between the two texels, and at s <= 0.25 the channel that
// changes lies strictly between them. A seam counts when a right pure pixel was read on BOTH sides.
void check_seam_line(const cells_context &c, const std::vector<rgba> &texels, double scale,
                     int line, bool across, const std::string &where, seam_tally &tally) {
    const int fixed =
        static_cast<int>(std::floor((across ? k_pa_y0 : k_pa_x0) + scale * (line + 0.5)));
    const std::size_t channel = across ? 0U : 1U;
    const auto texel_at = [&](int along) {
        return texels[static_cast<std::size_t>(across ? line * k_pa_side + along
                                                      : along * k_pa_side + line)];
    };
    std::array<bool, 3> before{};
    std::array<bool, 3> after{};
    for (int p = 0; p + 0.5 < 4.0 * scale; ++p) {
        const double t = (p + 0.5) / scale;
        const int texel = std::min(k_pa_side - 1, static_cast<int>(std::floor(t)));
        const int seam = std::clamp(static_cast<int>(std::lround(t)), 1, k_pa_side - 1);
        const double s = std::fabs(t - seam) * scale;
        const pixel got = across ? read_at(c, k_pa_x0 + p, fixed) : read_at(c, fixed, k_pa_y0 + p);
        const std::array<int, 3> value{got.red, got.green, got.blue};
        const std::string detail = where + " p " + std::to_string(p) + " " + text_of(got);
        if (s >= 0.5 - 1e-6) {
            const rgba own = texel_at(texel);
            const bool ok = within(got.red, own[0], 1.0) && within(got.green, own[1], 1.0) &&
                            within(got.blue, own[2], 1.0);
            report(c, "PA3 seam_band: pixel fora da faixa e puro", ok, detail);
            tally.pure += ok ? 1U : 0U;
            if (ok && s < 1.5) {
                (t < seam ? before : after)[static_cast<std::size_t>(seam - 1)] = true;
            }
            continue;
        }
        const rgba a = texel_at(seam - 1);
        const rgba b = texel_at(seam);
        bool ok = true;
        for (std::size_t k = 0; k < 3; ++k) {
            const int low = std::min<int>(a[k], b[k]);
            const int high = std::max<int>(a[k], b[k]);
            ok = ok && value[k] >= low - 1 && value[k] <= high + 1;
        }
        if (s <= 0.25) {
            const int low = std::min<int>(a[channel], b[channel]);
            const int high = std::max<int>(a[channel], b[channel]);
            ok = ok && value[channel] > low + 1 && value[channel] < high - 1;
            tally.strict += ok ? 1U : 0U;
        }
        report(c, "PA3 seam_band: pixel da faixa entre as duas cores", ok, detail);
    }
    for (std::size_t k = 0; k < 3; ++k) {
        tally.seams += before[k] && after[k] ? 1U : 0U;
    }
}

// The band of the first bullet of the pixel_art comment: a 4 x 4 checkerboard at 2, 2.5 and 3.7,
// with and without reduced levels.
void cell_pixel_art_seam_band(const cells_context &c) {
    const std::vector<rgba> texels = pixel_art_checker();
    seam_tally tally;
    for (const std::uint32_t levels : {0U, glintfx::gltfx_all_mipmap_levels}) {
        for (const double scale : {2.0, 2.5, 3.7}) {
            const auto texture =
                make_texture(c, 4, 4, texels, glintfx::gltfx_texture_filter::pixel_art, levels);
            std::optional<glintfx::gltfx_frame_2d_report> drawn;
            if (texture.has_value()) {
                drawn = draw_alone(c, *texture, whole(4, 4),
                                   rect(k_pa_x0, k_pa_y0, 4.0 * scale, 4.0 * scale));
            }
            report(c, "PA3 seam_band: a textura e o quadro existem", drawn.has_value());
            if (!drawn.has_value()) {
                continue; // the counts below come out short and fail
            }
            for (int line = 0; line < k_pa_side; ++line) {
                const std::string where = "escala " + std::to_string(scale) + " niveis " +
                                          std::to_string(levels) + " linha " + std::to_string(line);
                check_seam_line(c, texels, scale, line, true, where + " atravessa", tally);
                check_seam_line(c, texels, scale, line, false, where + " desce", tally);
            }
        }
    }
    (void)std::fprintf(stdout, "MEASURED draw2d_texture_parity_test.pixel_art_seams_checked=%zu\n",
                       tally.seams);
    (void)std::fprintf(stdout, "MEASURED draw2d_texture_parity_test.pixel_art_pure_pixels=%zu\n",
                       tally.pure);
    (void)std::fprintf(stdout,
                       "MEASURED draw2d_texture_parity_test.pixel_art_band_pixels_strict=%zu\n",
                       tally.strict);
    // 8 lines x 3 seams x 3 scales x 2 level settings, in each sRGB mode.
    report(c, "PA3 seam_band: 144 juntas com os dois lados puros", tally.seams == 144U,
           std::to_string(tally.seams));
    report(c, "PA3 seam_band: algum pixel puro", tally.pure > 0U, std::to_string(tally.pure));
    report(c, "PA3 seam_band: algum pixel da faixa estritamente entre", tally.strict > 0U,
           std::to_string(tally.strict));
}

// Phrase 4: at a whole factor, aligned to the screen pixel grid, pixel_art is nearest, byte by
// byte. Every whole factor the ordem PA4 names, and a 3 x 2 texture (not a power of two): the
// ramp edge falls on a pixel centre for each whole factor, so each one is a case of its own.
void cell_pixel_art_integer_equals_nearest(const cells_context &c) {
    struct integer_case {
        std::uint32_t width{};
        std::uint32_t height{};
        std::vector<rgba> texels;
    };
    const std::vector<integer_case> cases{
        {4,
         2,
         {k_px_red, k_px_green, k_px_blue, k_px_white, k_px_black, k_px_blue, k_px_green,
          k_px_red}},
        {3, 2, {k_px_red, k_px_blue, k_px_white, k_px_green, k_px_black, k_px_red}},
    };
    for (const integer_case &tc : cases) {
        for (const std::uint32_t levels : {0U, glintfx::gltfx_all_mipmap_levels}) {
            for (const int factor : {1, 2, 3, 4, 5, 8}) {
                const auto pixel_art =
                    make_texture(c, tc.width, tc.height, tc.texels,
                                 glintfx::gltfx_texture_filter::pixel_art, levels);
                const auto nearest = make_texture(c, tc.width, tc.height, tc.texels,
                                                  glintfx::gltfx_texture_filter::nearest, levels);
                if (!pixel_art.has_value() || !nearest.has_value()) {
                    return;
                }
                const double w = static_cast<double>(tc.width) * factor;
                const double h = static_cast<double>(tc.height) * factor;
                const auto a = draw_alone(c, *pixel_art, whole(tc.width, tc.height),
                                          rect(k_pa_x0, k_pa_y0, w, h));
                report(c, "PA4 integer: o quadro pixel_art termina", a.has_value());
                const std::vector<pixel> got = read_block(c, k_pa_x0, k_pa_y0, w, h);
                const auto b = draw_alone(c, *nearest, whole(tc.width, tc.height),
                                          rect(k_pa_x0, k_pa_y0, w, h));
                report(c, "PA4 integer: o quadro nearest termina", b.has_value());
                const std::vector<pixel> want = read_block(c, k_pa_x0, k_pa_y0, w, h);
                std::size_t equal = 0;
                for (std::size_t i = 0; i < got.size() && i < want.size(); ++i) {
                    equal += is_exact(got[i], want[i].red, want[i].green, want[i].blue) ? 1 : 0;
                }
                report(c, "PA4 integer: pixel_art igual a nearest, byte a byte",
                       !got.empty() && got.size() == want.size() && equal == want.size(),
                       "textura " + std::to_string(tc.width) + "x" + std::to_string(tc.height) +
                           " fator " + std::to_string(factor) + " niveis " +
                           std::to_string(levels) + " iguais " + std::to_string(equal) + " de " +
                           std::to_string(want.size()));
            }
        }
    }
}

// Ordem PA4, emenda 1 (b): at factor 1, aligned to the pixel grid, the linear filter is nearest,
// byte by byte. The pixel_art cell at factor 1 is sampled as linear is, so its exactness depends on
// the same condition: the interpolated coordinate lands on the texel centre precisely enough. This
// cell proves that condition on every leg of the CI, with no pixel_art in it.
void cell_linear_integer_one_equals_nearest(const cells_context &c) {
    struct linear_case {
        std::uint32_t width{};
        std::uint32_t height{};
        std::vector<rgba> texels;
    };
    const std::vector<linear_case> cases{
        {4,
         2,
         {k_px_red, k_px_green, k_px_blue, k_px_white, k_px_black, k_px_blue, k_px_green,
          k_px_red}},
        {3, 2, {k_px_red, k_px_blue, k_px_white, k_px_green, k_px_black, k_px_red}},
    };
    for (const linear_case &tc : cases) {
        for (const std::uint32_t levels : {0U, glintfx::gltfx_all_mipmap_levels}) {
            const auto linear = make_texture(c, tc.width, tc.height, tc.texels,
                                             glintfx::gltfx_texture_filter::linear, levels);
            const auto nearest = make_texture(c, tc.width, tc.height, tc.texels,
                                              glintfx::gltfx_texture_filter::nearest, levels);
            if (!linear.has_value() || !nearest.has_value()) {
                return;
            }
            const double w = static_cast<double>(tc.width);
            const double h = static_cast<double>(tc.height);
            const auto a =
                draw_alone(c, *linear, whole(tc.width, tc.height), rect(k_pa_x0, k_pa_y0, w, h));
            report(c, "LN1 linear integer one: o quadro linear termina", a.has_value());
            const std::vector<pixel> got = read_block(c, k_pa_x0, k_pa_y0, w, h);
            const auto b =
                draw_alone(c, *nearest, whole(tc.width, tc.height), rect(k_pa_x0, k_pa_y0, w, h));
            report(c, "LN1 linear integer one: o quadro nearest termina", b.has_value());
            const std::vector<pixel> want = read_block(c, k_pa_x0, k_pa_y0, w, h);
            std::size_t equal = 0;
            for (std::size_t i = 0; i < got.size() && i < want.size(); ++i) {
                equal += is_exact(got[i], want[i].red, want[i].green, want[i].blue) ? 1 : 0;
            }
            report(c, "LN1 linear integer one: linear igual a nearest, byte a byte",
                   !got.empty() && got.size() == want.size() && equal == want.size(),
                   "textura " + std::to_string(tc.width) + "x" + std::to_string(tc.height) +
                       " niveis " + std::to_string(levels) + " iguais " + std::to_string(equal) +
                       " de " + std::to_string(want.size()));
        }
    }
}

// Phrase 5: magnified by 1 or drawn at 0.5, with and without reduced levels, pixel_art is linear.
void cell_pixel_art_matches_linear_when_not_magnified(const cells_context &c) {
    std::vector<rgba> texels;
    for (std::uint8_t y = 0; y < 8; ++y) {
        for (std::uint8_t x = 0; x < 8; ++x) {
            texels.push_back(rgba{static_cast<std::uint8_t>(x * 32),
                                  static_cast<std::uint8_t>(y * 32),
                                  static_cast<std::uint8_t>((x + y) * 16), 255});
        }
    }
    for (const std::uint32_t levels : {0U, glintfx::gltfx_all_mipmap_levels}) {
        for (const double scale : {1.0, 0.5}) {
            const auto pixel_art =
                make_texture(c, 8, 8, texels, glintfx::gltfx_texture_filter::pixel_art, levels);
            const auto linear =
                make_texture(c, 8, 8, texels, glintfx::gltfx_texture_filter::linear, levels);
            if (!pixel_art.has_value() || !linear.has_value()) {
                return;
            }
            const double side = 8.0 * scale;
            draw_alone(c, *pixel_art, whole(8, 8), rect(k_pa_x0, k_pa_y0, side, side));
            const std::vector<pixel> got = read_block(c, k_pa_x0, k_pa_y0, side, side);
            draw_alone(c, *linear, whole(8, 8), rect(k_pa_x0, k_pa_y0, side, side));
            const std::vector<pixel> want = read_block(c, k_pa_x0, k_pa_y0, side, side);
            std::size_t close = 0;
            for (std::size_t i = 0; i < got.size() && i < want.size(); ++i) {
                close += within(got[i].red, want[i].red, 1.0) &&
                                 within(got[i].green, want[i].green, 1.0) &&
                                 within(got[i].blue, want[i].blue, 1.0)
                             ? 1
                             : 0;
            }
            report(c, "PA5 linear: pixel_art igual a linear, passo de 8 bits",
                   got.size() == want.size() && close == want.size(),
                   "escala " + std::to_string(scale) + " niveis " + std::to_string(levels) +
                       " iguais " + std::to_string(close));
        }
    }
}

void cell_filter_linear_no_dark_halo(const cells_context &c) {
    const auto texture =
        make_texture(c, 2, 1, {k_px_red, k_px_clear}, glintfx::gltfx_texture_filter::linear);
    if (!texture.has_value()) {
        return;
    }
    const auto drawn = draw_alone(c, *texture, whole(2, 1), rect(k_filter_x0, k_filter_y0, 200, 4));
    report(c, "F3 filter_linear_no_dark_halo: o quadro termina com valor", drawn.has_value());
    const double red_weight = 1.0 - right_weight(100);
    const double want = c.srgb ? 255.0 * srgb_encode(red_weight) : 255.0 * red_weight;
    const pixel got = read_at(c, k_filter_x0 + 100, k_filter_y0 + 1);
    report(c, "F3 filter_linear_no_dark_halo: vermelho em k = 100", within(got.red, want, 2.0),
           text_of(got) + " esperado " + std::to_string(want) + " +-2");
    report(c, "F3 filter_linear_no_dark_halo: verde e azul exatamente 0",
           got.green == 0 && got.blue == 0, text_of(got));
}

// ---------------------------------------------------------------------------------------------------------
// D-W8-463, D-W8-476: the checkered trapezoid, against the homography of Heckbert (1989).
// ---------------------------------------------------------------------------------------------------------
struct point {
    double x = 0.0;
    double y = 0.0;
};

constexpr std::array<point, 4> k_trapezoid{
    {{20.0, 20.0}, {300.0, 20.0}, {200.0, 220.0}, {120.0, 220.0}}};
constexpr int k_checker = 8;
constexpr double k_margin = 0.25;    // texels from the edge of a square
constexpr int k_grid = 8;            // pixels between two probes
constexpr int k_discriminating = 10; // the floor of probes the affine drawing would get wrong

// The square-to-quadrilateral homography, corner 0 at (0,0), 1 at (1,0), 2 at (1,1), 3 at (0,1),
// as the 3 x 3 matrix [a b c; d e f; g h 1]; and its inverse, by the adjugate.
using matrix3 = std::array<std::array<double, 3>, 3>;

matrix3 square_to_quad(const std::array<point, 4> &p) {
    const double dx1 = p[1].x - p[2].x;
    const double dx2 = p[3].x - p[2].x;
    const double dx3 = p[0].x - p[1].x + p[2].x - p[3].x;
    const double dy1 = p[1].y - p[2].y;
    const double dy2 = p[3].y - p[2].y;
    const double dy3 = p[0].y - p[1].y + p[2].y - p[3].y;
    const double den = dx1 * dy2 - dx2 * dy1;
    const double g = (dx3 * dy2 - dx2 * dy3) / den;
    const double h = (dx1 * dy3 - dx3 * dy1) / den;
    return matrix3{{{p[1].x - p[0].x + g * p[1].x, p[3].x - p[0].x + h * p[3].x, p[0].x},
                    {p[1].y - p[0].y + g * p[1].y, p[3].y - p[0].y + h * p[3].y, p[0].y},
                    {g, h, 1.0}}};
}

matrix3 adjugate(const matrix3 &m) {
    return matrix3{{{m[1][1] * m[2][2] - m[1][2] * m[2][1], m[0][2] * m[2][1] - m[0][1] * m[2][2],
                     m[0][1] * m[1][2] - m[0][2] * m[1][1]},
                    {m[1][2] * m[2][0] - m[1][0] * m[2][2], m[0][0] * m[2][2] - m[0][2] * m[2][0],
                     m[0][2] * m[1][0] - m[0][0] * m[1][2]},
                    {m[1][0] * m[2][1] - m[1][1] * m[2][0], m[0][1] * m[2][0] - m[0][0] * m[2][1],
                     m[0][0] * m[1][1] - m[0][1] * m[1][0]}}};
}

point apply(const matrix3 &m, point p) {
    const double w = m[2][0] * p.x + m[2][1] * p.y + m[2][2];
    return point{(m[0][0] * p.x + m[0][1] * p.y + m[0][2]) / w,
                 (m[1][0] * p.x + m[1][1] * p.y + m[1][2]) / w};
}

// The texture coordinate of `p` as a program that ignores q draws it: linear over the triangle
// (0,1,2) or (0,2,3), the frozen diagonal. No value outside both.
std::optional<point> affine_reading(const std::array<point, 4> &q, point p) {
    constexpr std::array<point, 4> roles{{{0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}}};
    constexpr std::array<std::array<int, 3>, 2> triangles{{{0, 1, 2}, {0, 2, 3}}};
    for (const auto &t : triangles) {
        const point a = q[static_cast<std::size_t>(t[0])];
        const point b = q[static_cast<std::size_t>(t[1])];
        const point d = q[static_cast<std::size_t>(t[2])];
        const double det = (b.y - d.y) * (a.x - d.x) + (d.x - b.x) * (a.y - d.y);
        const double l0 = ((b.y - d.y) * (p.x - d.x) + (d.x - b.x) * (p.y - d.y)) / det;
        const double l1 = ((d.y - a.y) * (p.x - d.x) + (a.x - d.x) * (p.y - d.y)) / det;
        const double l2 = 1.0 - l0 - l1;
        if (l0 >= 0.0 && l1 >= 0.0 && l2 >= 0.0) {
            const point ra = roles[static_cast<std::size_t>(t[0])];
            const point rb = roles[static_cast<std::size_t>(t[1])];
            const point rd = roles[static_cast<std::size_t>(t[2])];
            return point{l0 * ra.x + l1 * rb.x + l2 * rd.x, l0 * ra.y + l1 * rb.y + l2 * rd.y};
        }
    }
    return std::nullopt;
}

// The square a texture coordinate falls in, when it is at least k_margin texels inside it.
struct square {
    int column = 0;
    int row = 0;
};

std::optional<square> square_inside(point uv) {
    const double tu = uv.x * k_checker;
    const double tv = uv.y * k_checker;
    if (!(tu > 0.0 && tu < k_checker && tv > 0.0 && tv < k_checker)) {
        return std::nullopt;
    }
    const double column = std::floor(tu);
    const double row = std::floor(tv);
    const double edge =
        std::fmin(std::fmin(tu - column, column + 1.0 - tu), std::fmin(tv - row, row + 1.0 - tv));
    if (edge < k_margin) {
        return std::nullopt;
    }
    return square{static_cast<int>(column), static_cast<int>(row)};
}

bool is_white(square s) { return (s.column + s.row) % 2 == 0; }

std::vector<rgba> checkerboard() {
    std::vector<rgba> texels;
    for (int row = 0; row < k_checker; ++row) {
        for (int column = 0; column < k_checker; ++column) {
            texels.push_back(is_white(square{column, row}) ? k_px_white : k_px_black);
        }
    }
    return texels;
}

void cell_projective_trapezoid(const cells_context &c) {
    const auto texture = make_texture(c, k_checker, k_checker, checkerboard(),
                                      glintfx::gltfx_texture_filter::nearest);
    if (!texture.has_value()) {
        return;
    }
    c.renderer.begin_frame(
        glintfx::gltfx_frame_2d_desc{.clear_color = glintfx::gltfx_rgba{1.0F, 0.0F, 0.0F, 1.0F}});
    c.renderer.draw_texture_quad(*texture, whole(k_checker, k_checker),
                                 glintfx::gltfx_quad_world{{k_trapezoid[0].x, k_trapezoid[0].y},
                                                           {k_trapezoid[1].x, k_trapezoid[1].y},
                                                           {k_trapezoid[2].x, k_trapezoid[2].y},
                                                           {k_trapezoid[3].x, k_trapezoid[3].y}});
    const auto finished = c.renderer.finish_frame();
    c.gl.finish();
    report(c, "K1 trapezio: o quadro termina com valor", finished.has_value());
    const matrix3 inverse = adjugate(square_to_quad(k_trapezoid));
    int checked = 0;
    int wrong = 0;
    int discriminating = 0;
    for (int y = 0; y < 240; y += k_grid) {
        for (int x = 0; x < 320; x += k_grid) {
            const point centre{x + 0.5, y + 0.5};
            const std::optional<point> affine = affine_reading(k_trapezoid, centre);
            const std::optional<square> projective = square_inside(apply(inverse, centre));
            if (!affine.has_value() || !projective.has_value()) {
                continue;
            }
            ++checked;
            const int want = is_white(*projective) ? 255 : 0;
            if (!is_exact(read_at(c, x, y), want, want, want)) {
                ++wrong;
                (void)std::fprintf(stderr,
                                   "draw2d_texture_parity_test: [srgb=%s] K1 pixel (%d,%d) %s, "
                                   "esperado %d\n",
                                   c.mode, x, y, text_of(read_at(c, x, y)).c_str(), want);
            }
            const std::optional<square> affine_square = square_inside(*affine);
            if (affine_square.has_value() && is_white(*affine_square) != is_white(*projective)) {
                ++discriminating;
            }
        }
    }
    (void)std::fprintf(stdout,
                       "draw2d_texture_parity_test: [srgb=%s] K1 trapezio sondas=%d erradas=%d "
                       "que_o_afim_erra=%d\n",
                       c.mode, checked, wrong, discriminating);
    report(c, "K1 trapezio: toda sonda tem a cor da homografia", checked > 0 && wrong == 0);
    report(c, "K1 trapezio: sondas que o desenho afim erraria >= 10",
           discriminating >= k_discriminating, std::to_string(discriminating));
}

// D-W8-463 (2), D-W8-477: every program of the library, found among the live program objects by its
// uniform u_viewport_pixels, keeps the attribute a_texcoord_q at location 3. The library has two
// programs: the common one, the frame variant (A13 of the N5a order), and since R2D-CLIP-SHAPE F3 a
// clip variant of each (two more, four in all). The check reads EACH one, not only the last found
// (errata of the N5a verdict, K2-N5a).
void cell_attribute_of_q(const cells_context &c) {
    int programs = 0;
    int library = 0;
    int at_three = 0;
    for (gl_uint name = 1; name <= 4096; ++name) {
        if (c.gl.is_program(name) == 0) {
            continue;
        }
        ++programs;
        if (c.gl.get_uniform_location(name, "u_viewport_pixels") < 0) {
            continue;
        }
        ++library;
        if (c.gl.get_attrib_location(name, "a_texcoord_q") == 3) {
            ++at_three;
        }
    }
    (void)std::fprintf(stdout,
                       "draw2d_texture_parity_test: [srgb=%s] K2 programas=%d da_biblioteca=%d "
                       "a_texcoord_q_na_3=%d\n",
                       c.mode, programs, library, at_three);
    constexpr int k_library_programs = 4;
    report(c, "K2 quatro programas da biblioteca vivos no contexto", library == k_library_programs,
           std::to_string(library));
    report(c, "K2 a_texcoord_q na localizacao 3 em cada programa da biblioteca",
           library == k_library_programs && at_three == library, std::to_string(at_three));
}

// ---------------------------------------------------------------------------------------------------------
// D-W8-13 and D-W8-292: the order of textures A, B, A, and the switches to and from no texture.
// ---------------------------------------------------------------------------------------------------------
void cell_order_a_b_a(const cells_context &c) {
    const auto red = make_texture(c, 1, 1, {k_px_red}, glintfx::gltfx_texture_filter::nearest);
    const auto blue = make_texture(c, 1, 1, {k_px_blue}, glintfx::gltfx_texture_filter::nearest);
    if (!red.has_value() || !blue.has_value()) {
        return;
    }
    c.renderer.begin_frame(
        glintfx::gltfx_frame_2d_desc{.clear_color = glintfx::gltfx_rgba{0.0F, 0.0F, 0.0F, 1.0F}});
    c.renderer.draw_texture(*red, whole(1, 1), rect(20, 150, 40, 40));
    c.renderer.draw_texture(*blue, whole(1, 1), rect(40, 160, 40, 40));
    c.renderer.draw_texture(*red, whole(1, 1), rect(60, 170, 40, 40));
    const auto finished = c.renderer.finish_frame();
    c.gl.finish();
    report(c, "O1 A, B, A: o quadro termina com valor", finished.has_value());
    const pixel first = read_at(c, 50, 165);
    const pixel second = read_at(c, 70, 180);
    report(c, "O1 a sobreposicao de A e B e B (azul)", is_exact(first, 0, 0, 255), text_of(first));
    report(c, "O1 a sobreposicao de B e do segundo A e A (vermelho)", is_exact(second, 255, 0, 0),
           text_of(second));
    if (finished.has_value()) {
        report(c, "O1 texture_switches = 3", finished.value().texture_switches == 3,
               std::to_string(finished.value().texture_switches));
    }
}

void cell_switches_to_and_from_none(const cells_context &c) {
    const auto red = make_texture(c, 1, 1, {k_px_red}, glintfx::gltfx_texture_filter::nearest);
    if (!red.has_value()) {
        return;
    }
    c.renderer.begin_frame(
        glintfx::gltfx_frame_2d_desc{.clear_color = glintfx::gltfx_rgba{0.0F, 0.0F, 0.0F, 1.0F}});
    c.renderer.fill_rect(rect(20, 150, 20, 20), glintfx::gltfx_rgba{0.0F, 1.0F, 0.0F, 1.0F});
    c.renderer.draw_texture(*red, whole(1, 1), rect(50, 150, 20, 20));
    c.renderer.fill_rect(rect(80, 150, 20, 20), glintfx::gltfx_rgba{0.0F, 0.0F, 1.0F, 1.0F});
    const auto finished = c.renderer.finish_frame();
    c.gl.finish();
    const pixel solid_after = read_at(c, 90, 160);
    report(c, "O2 a peca solida depois da texturizada sai solida (azul)",
           is_exact(solid_after, 0, 0, 255), text_of(solid_after));
    report(c, "O2 a peca texturizada entre as solidas sai vermelha",
           is_exact(read_at(c, 60, 160), 255, 0, 0));
    if (finished.has_value()) {
        report(c, "O2 texture_switches = 2", finished.value().texture_switches == 2,
               std::to_string(finished.value().texture_switches));
    } else {
        report(c, "O2 o quadro termina com valor", false);
    }
}

// ---------------------------------------------------------------------------------------------------------
// D-W8-297: each mirror puts each texel of a 2 x 2 texture in its quarter.
// ---------------------------------------------------------------------------------------------------------
void cell_mirrors(const cells_context &c) {
    const auto texture = make_texture(c, 2, 2, {k_px_red, k_px_green, k_px_blue, k_px_white},
                                      glintfx::gltfx_texture_filter::nearest);
    if (!texture.has_value()) {
        return;
    }
    struct mirror_case {
        glintfx::gltfx_texture_mirror mirror = glintfx::gltfx_texture_mirror::none;
        const char *name = "";
        // top-left, top-right, bottom-left, bottom-right quarters
        std::array<rgba, 4> quarters{};
    };
    const std::array<mirror_case, 4> cases{{
        {glintfx::gltfx_texture_mirror::none,
         "none",
         {k_px_red, k_px_green, k_px_blue, k_px_white}},
        {glintfx::gltfx_texture_mirror::flip_left_right,
         "flip_left_right",
         {k_px_green, k_px_red, k_px_white, k_px_blue}},
        {glintfx::gltfx_texture_mirror::flip_top_bottom,
         "flip_top_bottom",
         {k_px_blue, k_px_white, k_px_red, k_px_green}},
        {glintfx::gltfx_texture_mirror::flip_left_right_and_top_bottom,
         "flip_left_right_and_top_bottom",
         {k_px_white, k_px_blue, k_px_green, k_px_red}},
    }};
    constexpr std::array<std::array<int, 2>, 4> offsets{{{10, 10}, {30, 10}, {10, 30}, {30, 30}}};
    for (const mirror_case &m : cases) {
        const auto drawn = draw_alone(c, *texture, whole(2, 2, m.mirror), rect(100, 100, 40, 40));
        int right = 0;
        for (std::size_t q = 0; q < 4; ++q) {
            const pixel got = read_at(c, 100 + offsets[q][0], 100 + offsets[q][1]);
            right += is_exact(got, m.quarters[q][0], m.quarters[q][1], m.quarters[q][2]) ? 1 : 0;
        }
        const std::string what = std::string("M espelho ") + m.name + ": os quatro quartos";
        report(c, what.c_str(), drawn.has_value() && right == 4, std::to_string(right) + "/4");
    }
}

// The tint: an opaque white texel tinted half transparent white, over black.
void cell_tint(const cells_context &c) {
    const auto texture =
        make_texture(c, 1, 1, {k_px_white}, glintfx::gltfx_texture_filter::nearest);
    if (!texture.has_value()) {
        return;
    }
    const auto drawn = draw_alone(
        c, *texture, whole(1, 1, glintfx::gltfx_texture_mirror::none, {1.0F, 1.0F, 1.0F, 0.5F}),
        rect(200, 100, 20, 20));
    const pixel got = read_at(c, 210, 110);
    const double want = c.srgb ? 188.0 : 128.0;
    report(c, "TN tinta branca com alfa 0,5 sobre preto",
           drawn.has_value() && within(got.red, want, 2.0) && within(got.green, want, 2.0) &&
               within(got.blue, want, 2.0),
           text_of(got));
}

// ---------------------------------------------------------------------------------------------------------
// R2D-TEXTURE T5 (D-W8-678): textured triangles on a real surface.
// ---------------------------------------------------------------------------------------------------------
constexpr glintfx::gltfx_rgba k_opaque_white{1.0F, 1.0F, 1.0F, 1.0F};

// A vertex at (x, y) reading the texel (u, v), with the opaque white tint.
glintfx::gltfx_textured_vertex_2d textured_vertex(double x, double y, double u, double v) {
    return glintfx::gltfx_textured_vertex_2d{{x, y}, k_opaque_white, {u, v}};
}

// TT1: two indexed triangles covering a 40 x 40 square and reading the whole of a 2 x 2 texture put
// each texel in its quarter, as the rectangle without mirror does (cell M, "none"): texel (0, 0),
// the first texel of the first row, at the top left. The two triangles have OPPOSITE orientations
// on the screen (0, 1, 2 one way, 0, 3, 2 the other): neither is dropped for its orientation.
void cell_textured_triangles_quarters(const cells_context &c) {
    const auto texture = make_texture(c, 2, 2, {k_px_red, k_px_green, k_px_blue, k_px_white},
                                      glintfx::gltfx_texture_filter::nearest);
    if (!texture.has_value()) {
        return;
    }
    const std::array<glintfx::gltfx_textured_vertex_2d, 4> corners{
        textured_vertex(100, 100, 0, 0), textured_vertex(140, 100, 2, 0),
        textured_vertex(140, 140, 2, 2), textured_vertex(100, 140, 0, 2)};
    const std::array<std::uint32_t, 6> indices{0U, 1U, 2U, 0U, 3U, 2U};
    c.renderer.begin_frame(
        glintfx::gltfx_frame_2d_desc{.clear_color = glintfx::gltfx_rgba{0.0F, 0.0F, 0.0F, 1.0F}});
    c.renderer.fill_indexed_textured_triangles(*texture, corners, indices);
    const auto finished = c.renderer.finish_frame();
    c.gl.finish();
    constexpr std::array<std::array<int, 2>, 4> offsets{{{10, 10}, {30, 10}, {10, 30}, {30, 30}}};
    const std::array<rgba, 4> quarters{k_px_red, k_px_green, k_px_blue, k_px_white};
    int right = 0;
    for (std::size_t q = 0; q < 4; ++q) {
        const pixel got = read_at(c, 100 + offsets[q][0], 100 + offsets[q][1]);
        right += is_exact(got, quarters[q][0], quarters[q][1], quarters[q][2]) ? 1 : 0;
    }
    report(c, "TT1 triangulos indexados: cada texel no seu quarto",
           finished.has_value() && right == 4, std::to_string(right) + "/4");
}

// TT2: the tint of each vertex multiplies the texel: an opaque white texel under one triangle
// whose three vertices are white with alpha 0.5, over black, reads the same constant that the
// tint cell (TN) checks: 128, or 188 with sRGB on, within 2.
void cell_textured_triangles_tint(const cells_context &c) {
    const auto texture =
        make_texture(c, 1, 1, {k_px_white}, glintfx::gltfx_texture_filter::nearest);
    if (!texture.has_value()) {
        return;
    }
    std::array<glintfx::gltfx_textured_vertex_2d, 3> triangle{textured_vertex(200, 100, 0, 0),
                                                              textured_vertex(260, 100, 1, 0),
                                                              textured_vertex(200, 160, 0, 1)};
    for (glintfx::gltfx_textured_vertex_2d &vertex : triangle) {
        vertex.tint = glintfx::gltfx_rgba{1.0F, 1.0F, 1.0F, 0.5F};
    }
    c.renderer.begin_frame(
        glintfx::gltfx_frame_2d_desc{.clear_color = glintfx::gltfx_rgba{0.0F, 0.0F, 0.0F, 1.0F}});
    c.renderer.fill_textured_triangles(*texture, triangle);
    const auto finished = c.renderer.finish_frame();
    c.gl.finish();
    const pixel got = read_at(c, 210, 110);
    const double want = c.srgb ? 188.0 : 128.0;
    report(c, "TT2 tinta por vertice branca com alfa 0,5 sobre preto",
           finished.has_value() && within(got.red, want, 2.0) && within(got.green, want, 2.0) &&
               within(got.blue, want, 2.0),
           text_of(got));
}

// TT3: a sprite and a mesh of the same texture, one after the other, are ONE draw call and one
// switch; the mesh reads the texture (red), never the white of its vertices.
void cell_sprite_and_mesh_share_a_draw_call(const cells_context &c) {
    const auto red = make_texture(c, 1, 1, {k_px_red}, glintfx::gltfx_texture_filter::nearest);
    if (!red.has_value()) {
        return;
    }
    const std::array<glintfx::gltfx_textured_vertex_2d, 3> mesh{textured_vertex(60, 150, 0, 0),
                                                                textured_vertex(100, 150, 1, 0),
                                                                textured_vertex(60, 190, 0, 1)};
    c.renderer.begin_frame(
        glintfx::gltfx_frame_2d_desc{.clear_color = glintfx::gltfx_rgba{0.0F, 0.0F, 0.0F, 1.0F}});
    c.renderer.draw_texture(*red, whole(1, 1), rect(20, 150, 30, 30));
    c.renderer.fill_textured_triangles(*red, mesh);
    const auto finished = c.renderer.finish_frame();
    c.gl.finish();
    const pixel got = read_at(c, 65, 155);
    report(c, "TT3 a malha le a textura (vermelho)", is_exact(got, 255, 0, 0), text_of(got));
    const bool counted = finished.has_value() && finished.value().draw_calls == 1 &&
                         finished.value().texture_switches == 1;
    report(c, "TT3 sprite e malha da mesma textura: draw_calls = 1 e texture_switches = 1", counted,
           finished.has_value() ? std::to_string(finished.value().draw_calls) + " e " +
                                      std::to_string(finished.value().texture_switches)
                                : std::string("sem valor"));
}

// ---------------------------------------------------------------------------------------------------------
// R2D-TEXTURE T6-B1: the texture atlas (texture_atlas.hpp), drawn from texture() and region_of().
// ---------------------------------------------------------------------------------------------------------
std::optional<glintfx::gltfx_texture_atlas> make_atlas(const cells_context &c, std::uint32_t side,
                                                       std::uint32_t margin, std::uint32_t levels) {
    const glintfx::gltfx_texture_atlas_desc desc{.width = side,
                                                 .height = side,
                                                 .margin_pixels = margin,
                                                 .filter = glintfx::gltfx_texture_filter::linear,
                                                 .mipmap_levels = levels};
    glintfx::gltfx_rslt<glintfx::gltfx_texture_atlas> opened =
        glintfx::gltfx_texture_atlas::open(c.renderer, desc);
    if (opened.has_error()) {
        report(c, "gltfx_texture_atlas::open da celula", false, code_name(opened.err()));
        return std::nullopt;
    }
    return std::move(opened.value());
}

// A solid image of `colour`, `width` x `height`, added to `atlas`: its receipt.
std::optional<glintfx::gltfx_atlas_slot> add_solid(const cells_context &c,
                                                   glintfx::gltfx_texture_atlas &atlas,
                                                   std::pair<std::uint32_t, std::uint32_t> size,
                                                   rgba colour) {
    std::vector<std::byte> bytes;
    for (std::uint32_t i = 0; i < size.first * size.second; ++i) {
        for (const std::uint8_t channel : colour) {
            bytes.push_back(static_cast<std::byte>(channel));
        }
    }
    const glintfx::gltfx_image_view image{.pixels = bytes,
                                          .width = size.first,
                                          .height = size.second,
                                          .bytes_per_row = static_cast<std::size_t>(size.first) * 4,
                                          .pixel_format =
                                              glintfx::gltfx_pixel_format::rgba8_srgb_straight};
    glintfx::gltfx_rslt<glintfx::gltfx_atlas_slot> added = atlas.add_image(image);
    if (added.has_error()) {
        report(c, "add_image da celula", false, code_name(added.err()));
        return std::nullopt;
    }
    return added.value();
}

// What one atlas image drawn alone into `where` reads: every pixel whose centre lies inside
// `where`.
struct atlas_draw {
    const glintfx::gltfx_texture_atlas &atlas;
    glintfx::gltfx_atlas_slot slot{};
    glintfx::gltfx_rect_world where{};
};

struct atlas_reading {
    bool drawn = false;
    int read = 0;
    int wrong = 0;
    pixel first_wrong{};
};

atlas_reading read_atlas_image(const cells_context &c, const atlas_draw &d, rgba want) {
    atlas_reading out;
    const glintfx::gltfx_rslt<glintfx::gltfx_rect_texel> region = d.atlas.region_of(d.slot);
    if (region.has_error()) {
        return out;
    }
    const glintfx::gltfx_texture_paint paint{{region.value(), glintfx::gltfx_texture_mirror::none},
                                             {1.0F, 1.0F, 1.0F, 1.0F}};
    out.drawn = draw_alone(c, d.atlas.texture(), paint, d.where).has_value();
    // A pixel x is covered when its centre x + 0.5 lies in [left, right).
    const int first_x = static_cast<int>(std::ceil(d.where.corner.x - 0.5));
    const int end_x = static_cast<int>(std::ceil(d.where.corner.x + d.where.size.x - 0.5));
    const int first_y = static_cast<int>(std::ceil(d.where.corner.y - 0.5));
    const int end_y = static_cast<int>(std::ceil(d.where.corner.y + d.where.size.y - 0.5));
    for (int y = first_y; y < end_y; ++y) {
        for (int x = first_x; x < end_x; ++x) {
            const pixel got = read_at(c, x, y);
            const bool exact = is_exact(got, want[0], want[1], want[2]);
            out.first_wrong = (exact || out.wrong > 0) ? out.first_wrong : got;
            out.wrong += exact ? 0 : 1;
            ++out.read;
        }
    }
    return out;
}

std::string text_of(const atlas_reading &r) {
    return "lidos " + std::to_string(r.read) + ", errados " + std::to_string(r.wrong) +
           ", primeiro errado " + text_of(r.first_wrong);
}

// AT1: an image magnified 1.5 times at a fractional position, next to a cell of another colour,
// reads only its own colour, the edge pixels included (the linear filter reads the extruded edge).
void cell_atlas_magnified(const cells_context &c) {
    auto atlas = make_atlas(c, 32, 1, 0);
    if (!atlas.has_value()) {
        return;
    }
    const auto red = add_solid(c, *atlas, {4, 4}, k_px_red);
    const auto blue = add_solid(c, *atlas, {4, 4}, k_px_blue);
    if (!red.has_value() || !blue.has_value()) {
        return;
    }
    const atlas_reading r =
        read_atlas_image(c, atlas_draw{*atlas, *red, rect(100.3, 50.3, 6, 6)}, k_px_red);
    report(c, "AT1 atlas ampliado 1,5x: o quadro termina com valor", r.drawn);
    report(c, "AT1 atlas ampliado 1,5x: 36 pixels, todos vermelho exato",
           r.read == 36 && r.wrong == 0, text_of(r));
}

// AT2: one reduced level and margin 2, minified 0.5 times, next to a blue cell: only red.
void cell_atlas_minified_half(const cells_context &c) {
    auto atlas = make_atlas(c, 64, 2, 1);
    if (!atlas.has_value()) {
        return;
    }
    const auto red = add_solid(c, *atlas, {8, 8}, k_px_red);
    const auto blue = add_solid(c, *atlas, {8, 8}, k_px_blue);
    if (!red.has_value() || !blue.has_value()) {
        return;
    }
    const atlas_reading r =
        read_atlas_image(c, atlas_draw{*atlas, *red, rect(150.3, 50.3, 4, 4)}, k_px_red);
    report(c, "AT2 atlas reduzido 0,5x com um nivel: o quadro termina com valor", r.drawn);
    report(c, "AT2 atlas reduzido 0,5x com um nivel: 16 pixels, todos vermelho exato",
           r.read == 16 && r.wrong == 0, text_of(r));
}

// AT3: two reduced levels and margin 4, minified 0.25 times. The blue neighbour is 1 texel wide, so
// its cell is 9 texels before rounding: without the rounding to a multiple of 4, the red cell would
// start at 9 and a texel of level 2 would hold blue and red. Only red, with the rounding.
void cell_atlas_minified_quarter(const cells_context &c) {
    auto atlas = make_atlas(c, 64, 4, 2);
    if (!atlas.has_value()) {
        return;
    }
    const auto blue = add_solid(c, *atlas, {1, 8}, k_px_blue);
    const auto red = add_solid(c, *atlas, {8, 8}, k_px_red);
    if (!blue.has_value() || !red.has_value()) {
        return;
    }
    const atlas_reading r =
        read_atlas_image(c, atlas_draw{*atlas, *red, rect(200.45, 50.45, 2, 2)}, k_px_red);
    report(c, "AT3 atlas reduzido 0,25x com dois niveis: o quadro termina com valor", r.drawn);
    report(c, "AT3 atlas reduzido 0,25x com dois niveis: 4 pixels, todos vermelho exato",
           r.read == 4 && r.wrong == 0, text_of(r));
}

// ---------------------------------------------------------------------------------------------------------
// R2D-TEXTURE T6-B2: the image of a receipt, through draw_atlas_image().
// ---------------------------------------------------------------------------------------------------------
// One image of a receipt alone in a frame cleared to black; the frame's report.
std::optional<glintfx::gltfx_frame_2d_report>
draw_receipt_alone(const cells_context &c, const glintfx::gltfx_texture_atlas &atlas,
                   const glintfx::gltfx_atlas_paint &paint,
                   const glintfx::gltfx_rect_world &where) {
    c.renderer.begin_frame(
        glintfx::gltfx_frame_2d_desc{.clear_color = glintfx::gltfx_rgba{0.0F, 0.0F, 0.0F, 1.0F}});
    c.renderer.draw_atlas_image(atlas, paint, where);
    const auto finished = c.renderer.finish_frame();
    c.gl.finish();
    if (finished.has_error()) {
        return std::nullopt;
    }
    return finished.value();
}

// What every pixel whose centre lies inside `where` reads against `want`.
atlas_reading read_rect(const cells_context &c, const glintfx::gltfx_rect_world &where, rgba want) {
    atlas_reading out;
    const int first_x = static_cast<int>(std::ceil(where.corner.x - 0.5));
    const int end_x = static_cast<int>(std::ceil(where.corner.x + where.size.x - 0.5));
    const int first_y = static_cast<int>(std::ceil(where.corner.y - 0.5));
    const int end_y = static_cast<int>(std::ceil(where.corner.y + where.size.y - 0.5));
    for (int y = first_y; y < end_y; ++y) {
        for (int x = first_x; x < end_x; ++x) {
            const pixel got = read_at(c, x, y);
            const bool exact = is_exact(got, want[0], want[1], want[2]);
            out.first_wrong = (exact || out.wrong > 0) ? out.first_wrong : got;
            out.wrong += exact ? 0 : 1;
            ++out.read;
        }
    }
    return out;
}

// A nearest atlas with `blue` in the first cell (so the next one does not start at the origin), and
// then the 2 x 2 image of the mirrors; its receipt.
struct quarters_atlas {
    glintfx::gltfx_texture_atlas atlas;
    glintfx::gltfx_atlas_slot image{};
};

std::optional<quarters_atlas> make_quarters_atlas(const cells_context &c) {
    const glintfx::gltfx_texture_atlas_desc desc{
        .width = 32, .height = 32, .filter = glintfx::gltfx_texture_filter::nearest};
    glintfx::gltfx_rslt<glintfx::gltfx_texture_atlas> opened =
        glintfx::gltfx_texture_atlas::open(c.renderer, desc);
    if (opened.has_error()) {
        report(c, "AB gltfx_texture_atlas::open", false, code_name(opened.err()));
        return std::nullopt;
    }
    glintfx::gltfx_texture_atlas atlas = std::move(opened.value());
    if (!add_solid(c, atlas, {3, 2}, k_px_blue).has_value()) {
        return std::nullopt;
    }
    std::vector<std::byte> bytes;
    for (const rgba &texel : {k_px_red, k_px_green, k_px_blue, k_px_white}) {
        for (const std::uint8_t channel : texel) {
            bytes.push_back(static_cast<std::byte>(channel));
        }
    }
    const glintfx::gltfx_rslt<glintfx::gltfx_atlas_slot> added =
        atlas.add_image(glintfx::gltfx_image_view{
            .pixels = bytes,
            .width = 2,
            .height = 2,
            .bytes_per_row = 8,
            .pixel_format = glintfx::gltfx_pixel_format::rgba8_srgb_straight});
    if (added.has_error()) {
        report(c, "AB add_image", false, code_name(added.err()));
        return std::nullopt;
    }
    return quarters_atlas{std::move(atlas), added.value()};
}

// AB1: each mirror is applied inside the image, wherever its cell is: flipped from the texture's
// origin, the quarters would read the blue cell or outside it.
void cell_atlas_image_mirrors(const cells_context &c) {
    auto q = make_quarters_atlas(c);
    if (!q.has_value()) {
        return;
    }
    report(c, "AB1 a celula da imagem nao comeca na origem", q->image.rect.x != 0);
    struct mirror_case {
        glintfx::gltfx_texture_mirror mirror = glintfx::gltfx_texture_mirror::none;
        const char *name = "";
        std::array<rgba, 4> quarters{};
    };
    const std::array<mirror_case, 4> cases{{
        {glintfx::gltfx_texture_mirror::none,
         "none",
         {k_px_red, k_px_green, k_px_blue, k_px_white}},
        {glintfx::gltfx_texture_mirror::flip_left_right,
         "flip_left_right",
         {k_px_green, k_px_red, k_px_white, k_px_blue}},
        {glintfx::gltfx_texture_mirror::flip_top_bottom,
         "flip_top_bottom",
         {k_px_blue, k_px_white, k_px_red, k_px_green}},
        {glintfx::gltfx_texture_mirror::flip_left_right_and_top_bottom,
         "flip_left_right_and_top_bottom",
         {k_px_white, k_px_blue, k_px_green, k_px_red}},
    }};
    constexpr std::array<std::array<int, 2>, 4> offsets{{{10, 10}, {30, 10}, {10, 30}, {30, 30}}};
    for (const mirror_case &m : cases) {
        const auto drawn = draw_receipt_alone(c, q->atlas, {q->image, m.mirror, k_opaque_white},
                                              rect(100, 100, 40, 40));
        int right = 0;
        for (std::size_t i = 0; i < 4; ++i) {
            const pixel got = read_at(c, 100 + offsets[i][0], 100 + offsets[i][1]);
            right += is_exact(got, m.quarters[i][0], m.quarters[i][1], m.quarters[i][2]) ? 1 : 0;
        }
        const std::string what = std::string("AB1 espelho ") + m.name + ": os quatro quartos";
        report(c, what.c_str(), drawn.has_value() && right == 4, std::to_string(right) + "/4");
    }
}

// AB2: the same pixels draw_texture() gives from texture() and region_of(), read one by one.
void cell_atlas_image_equals_draw_texture(const cells_context &c) {
    auto q = make_quarters_atlas(c);
    if (!q.has_value()) {
        return;
    }
    const glintfx::gltfx_rslt<glintfx::gltfx_rect_texel> region = q->atlas.region_of(q->image);
    if (region.has_error()) {
        report(c, "AB2 region_of", false, code_name(region.err()));
        return;
    }
    const glintfx::gltfx_rect_world where = rect(60.25, 70.75, 41, 37);
    const glintfx::gltfx_texture_paint paint{{region.value(), glintfx::gltfx_texture_mirror::none},
                                             k_opaque_white};
    const auto by_texture = draw_alone(c, q->atlas.texture(), paint, where);
    std::vector<pixel> first;
    for (int y = 65; y < 112; ++y) {
        for (int x = 55; x < 106; ++x) {
            first.push_back(read_at(c, x, y));
        }
    }
    const auto by_receipt = draw_receipt_alone(c, q->atlas, {q->image}, where);
    int different = 0;
    std::size_t at = 0;
    for (int y = 65; y < 112; ++y) {
        for (int x = 55; x < 106; ++x) {
            const pixel got = read_at(c, x, y);
            different += is_exact(got, first[at].red, first[at].green, first[at].blue) ? 0 : 1;
            ++at;
        }
    }
    report(c, "AB2 pixel a pixel igual a draw_texture",
           by_texture.has_value() && by_receipt.has_value() && at == 2397 && different == 0,
           "lidos " + std::to_string(at) + ", diferentes " + std::to_string(different));
}

// One receipt that must be refused, by the reason `why`.
struct refused_receipt {
    const char *cell = "";
    const glintfx::gltfx_texture_atlas &atlas;
    glintfx::gltfx_atlas_slot slot{};
    glintfx::gltfx_draw_2d_refusal why = glintfx::gltfx_draw_2d_refusal::none;
};

// Its own counter is 1, the first reason is `why`, and no pixel was painted.
void report_receipt_refused(const cells_context &c, const refused_receipt &k) {
    const glintfx::gltfx_rect_world where = rect(100, 100, 8, 8);
    const auto drawn = draw_receipt_alone(c, k.atlas, {k.slot}, where);
    const atlas_reading r = read_rect(c, where, k_px_black);
    const bool counted = drawn.has_value() && drawn->pieces_refused == 1 &&
                         drawn->first_refusal == k.why && drawn->pieces_drawn == 0 &&
                         (k.why != glintfx::gltfx_draw_2d_refusal::stale_region ||
                          drawn->pieces_refused_stale_region == 1) &&
                         (k.why != glintfx::gltfx_draw_2d_refusal::region_other_atlas ||
                          drawn->pieces_refused_region_other_atlas == 1);
    const std::string token(glintfx::gltfx_draw_2d_refusal_name(k.why));
    report(c, k.cell, counted && r.read == 64 && r.wrong == 0, token + " " + text_of(r));
}

// AB3: the receipts that are refused, through the library; and the receipt that follows its cell.
void cell_atlas_image_refused_receipts(const cells_context &c) {
    auto first = make_atlas(c, 32, 1, 0);
    auto other = make_atlas(c, 32, 1, 0);
    if (!first || !other) {
        return;
    }
    const auto red = add_solid(c, *first, {2, 2}, k_px_red);
    const auto released = add_solid(c, *first, {2, 2}, k_px_red);
    const auto foreign = add_solid(c, *other, {2, 2}, k_px_green);
    if (!red || !released || !foreign || first->release_slot(*released).has_error()) {
        return;
    }
    using enum glintfx::gltfx_draw_2d_refusal;
    report_receipt_refused(c, {"AB3 recibo padrao", *first, {}, stale_region});
    report_receipt_refused(c, {"AB3 recibo liberado", *first, *released, stale_region});
    report_receipt_refused(c, {"AB3 recibo de outro atlas", *first, *foreign, region_other_atlas});
    glintfx::gltfx_texture_atlas moved = std::move(*first);
    // NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move) reason: the case
    report_receipt_refused(c, {"AB3 atlas movido", *first, *red, texture_not_open});
    const glintfx::gltfx_rect_world where = rect(100, 100, 2, 2);
    const auto drawn = draw_receipt_alone(c, moved, {*red}, where);
    const atlas_reading r = read_rect(c, where, k_px_red);
    report(c, "AB3 o destino desenha o recibo", drawn.has_value() && r.read == 4 && r.wrong == 0,
           text_of(r));
    moved = std::move(*other);
    report_receipt_refused(c,
                           {"AB3 quem recebe recusa o que tinha", moved, *red, region_other_atlas});
}

// AB4, one case: a red image between two blue cells of an atlas of `filter`, drawn into `where`
// moved by the batch transform `shift`. What the complaints of the research name: a source
// rectangle leaking at half a pixel, a tile drawn under a moving transform, one texel stretched
// showing what is around it. `inside` is what must be exactly red: a pixel whose centre falls ON an
// edge is covered or not as the driver decides, so it is left out of `inside`, and the box around
// it may hold only black and red, never the blue of the neighbours.
struct leak_case {
    const char *name = "";
    std::pair<std::uint32_t, std::uint32_t> image{};
    glintfx::gltfx_texture_filter filter = glintfx::gltfx_texture_filter::linear;
    glintfx::gltfx_rect_world where{};
    double shift = 0.0;
    glintfx::gltfx_rect_world inside{};
    int pixels = 0;
};

// How many pixels of the box of `where`, grown by 2, hold any green or blue.
int foreign_pixels_around(const cells_context &c, const glintfx::gltfx_rect_world &where) {
    int foreign = 0;
    const int first_x = static_cast<int>(std::floor(where.corner.x)) - 2;
    const int end_x = static_cast<int>(std::ceil(where.corner.x + where.size.x)) + 2;
    const int first_y = static_cast<int>(std::floor(where.corner.y)) - 2;
    const int end_y = static_cast<int>(std::ceil(where.corner.y + where.size.y)) + 2;
    for (int y = first_y; y < end_y; ++y) {
        for (int x = first_x; x < end_x; ++x) {
            const pixel got = read_at(c, x, y);
            foreign += (got.green != 0 || got.blue != 0) ? 1 : 0;
        }
    }
    return foreign;
}

void report_no_leak(const cells_context &c, const leak_case &k) {
    const glintfx::gltfx_texture_atlas_desc desc{.width = 128, .height = 128, .filter = k.filter};
    glintfx::gltfx_rslt<glintfx::gltfx_texture_atlas> opened =
        glintfx::gltfx_texture_atlas::open(c.renderer, desc);
    if (opened.has_error()) {
        report(c, k.name, false, code_name(opened.err()));
        return;
    }
    glintfx::gltfx_texture_atlas &atlas = opened.value();
    const auto before = add_solid(c, atlas, k.image, k_px_blue);
    const auto red = add_solid(c, atlas, k.image, k_px_red);
    const auto after = add_solid(c, atlas, k.image, k_px_blue);
    if (!before || !red || !after) {
        return;
    }
    c.renderer.begin_frame(
        glintfx::gltfx_frame_2d_desc{.clear_color = glintfx::gltfx_rgba{0.0F, 0.0F, 0.0F, 1.0F}});
    const glintfx::gltfx_transform moved_by{
        .translation = {k.shift, k.shift}, .rotation = {.radians = 0.0}, .scale = {1.0, 1.0}};
    c.renderer.begin_batch(moved_by);
    c.renderer.draw_atlas_image(atlas, {*red}, k.where);
    const auto finished = c.renderer.finish_frame();
    c.gl.finish();
    const atlas_reading r = read_rect(c, k.inside, k_px_red);
    const int foreign = foreign_pixels_around(c, k.inside);
    report(c, k.name, finished.has_value() && r.read == k.pixels && r.wrong == 0 && foreign == 0,
           text_of(r) + ", com verde ou azul em volta " + std::to_string(foreign));
}

void cell_atlas_image_does_not_leak(const cells_context &c) {
    using filter = glintfx::gltfx_texture_filter;
    report_no_leak(c, {"AB4 meio pixel em y, linear",
                       {4, 4},
                       filter::linear,
                       rect(100, 50.5, 4, 4),
                       0.0,
                       rect(100, 51, 4, 3),
                       12});
    report_no_leak(c, {"AB4 meio pixel em x, linear",
                       {4, 4},
                       filter::linear,
                       rect(100.5, 50, 4, 4),
                       0.0,
                       rect(101, 50, 3, 4),
                       12});
    report_no_leak(c, {"AB4 meio pixel em y, mais proximo",
                       {4, 4},
                       filter::nearest,
                       rect(100, 50.5, 4, 4),
                       0.0,
                       rect(100, 51, 4, 3),
                       12});
    report_no_leak(c, {"AB4 transformada quebrada",
                       {4, 4},
                       filter::linear,
                       rect(100, 50, 4, 4),
                       0.3,
                       rect(100.3, 50.3, 4, 4),
                       16});
    report_no_leak(c, {"AB4 um texel esticado 64 vezes",
                       {1, 1},
                       filter::linear,
                       rect(100, 50, 64, 64),
                       0.0,
                       rect(100, 50, 64, 64),
                       4096});
}

// AB5: two images of one atlas, one after the other, in one draw call with one switch; each reads
// its own colour.
void cell_atlas_images_share_a_draw_call(const cells_context &c) {
    auto atlas = make_atlas(c, 32, 1, 0);
    if (!atlas) {
        return;
    }
    const auto red = add_solid(c, *atlas, {2, 2}, k_px_red);
    const auto green = add_solid(c, *atlas, {2, 2}, k_px_green);
    if (!red || !green) {
        return;
    }
    c.renderer.begin_frame(
        glintfx::gltfx_frame_2d_desc{.clear_color = glintfx::gltfx_rgba{0.0F, 0.0F, 0.0F, 1.0F}});
    c.renderer.draw_atlas_image(*atlas, {*red}, rect(100, 100, 10, 10));
    c.renderer.draw_atlas_image(*atlas, {*green}, rect(120, 100, 10, 10));
    const auto finished = c.renderer.finish_frame();
    c.gl.finish();
    const atlas_reading first = read_rect(c, rect(100, 100, 10, 10), k_px_red);
    const atlas_reading second = read_rect(c, rect(120, 100, 10, 10), k_px_green);
    report(c, "AB5 duas imagens: draw_calls = 1 e texture_switches = 1",
           finished.has_value() && finished.value().draw_calls == 1 &&
               finished.value().texture_switches == 1);
    report(c, "AB5 cada imagem le a propria cor", first.wrong == 0 && second.wrong == 0,
           text_of(first) + " / " + text_of(second));
}

// AB6: the layer reaches the piece: the upper layer is on top, though it was asked for first.
void cell_atlas_image_layer(const cells_context &c) {
    auto atlas = make_atlas(c, 32, 1, 0);
    if (!atlas) {
        return;
    }
    const auto red = add_solid(c, *atlas, {2, 2}, k_px_red);
    const auto green = add_solid(c, *atlas, {2, 2}, k_px_green);
    if (!red || !green) {
        return;
    }
    c.renderer.begin_frame(
        glintfx::gltfx_frame_2d_desc{.clear_color = glintfx::gltfx_rgba{0.0F, 0.0F, 0.0F, 1.0F}});
    c.renderer.draw_atlas_image(*atlas, {*red}, rect(100, 100, 10, 10),
                                glintfx::gltfx_draw_layer{7});
    c.renderer.draw_atlas_image(*atlas, {*green}, rect(100, 100, 10, 10),
                                glintfx::gltfx_draw_layer{2});
    const auto finished = c.renderer.finish_frame();
    c.gl.finish();
    const atlas_reading on_top = read_rect(c, rect(100, 100, 10, 10), k_px_red);
    report(c, "AB6 a camada de cima fica por cima", finished.has_value() && on_top.wrong == 0,
           text_of(on_top));
}

// AB7: the tint reaches the piece, with the value the tint of draw_texture() is held to, and the
// tint nobody chose leaves the image as it is.
void cell_atlas_image_tint(const cells_context &c) {
    auto atlas = make_atlas(c, 32, 1, 0);
    if (!atlas) {
        return;
    }
    const auto white = add_solid(c, *atlas, {2, 2}, k_px_white);
    if (!white) {
        return;
    }
    const auto drawn = draw_receipt_alone(
        c, *atlas, {*white, glintfx::gltfx_texture_mirror::none, {1.0F, 1.0F, 1.0F, 0.5F}},
        rect(200, 100, 20, 20));
    const pixel got = read_at(c, 210, 110);
    const double want = c.srgb ? 188.0 : 128.0;
    report(c, "AB7 tinta branca com alfa 0,5 sobre preto",
           drawn.has_value() && within(got.red, want, 2.0) && within(got.green, want, 2.0) &&
               within(got.blue, want, 2.0),
           text_of(got));
    const auto plain = draw_receipt_alone(c, *atlas, {*white}, rect(200, 100, 20, 20));
    const pixel untinted = read_at(c, 210, 110);
    report(c, "AB7 sem tinta escolhida a imagem fica como e",
           plain.has_value() && is_exact(untinted, 255, 255, 255), text_of(untinted));
}

// AB8: the receipt is read at the call, and the batch reads the texture when it is sent (NOT A
// BARRIER): a piece kept before the cell changes shows what is there at the flush, and is not
// refused; flush() before the change keeps what it was.
void report_kept_piece(const cells_context &c, bool flush_first) {
    auto atlas = make_atlas(c, 32, 1, 0);
    if (!atlas) {
        return;
    }
    const auto red = add_solid(c, *atlas, {2, 2}, k_px_red);
    if (!red) {
        return;
    }
    const glintfx::gltfx_rect_world where = rect(100, 100, 10, 10);
    c.renderer.begin_frame(
        glintfx::gltfx_frame_2d_desc{.clear_color = glintfx::gltfx_rgba{0.0F, 0.0F, 0.0F, 1.0F}});
    c.renderer.draw_atlas_image(*atlas, {*red}, where);
    if (flush_first) {
        c.renderer.flush();
    }
    const bool released = atlas->release_slot(*red).has_value();
    const auto green = add_solid(c, *atlas, {2, 2}, k_px_green);
    const auto finished = c.renderer.finish_frame();
    c.gl.finish();
    const atlas_reading r = read_rect(c, where, flush_first ? k_px_red : k_px_green);
    report(c, flush_first ? "AB8 flush antes guarda a peca" : "AB8 a peca guardada mostra o que ha",
           released && green.has_value() && finished.has_value() &&
               finished.value().pieces_drawn == 1 && finished.value().pieces_refused == 0 &&
               r.read == 100 && r.wrong == 0,
           text_of(r));
}

void cell_atlas_image_is_not_a_barrier(const cells_context &c) {
    report_kept_piece(c, false);
    report_kept_piece(c, true);
}

// AT4: a cell released and taken by a smaller image reads only the new image, never the texels the
// old, larger image left around it.
template <typename T> bool refused_by_name(const glintfx::gltfx_rslt<T> &got, const char *name) {
    return got.has_error() && got.err().rejected_value() == name;
}

// What is true of a moved-from atlas (texture_atlas.hpp, LIFETIME), read on purpose: its state is
// the promise under test.
void report_holds_nothing(const cells_context &c, glintfx::gltfx_texture_atlas &gone) {
    const std::vector<std::byte> pixel(4, std::byte{0xFF});
    const glintfx::gltfx_image_view image{.pixels = pixel,
                                          .width = 1,
                                          .height = 1,
                                          .bytes_per_row = 4,
                                          .pixel_format =
                                              glintfx::gltfx_pixel_format::rgba8_srgb_straight};
    report(c, "AT5 o movido nao esta aberto", !gone.is_open());
    report(c, "AT5 a textura do movido nao esta aberta", !gone.texture().is_open());
    report(c, "AT5 o movido recusa add_image por atlas",
           refused_by_name(gone.add_image(image), "atlas"));
    report(c, "AT5 o movido recusa region_of por atlas",
           refused_by_name(gone.region_of(glintfx::gltfx_atlas_slot{}), "atlas"));
    report(c, "AT5 o movido recusa release_slot por atlas",
           refused_by_name(gone.release_slot(glintfx::gltfx_atlas_slot{}), "atlas"));
}

// AT5: the moves of the public handle, through the library, on a real context.
void cell_atlas_moves(const cells_context &c) {
    auto first = make_atlas(c, 32, 1, 0);
    auto second = make_atlas(c, 32, 1, 0);
    if (!first || !second) {
        return;
    }
    const auto red = add_solid(c, *first, {2, 2}, {255, 0, 0, 255});
    const auto green = add_solid(c, *second, {2, 2}, {0, 255, 0, 255});
    if (!red || !green) {
        return;
    }
    glintfx::gltfx_texture_atlas moved = std::move(*first);
    // NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move) reason: see above
    report_holds_nothing(c, *first);
    report(c, "AT5 o destino le o recibo", moved.is_open() && moved.region_of(*red).has_value());
    moved = std::move(*second);
    report(c, "AT5 quem recebe recusa o recibo que tinha",
           refused_by_name(moved.region_of(*red), "slot_other_allocator"));
    report(c, "AT5 quem recebe le o recibo do outro", moved.region_of(*green).has_value());
    // NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move) reason: see above
    report(c, "AT5 o outro fica sem nada", !second->is_open());
}

void cell_atlas_reused_place(const cells_context &c) {
    auto atlas = make_atlas(c, 32, 1, 0);
    if (!atlas.has_value()) {
        return;
    }
    const auto red = add_solid(c, *atlas, {4, 4}, k_px_red);
    const auto blue = add_solid(c, *atlas, {2, 2}, k_px_blue);
    if (!red.has_value() || !blue.has_value() || atlas->release_slot(*red).has_error()) {
        return;
    }
    const auto green = add_solid(c, *atlas, {2, 2}, k_px_green);
    if (!green.has_value()) {
        return;
    }
    report(c, "AT4 a imagem nova toma o lugar liberado", green->rect.x == 0 && green->rect.y == 0);
    const atlas_reading r =
        read_atlas_image(c, atlas_draw{*atlas, *green, rect(250.3, 50.3, 3, 3)}, k_px_green);
    report(c, "AT4 lugar retomado: o quadro termina com valor", r.drawn);
    report(c, "AT4 lugar retomado: 9 pixels, todos verde exato", r.read == 9 && r.wrong == 0,
           text_of(r));
}

// ---------------------------------------------------------------------------------------------------------
// One mode: a window, a context with srgb_framebuffer as asked, a renderer, and every cell.
// ---------------------------------------------------------------------------------------------------------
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
        (void)std::fprintf(stdout, "draw2d_texture_parity_test: AUSENCIA DECLARADA: "
                                   "srgb_framebuffer=on nao e suportado aqui\n");
        result = mode_result::absent;
        return std::nullopt;
    }
    (void)std::fprintf(stderr,
                       "draw2d_texture_parity_test: FAIL gltfx_gl_context::open(srgb=%d): %s "
                       "(rejected_value=%s)\n",
                       srgb ? 1 : 0, code_name(opened.err()).c_str(),
                       std::string(opened.err().rejected_value()).c_str());
    result = mode_result::fatal;
    return std::nullopt;
}

// ---------------------------------------------------------------------------------------------------------
// N6 (R2D-NINEPATCH, ordem-ninepatch-n6-n7.md section 2): the frame, read pixel by pixel on the
// real context, through the public API only. NP1 the nine parts, NP2 the three-part frames, NP3 the
// four repeat modes, NP4 corners that shrink, NP5 no crack at fractional positions, NP6 the
// mirrors, NP7 the seam of a tiled edge under the linear filter, NP8 the order of the pieces, NP9
// pixel_art at 2.5, NP10 the defaults equal draw_texture(), NP11 the tint, NP12 a refused frame
// paints nothing. Each cell prints what it read; zero is a failure (GL-40).
// ---------------------------------------------------------------------------------------------------------
constexpr rgba k_px_yellow{255, 255, 0, 255};
constexpr rgba k_px_cyan{0, 255, 255, 255};
constexpr rgba k_px_magenta{255, 0, 255, 255};
constexpr double k_np_nan = std::numeric_limits<double>::quiet_NaN();
constexpr int k_np_x0 = 20;
constexpr int k_np_y0 = 20;

// NP1: the nine parts. The eight outer parts take the eight pure colours with channels 0 or 255,
// black included (D-WP1-0397). The middle is not one colour: it is two vertical stripes, red on the
// left and cyan on the right (np1_texels), read at a quarter and at three quarters of its width.
// The middle entry of this table is only a placeholder: the middle is checked by its two stripes.
constexpr std::array<std::array<rgba, 3>, 3> k_np_regions{{
    {{k_px_red, k_px_green, k_px_blue}},
    {{k_px_yellow, k_px_red, k_px_cyan}},
    {{k_px_magenta, k_px_black, k_px_white}},
}};
constexpr double k_np_grey = 128.0 / 255.0;

// The 10 x 10 texture of NP1 and NP6: the cut lines are at columns 4 and 8, rows 1 and 7.
std::vector<rgba> np1_texels() {
    std::vector<rgba> texels;
    for (int y = 0; y < 10; ++y) {
        for (int x = 0; x < 10; ++x) {
            const int column = x < 4 ? 0 : (x < 8 ? 1 : 2);
            const int row = y < 1 ? 0 : (y < 7 ? 1 : 2);
            if (row == 1 && column == 1) {
                texels.push_back(x < 6 ? k_px_red : k_px_cyan);
                continue;
            }
            texels.push_back(
                k_np_regions[static_cast<std::size_t>(row)][static_cast<std::size_t>(column)]);
        }
    }
    return texels;
}

glintfx::gltfx_nine_patch_slices cuts(double top, double right, double bottom, double left) {
    return glintfx::gltfx_nine_patch_slices{top, right, bottom, left};
}

glintfx::gltfx_nine_patch_border_widths widths(double top, double right, double bottom,
                                               double left) {
    return glintfx::gltfx_nine_patch_border_widths{top, right, bottom, left};
}

glintfx::gltfx_nine_patch
make_patch(const glintfx::gltfx_nine_patch_slices &slices,
           const glintfx::gltfx_nine_patch_border_widths &border, bool fill_center,
           glintfx::gltfx_nine_patch_repeat horizontal = glintfx::gltfx_nine_patch_repeat::stretch,
           glintfx::gltfx_nine_patch_repeat vertical = glintfx::gltfx_nine_patch_repeat::stretch) {
    glintfx::gltfx_nine_patch patch;
    patch.slices = slices;
    patch.border_widths = border;
    patch.repeat_horizontal = horizontal;
    patch.repeat_vertical = vertical;
    patch.fill_center = fill_center;
    return patch;
}

glintfx::gltfx_nine_patch_paint
nine_paint(std::uint32_t width, std::uint32_t height, const glintfx::gltfx_nine_patch &patch,
           glintfx::gltfx_texture_mirror mirror = glintfx::gltfx_texture_mirror::none) {
    const glintfx::gltfx_texture_region region{
        glintfx::gltfx_rect_texel{{0.0, 0.0},
                                  {static_cast<double>(width), static_cast<double>(height)}},
        mirror};
    return glintfx::gltfx_nine_patch_paint{region, patch,
                                           glintfx::gltfx_rgba{1.0F, 1.0F, 1.0F, 1.0F}};
}

// One frame alone in a frame cleared to `clear`; the frame's report, or nothing when it failed.
std::optional<glintfx::gltfx_frame_2d_report>
frame_alone(const cells_context &c, const glintfx::gltfx_texture_2d &texture,
            const glintfx::gltfx_nine_patch_paint &paint, const glintfx::gltfx_rect_world &where,
            glintfx::gltfx_rgba clear = glintfx::gltfx_rgba{0.0F, 0.0F, 0.0F, 1.0F}) {
    c.renderer.begin_frame(glintfx::gltfx_frame_2d_desc{.clear_color = clear});
    c.renderer.draw_nine_patch(texture, paint, where);
    const auto finished = c.renderer.finish_frame();
    c.gl.finish();
    if (finished.has_error()) {
        return std::nullopt;
    }
    return finished.value();
}

bool is_rgb(pixel p, rgba want) { return is_exact(p, want[0], want[1], want[2]); }

// NP1 (P-02): the centre of each of the nine parts has the colour of its own source part.
void cell_np1_nine_parts(const cells_context &c) {
    const auto texture =
        make_texture(c, 10, 10, np1_texels(), glintfx::gltfx_texture_filter::nearest);
    if (!texture.has_value()) {
        return;
    }
    const auto patch = make_patch(cuts(1, 2, 3, 4), widths(8, 6, 4, 10), true);
    const auto drawn = frame_alone(
        c, *texture, nine_paint(10, 10, patch), rect(k_np_x0, k_np_y0, 60, 40),
        glintfx::gltfx_rgba{static_cast<float>(k_np_grey), static_cast<float>(k_np_grey),
                            static_cast<float>(k_np_grey), 1.0F});
    report(c, "NP1 nove partes: a moldura termina com valor", drawn.has_value());
    const std::array<int, 3> xs{25, 52, 77};
    const std::array<int, 3> ys{24, 42, 58};
    int matched = 0;
    for (std::size_t row = 0; row < 3; ++row) {
        for (std::size_t column = 0; column < 3; ++column) {
            if (row == 1 && column == 1) {
                // The middle: the quarter of its width is red, the three quarters cyan (41 and 63).
                const pixel left = read_at(c, 41, 42);
                const pixel right = read_at(c, 63, 42);
                const bool ok = is_rgb(left, k_px_red) && is_rgb(right, k_px_cyan);
                matched += ok ? 1 : 0;
                report(c, "NP1 nove partes: meio com faixas vermelha e ciano", ok,
                       text_of(left) + " " + text_of(right));
                continue;
            }
            const pixel got = read_at(c, xs[column], ys[row]);
            const bool ok = is_rgb(got, k_np_regions[row][column]);
            matched += ok ? 1 : 0;
            report(c, "NP1 nove partes: centro da parte = cor da parte", ok, text_of(got));
        }
    }
    report(c, "NP1 nove partes: nove regioes conferidas", matched == 9,
           "nine_patch_regions_checked=" + std::to_string(matched));
    (void)std::fprintf(
        stdout, "MEASURED draw2d_texture_parity_test.nine_patch_regions_checked_srgb_%s=%d\n",
        c.mode, matched);
}

// NP2 (P-05): a frame with the top and bottom cuts and widths at zero is three parts across; with
// the left and right ones at zero it is three parts down. Six regions, each with its colour.
void cell_np2_three_part_frames(const cells_context &c) {
    const std::vector<rgba> stripes{k_px_red,   k_px_red,  k_px_green,
                                    k_px_green, k_px_blue, k_px_blue};
    const std::array<rgba, 3> want{k_px_red, k_px_green, k_px_blue};
    int matched = 0;
    const auto across = make_texture(c, 6, 1, stripes, glintfx::gltfx_texture_filter::nearest);
    if (across.has_value()) {
        const auto patch = make_patch(cuts(0, 2, 0, 2), widths(0, 10, 0, 10), true);
        const auto drawn = frame_alone(c, *across, nine_paint(6, 1, patch), rect(20, 100, 60, 20));
        report(c, "NP2 tres partes na horizontal: a moldura termina com valor", drawn.has_value());
        const std::array<int, 3> xs{25, 50, 75};
        for (std::size_t i = 0; i < 3; ++i) {
            const pixel got = read_at(c, xs[i], 110);
            const bool ok = is_rgb(got, want[i]);
            matched += ok ? 1 : 0;
            report(c, "NP2 tres partes na horizontal: cor da parte", ok, text_of(got));
        }
    }
    const auto down = make_texture(c, 1, 6, stripes, glintfx::gltfx_texture_filter::nearest);
    if (down.has_value()) {
        const auto patch = make_patch(cuts(2, 0, 2, 0), widths(10, 0, 10, 0), true);
        const auto drawn = frame_alone(c, *down, nine_paint(1, 6, patch), rect(200, 20, 40, 60));
        report(c, "NP2 tres partes na vertical: a moldura termina com valor", drawn.has_value());
        const std::array<int, 3> ys{25, 40, 75};
        for (std::size_t i = 0; i < 3; ++i) {
            const pixel got = read_at(c, 220, ys[i]);
            const bool ok = is_rgb(got, want[i]);
            matched += ok ? 1 : 0;
            report(c, "NP2 tres partes na vertical: cor da parte", ok, text_of(got));
        }
    }
    report(c, "NP2 tres partes: seis regioes conferidas", matched == 6,
           "three_patch_regions_checked=" + std::to_string(matched));
    (void)std::fprintf(
        stdout, "MEASURED draw2d_texture_parity_test.three_patch_regions_checked_srgb_%s=%d\n",
        c.mode, matched);
}

// NP3 (P-21): the top edge is tiled with two colours. The rule is CSS Backgrounds 3
// (border-image-repeat), written here and not read from the library. The edge is 2 texels, each
// 2 world units (width 2 over cut 1), so one tile is 4 units; the box is 19 units wide.
// Class: 0 red, 1 green, 2 nothing (the gap of space). Modes: 0 stretch, 1 repeat, 2 rounded, 3
// space.
int np3_class(int mode, double u) {
    constexpr double tile = 4.0;
    constexpr double box = 19.0;
    if (mode == 0) {
        // stretch: the two texels cover the box, each half of it.
        return u < box / 2.0 ? 0 : 1;
    }
    if (mode == 1) {
        // repeat: one tile centred in the box (nine_patch.hpp:112-113). The box centre is 9.5, so a
        // tile starts at 9.5 - 2 = 7.5 and the others every 4 units; each one starts with red.
        double p = std::fmod(u - 7.5, tile);
        if (p < 0.0) {
            p += tile;
        }
        return p < 2.0 ? 0 : 1;
    }
    if (mode == 2) {
        // rounded: round(19 / 4) = 5 tiles, each stretched to 19 / 5 = 3.8 units.
        const double n = std::floor(box / tile + 0.5);
        const double t = box / n;
        const double p = std::fmod(u, t);
        return p < t / 2.0 ? 0 : 1;
    }
    // space: floor(19 / 4) = 4 tiles; the leftover 19 - 16 = 3 is split into 5 gaps of 0.6, before,
    // between and after the tiles (nine_patch_tiles_test.cpp:24-25). Period 4.6, first tile at 0.6.
    constexpr double first = 0.6;
    constexpr double period = 4.6;
    const double k = std::floor((u - first) / period);
    if (k < 0.0 || k >= 4.0) {
        return 2;
    }
    const double p = u - first - period * k;
    if (p >= tile) {
        return 2;
    }
    return p < 2.0 ? 0 : 1;
}

void cell_np3_repeat_modes(const cells_context &c) {
    const std::vector<rgba> texels{k_px_red, k_px_green, k_px_blue, k_px_blue};
    const auto texture = make_texture(c, 2, 2, texels, glintfx::gltfx_texture_filter::nearest);
    if (!texture.has_value()) {
        return;
    }
    const std::array<glintfx::gltfx_nine_patch_repeat, 4> modes{
        glintfx::gltfx_nine_patch_repeat::stretch, glintfx::gltfx_nine_patch_repeat::repeat,
        glintfx::gltfx_nine_patch_repeat::rounded, glintfx::gltfx_nine_patch_repeat::space};
    const std::array<const char *, 4> names{"stretch", "repeat", "rounded", "space"};
    int modes_ok = 0;
    for (std::size_t m = 0; m < modes.size(); ++m) {
        const int mode = static_cast<int>(m);
        const auto patch = make_patch(cuts(1, 0, 0, 0), widths(2, 0, 0, 0), false, modes[m]);
        const auto drawn =
            frame_alone(c, *texture, nine_paint(2, 2, patch), rect(k_np_x0, k_np_y0, 19, 20));
        int checked = 0;
        int bad = 0;
        for (int x = k_np_x0; x < k_np_x0 + 19; ++x) {
            const double u = x + 0.5 - k_np_x0;
            // A pixel centre whose class changes within a tenth of a unit sits on a boundary: not
            // counted.
            if (np3_class(mode, u - 0.1) != np3_class(mode, u + 0.1)) {
                continue;
            }
            ++checked;
            const pixel got = read_at(c, x, k_np_y0);
            const int want = np3_class(mode, u);
            const bool red = is_exact(got, 255, 0, 0);
            const bool green = is_exact(got, 0, 255, 0);
            const bool ok = want == 0 ? red : (want == 1 ? green : (!red && !green));
            bad += ok ? 0 : 1;
            report(c, "NP3 modos de repeticao: pixel conforme a regra do CSS", ok,
                   std::string(names[m]) + " x=" + std::to_string(x) + " " + text_of(got));
        }
        const bool mode_ok = drawn.has_value() && checked > 0 && bad == 0;
        modes_ok += mode_ok ? 1 : 0;
        report(c, "NP3 modos de repeticao: modo conferido", mode_ok,
               std::string(names[m]) + " pixels_checked=" + std::to_string(checked));
    }
    report(c, "NP3 modos de repeticao: os quatro modos conferidos", modes_ok == 4,
           "modes_checked=" + std::to_string(modes_ok));
    (void)std::fprintf(stdout, "MEASURED draw2d_texture_parity_test.modes_checked_srgb_%s=%d\n",
                       c.mode, modes_ok);
}

// NP4 (P-05): a 10 x 30 box, cuts of 3 texels in an 8 x 8 texture, widths of 10 on every side. The
// horizontal pair (10 + 10) is wider than the box, so f = min(10 / 20, 30 / 20) = 0.5 shrinks all
// four widths to 5: the left edge is 5 wide and 20 tall, the right edge starts at x = 105, and the
// top and bottom edges are zero long. Every one of the 300 pixels has the colour of its own part
// (the vertical rows at y = 107 belong to the left edge, which proves f on the vertical axis too).
// None is grey.
void cell_np4_shrunk_corners(const cells_context &c) {
    std::vector<rgba> texels(64, k_px_white);
    for (int y = 0; y < 8; ++y) {
        for (int x = 0; x < 8; ++x) {
            rgba &texel = texels[static_cast<std::size_t>(y) * static_cast<std::size_t>(8) +
                                 static_cast<std::size_t>(x)];
            if (x < 3 && y < 3) {
                texel = k_px_red;
            } else if (x >= 5 && y < 3) {
                texel = k_px_green;
            } else if (x < 3 && y >= 5) {
                texel = k_px_blue;
            } else if (x >= 5 && y >= 5) {
                texel = k_px_white;
            } else if (y < 3) {
                texel = k_px_yellow;
            } else if (y >= 5) {
                texel = k_px_magenta;
            } else if (x < 3) {
                texel = k_px_cyan;
            } else if (x >= 5) {
                texel = k_px_black;
            }
        }
    }
    const auto texture = make_texture(c, 8, 8, texels, glintfx::gltfx_texture_filter::nearest);
    if (!texture.has_value()) {
        return;
    }
    const auto patch = make_patch(cuts(3, 3, 3, 3), widths(10, 10, 10, 10), false);
    const auto drawn = frame_alone(c, *texture, nine_paint(8, 8, patch), rect(100, 100, 10, 30),
                                   glintfx::gltfx_rgba{static_cast<float>(k_np_grey),
                                                       static_cast<float>(k_np_grey),
                                                       static_cast<float>(k_np_grey), 1.0F});
    report(c, "NP4 cantos encolhidos: a moldura termina com valor", drawn.has_value());
    int matched = 0;
    for (int y = 100; y < 130; ++y) {
        for (int x = 100; x < 110; ++x) {
            rgba want = k_px_white;
            if (y < 105) {
                want = x < 105 ? k_px_red : k_px_green;
            } else if (y >= 125) {
                want = x < 105 ? k_px_blue : k_px_white;
            } else {
                want = x < 105 ? k_px_cyan : k_px_black;
            }
            const pixel got = read_at(c, x, y);
            const bool ok = is_rgb(got, want);
            matched += ok ? 1 : 0;
            report(c, "NP4 cantos encolhidos: pixel da parte = cor da parte", ok,
                   "x=" + std::to_string(x) + " y=" + std::to_string(y) + " " + text_of(got));
        }
    }
    report(c, "NP4 cantos encolhidos: trezentos pixels conferidos", matched == 300,
           "nine_patch_f_pixels_checked=" + std::to_string(matched));
    (void)std::fprintf(
        stdout, "MEASURED draw2d_texture_parity_test.nine_patch_f_pixels_checked_srgb_%s=%d\n",
        c.mode, matched);
}

// NP5 (P-07): a fractional rectangle, nine parts of one opaque white over black. Every pixel that
// lies wholly inside the rectangle must be white: a crack would show black. The left boundary falls
// 0.02 from a pixel centre, so any gap in it would show.
void cell_np5_no_crack(const cells_context &c) {
    const auto texture = make_texture(c, 4, 4, std::vector<rgba>(16, k_px_white),
                                      glintfx::gltfx_texture_filter::nearest);
    if (!texture.has_value()) {
        return;
    }
    constexpr double x0 = 20.3;
    constexpr double y0 = 30.7;
    constexpr double w = 50.6;
    constexpr double h = 40.1;
    const auto patch = make_patch(cuts(1, 1, 1, 1), widths(7.3, 9.6, 6.9, 10.22), true);
    const auto drawn = frame_alone(c, *texture, nine_paint(4, 4, patch), rect(x0, y0, w, h));
    report(c, "NP5 sem fresta: a moldura termina com valor", drawn.has_value());
    // The distance from the closest boundary to a pixel centre, for the record of the test.
    const double boundary = x0 + 10.22;
    const double to_centre = std::fabs(boundary - (std::floor(boundary) + 0.5));
    report(c, "NP5 sem fresta: fronteira a menos de 0,05 de um centro de pixel", to_centre < 0.05,
           "distancia " + std::to_string(to_centre));
    const int first_x = static_cast<int>(std::ceil(x0));
    const int last_x = static_cast<int>(std::floor(x0 + w)) - 1;
    const int first_y = static_cast<int>(std::ceil(y0));
    const int last_y = static_cast<int>(std::floor(y0 + h)) - 1;
    int checked = 0;
    int cracks = 0;
    for (int y = first_y; y <= last_y; ++y) {
        for (int x = first_x; x <= last_x; ++x) {
            ++checked;
            if (!is_exact(read_at(c, x, y), 255, 255, 255)) {
                ++cracks;
            }
        }
    }
    report(c, "NP5 sem fresta: nenhum pixel inteiro dentro sem cor", cracks == 0 && checked > 0,
           "crack_pixels_checked=" + std::to_string(checked) + " fresta=" + std::to_string(cracks));
    (void)std::fprintf(stdout,
                       "MEASURED draw2d_texture_parity_test.crack_pixels_checked_srgb_%s=%d\n",
                       c.mode, checked);
}

// NP6 (P-10): under each mirror the nine parts take the colours of the mirrored source parts. The
// source is the NP1 texture; the widths are symmetric so the boxes sit where the table says.
void cell_np6_mirrors(const cells_context &c) {
    const auto texture =
        make_texture(c, 10, 10, np1_texels(), glintfx::gltfx_texture_filter::nearest);
    if (!texture.has_value()) {
        return;
    }
    const auto patch = make_patch(cuts(1, 2, 3, 4), widths(8, 10, 8, 10), true);
    const std::array<glintfx::gltfx_texture_mirror, 4> mirrors{
        glintfx::gltfx_texture_mirror::none, glintfx::gltfx_texture_mirror::flip_left_right,
        glintfx::gltfx_texture_mirror::flip_top_bottom,
        glintfx::gltfx_texture_mirror::flip_left_right_and_top_bottom};
    const std::array<int, 3> xs{25, 50, 75};
    const std::array<int, 3> ys{24, 40, 56};
    int matched = 0;
    for (const auto mirror : mirrors) {
        const bool flip_lr =
            mirror == glintfx::gltfx_texture_mirror::flip_left_right ||
            mirror == glintfx::gltfx_texture_mirror::flip_left_right_and_top_bottom;
        const bool flip_tb =
            mirror == glintfx::gltfx_texture_mirror::flip_top_bottom ||
            mirror == glintfx::gltfx_texture_mirror::flip_left_right_and_top_bottom;
        const auto drawn = frame_alone(c, *texture, nine_paint(10, 10, patch, mirror),
                                       rect(k_np_x0, k_np_y0, 60, 40));
        report(c, "NP6 espelhos: a moldura termina com valor", drawn.has_value());
        for (std::size_t row = 0; row < 3; ++row) {
            for (std::size_t column = 0; column < 3; ++column) {
                if (row == 1 && column == 1) {
                    // The middle is two stripes over a width of 40 (30 to 70): the source middle
                    // runs from texel 4 to 8, red below texel 6, cyan from it; the mirror reverses
                    // it.
                    const std::array<int, 2> px{40, 60};
                    bool stripes_ok = true;
                    for (const int x : px) {
                        const double u = (x + 0.5 - k_np_x0 - 10.0) / 40.0;
                        const double source_u = flip_lr ? 1.0 - u : u;
                        const int texel = 4 + static_cast<int>(std::floor(source_u * 4.0));
                        const pixel got = read_at(c, x, 40);
                        stripes_ok = stripes_ok && is_rgb(got, texel < 6 ? k_px_red : k_px_cyan);
                    }
                    matched += stripes_ok ? 1 : 0;
                    report(c, "NP6 espelhos: meio com faixas espelhadas", stripes_ok);
                    continue;
                }
                const std::size_t source_row = flip_tb ? 2 - row : row;
                const std::size_t source_column = flip_lr ? 2 - column : column;
                const pixel got = read_at(c, xs[column], ys[row]);
                const bool ok = is_rgb(got, k_np_regions[source_row][source_column]);
                matched += ok ? 1 : 0;
                report(c, "NP6 espelhos: parte espelhada = cor da origem", ok, text_of(got));
            }
        }
    }
    report(c, "NP6 espelhos: trinta e seis regioes conferidas", matched == 36,
           "mirror_regions_checked=" + std::to_string(matched));
    (void)std::fprintf(stdout,
                       "MEASURED draw2d_texture_parity_test.mirror_regions_checked_srgb_%s=%d\n",
                       c.mode, matched);
}

// NP7 (P-12; plan :271-273, dor 5): a tiled edge of one solid colour, between corners of another
// colour, magnified four times with the linear filter. Each pixel next to an inner tile boundary
// must have the colour of its own tile: the sampling is limited to the tile, never the whole
// texture.
void cell_np7_linear_seam(const cells_context &c) {
    std::vector<rgba> texels;
    for (int y = 0; y < 3; ++y) {
        for (int x = 0; x < 3; ++x) {
            texels.push_back(x == 1 ? k_px_green : k_px_red);
        }
    }
    const auto texture = make_texture(c, 3, 3, texels, glintfx::gltfx_texture_filter::linear);
    if (!texture.has_value()) {
        return;
    }
    const auto patch = make_patch(cuts(1, 1, 1, 1), widths(4, 4, 4, 4), false,
                                  glintfx::gltfx_nine_patch_repeat::repeat);
    const auto drawn = frame_alone(c, *texture, nine_paint(3, 3, patch), rect(20, 60, 32, 12));
    report(c, "NP7 costura: a moldura termina com valor", drawn.has_value());
    int matched = 0;
    int total = 0;
    const auto green_at = [&](int x) {
        const pixel got = read_at(c, x, 62);
        ++total;
        const bool ok =
            within(got.red, 0, 1.0) && within(got.green, 255, 1.0) && within(got.blue, 0, 1.0);
        matched += ok ? 1 : 0;
        report(c, "NP7 costura: pixel do ladrilho = cor do ladrilho", ok,
               "x=" + std::to_string(x) + " " + text_of(got));
    };
    for (const int boundary : {28, 32, 36, 40, 44}) {
        green_at(boundary - 1);
        green_at(boundary);
    }
    green_at(24);
    green_at(47);
    const pixel corner = read_at(c, 21, 62);
    ++total;
    const bool corner_ok = is_exact(corner, 255, 0, 0);
    matched += corner_ok ? 1 : 0;
    report(c, "NP7 costura: canto e vermelho", corner_ok, text_of(corner));
    report(c, "NP7 costura: pixels de borda conferidos", matched == total,
           "seam_pixels_checked=" + std::to_string(matched) + "/" + std::to_string(total));
}

// NP8 (P-21; plan :274-275): red, then a blue frame over part of it, then a green texture over the
// frame. Each overlap shows the colour of whoever was drawn last.
void cell_np8_paint_order(const cells_context &c) {
    const auto red = make_texture(c, 1, 1, {k_px_red}, glintfx::gltfx_texture_filter::nearest);
    const auto blue = make_texture(c, 1, 1, {k_px_blue}, glintfx::gltfx_texture_filter::nearest);
    const auto green = make_texture(c, 1, 1, {k_px_green}, glintfx::gltfx_texture_filter::nearest);
    if (!red.has_value() || !blue.has_value() || !green.has_value()) {
        return;
    }
    const auto patch = make_patch(cuts(0, 0, 0, 0), widths(0, 0, 0, 0), true);
    c.renderer.begin_frame(
        glintfx::gltfx_frame_2d_desc{.clear_color = glintfx::gltfx_rgba{0.0F, 0.0F, 0.0F, 1.0F}});
    c.renderer.draw_texture(*red, whole(1, 1), rect(20, 20, 80, 60));
    c.renderer.draw_nine_patch(*blue, nine_paint(1, 1, patch), rect(60, 40, 80, 60));
    c.renderer.draw_texture(*green, whole(1, 1), rect(100, 70, 80, 60));
    const auto finished = c.renderer.finish_frame();
    c.gl.finish();
    report(c, "NP8 ordem de pintura: o quadro termina com valor", finished.has_value());
    const pixel only_red = read_at(c, 30, 30);
    const pixel frame_over_red = read_at(c, 70, 50);
    const pixel green_over_frame = read_at(c, 110, 80);
    const pixel green_alone = read_at(c, 150, 110);
    report(c, "NP8 ordem de pintura: so a textura vermelha", is_exact(only_red, 255, 0, 0),
           text_of(only_red));
    report(c, "NP8 ordem de pintura: a moldura azul sobre o vermelho",
           is_exact(frame_over_red, 0, 0, 255), text_of(frame_over_red));
    report(c, "NP8 ordem de pintura: o verde sobre a moldura",
           is_exact(green_over_frame, 0, 255, 0), text_of(green_over_frame));
    report(c, "NP8 ordem de pintura: o verde sozinho", is_exact(green_alone, 0, 255, 0),
           text_of(green_alone));
}

// NP9 (DIV-8; document :402): pixel_art at 2.5. (a) the centres of the blocks of a 4 x 4 texture
// have the colour of their texel; (b) a tiled edge of two texels at 2.5 has no pixel of a blend
// colour: each pixel is red or blue, the one of its own texel. Boundaries sit at 0.25 off a pixel
// centre, so no pixel straddles one by construction.
void cell_np9_pixel_art(const cells_context &c) {
    const std::vector<rgba> checker = pixel_art_checker();
    const auto block_texture =
        make_texture(c, 4, 4, checker, glintfx::gltfx_texture_filter::pixel_art);
    int blocks = 0;
    if (block_texture.has_value()) {
        const auto patch = make_patch(cuts(0, 0, 0, 0), widths(0, 0, 0, 0), true);
        frame_alone(c, *block_texture, nine_paint(4, 4, patch), rect(20, 150, 10, 10));
        for (int row = 0; row < 4; ++row) {
            for (int column = 0; column < 4; ++column) {
                const int x = static_cast<int>(std::floor(20.0 + 2.5 * (column + 0.5)));
                const int y = static_cast<int>(std::floor(150.0 + 2.5 * (row + 0.5)));
                const rgba want =
                    checker[static_cast<std::size_t>(row) * static_cast<std::size_t>(4) +
                            static_cast<std::size_t>(column)];
                const pixel got = read_at(c, x, y);
                const bool ok = is_rgb(got, want);
                blocks += ok ? 1 : 0;
                report(c, "NP9 pixel art: centro do bloco = cor do texel", ok, text_of(got));
            }
        }
    }
    const std::vector<rgba> pair_texels{k_px_red, k_px_blue, k_px_green, k_px_green};
    const auto edge_texture =
        make_texture(c, 2, 2, pair_texels, glintfx::gltfx_texture_filter::pixel_art);
    int edge_checked = 0;
    int edge_bad = 0;
    if (edge_texture.has_value()) {
        const auto patch = make_patch(cuts(1, 0, 0, 0), widths(2.5, 0, 0, 0), false,
                                      glintfx::gltfx_nine_patch_repeat::repeat);
        frame_alone(c, *edge_texture, nine_paint(2, 2, patch), rect(20.25, 180.25, 20, 10));
        for (int x = 20; x < 40; ++x) {
            // The seams BETWEEN TEXELS of one part lie at 20.25 + 5 m (m = 0..3): a pixel [x, x+1]
            // that holds one may mix only the two colours of its part, green 0, and at most a band
            // of one pixel (texture_2d_desc.hpp:32-34), so red or blue above 0. The seams BETWEEN
            // TILES lie at 22.75 + 5 m and are not in this list: nine_patch.hpp:82-84 says a tile
            // never blends with the tile next to it, so those pixels are exact.
            bool holds_seam = false;
            for (int m = 0; m <= 3; ++m) {
                const double seam = 20.25 + 5.0 * m;
                holds_seam = holds_seam || (seam > x && seam < x + 1);
            }
            const pixel got = read_at(c, x, 181);
            if (holds_seam) {
                const bool mixes = got.green == 0 && (got.red > 0 || got.blue > 0);
                edge_bad += mixes ? 0 : 1;
                report(c, "NP9 pixel art: pixel com costura so mistura as cores da parte", mixes,
                       "x=" + std::to_string(x) + " " + text_of(got));
                continue;
            }
            // Centred tiles (nine_patch.hpp:112-113): a tile starts at 7.5 of the box, red first.
            double p = std::fmod(x + 0.5 - 20.25 - 7.5, 5.0);
            if (p < 0.0) {
                p += 5.0;
            }
            ++edge_checked;
            const bool ok = p < 2.5 ? is_exact(got, 255, 0, 0) : is_exact(got, 0, 0, 255);
            edge_bad += ok ? 0 : 1;
            report(c, "NP9 pixel art: pixel da borda ladrilhada e so a cor do seu texel", ok,
                   "x=" + std::to_string(x) + " " + text_of(got));
        }
    }
    report(c, "NP9 pixel art: centros de bloco conferidos", blocks == 16,
           "pixel_art_blocks_checked=" + std::to_string(blocks));
    report(c, "NP9 pixel art: borda ladrilhada sem cor mista", edge_checked > 0 && edge_bad == 0,
           "pixel_art_edge_checked=" + std::to_string(edge_checked));
    (void)std::fprintf(stdout,
                       "MEASURED draw2d_texture_parity_test.pixel_art_blocks_checked_srgb_%s=%d\n",
                       c.mode, blocks);
}

// NP10 (P-17): a frame at its defaults, with the middle drawn, paints the same pixels, byte for
// byte, as draw_texture() with the same region, rectangle and tint.
void cell_np10_defaults_equal_texture(const cells_context &c) {
    const std::vector<rgba> texels{k_px_red,     k_px_green, k_px_blue, k_px_yellow, k_px_cyan,
                                   k_px_magenta, k_px_white, k_px_red,  k_px_green};
    const auto texture = make_texture(c, 3, 3, texels, glintfx::gltfx_texture_filter::nearest);
    if (!texture.has_value()) {
        return;
    }
    const auto patch = make_patch(cuts(0, 0, 0, 0), widths(0, 0, 0, 0), true);
    frame_alone(c, *texture, nine_paint(3, 3, patch), rect(20, 100, 40, 30));
    const std::vector<pixel> as_frame = read_block(c, 20, 100, 40, 30);
    draw_alone(c, *texture, whole(3, 3), rect(20, 100, 40, 30));
    const std::vector<pixel> as_texture = read_block(c, 20, 100, 40, 30);
    const bool equal =
        as_frame.size() == 1200 && as_frame.size() == as_texture.size() &&
        std::equal(as_frame.begin(), as_frame.end(), as_texture.begin(),
                   [](const pixel &a, const pixel &b) {
                       return a.red == b.red && a.green == b.green && a.blue == b.blue;
                   });
    report(c, "NP10 padrao: a moldura igual ao draw_texture() pixel a pixel", equal,
           "pixels_compared=" + std::to_string(as_frame.size()));
}

// NP11 (P-21): a white opaque texel under a tint (1, 0.5, 0.25, 1). Each channel is the tint,
// encoded as the context encodes it: 255 times the value, or sRGB of it with srgb_framebuffer on.
void cell_np11_tint(const cells_context &c) {
    const auto texture =
        make_texture(c, 1, 1, {k_px_white}, glintfx::gltfx_texture_filter::nearest);
    if (!texture.has_value()) {
        return;
    }
    glintfx::gltfx_nine_patch_paint paint =
        nine_paint(1, 1, make_patch(cuts(0, 0, 0, 0), widths(0, 0, 0, 0), true));
    paint.tint = glintfx::gltfx_rgba{1.0F, 0.5F, 0.25F, 1.0F};
    // The tint is multiplied in linear light and the colour encoded to sRGB before the mix
    // (renderer_2d.hpp:91-93): both modes read 255 * srgb(v). 255 * srgb(0.5) = 187.5 and
    // 255 * srgb(0.25) = 137.0.
    const double green_want = 255.0 * srgb_encode(0.5);
    const double blue_want = 255.0 * srgb_encode(0.25);
    const auto fits = [&](const pixel &p) {
        return within(p.red, 255.0, 2.0) && within(p.green, green_want, 2.0) &&
               within(p.blue, blue_want, 2.0);
    };
    const auto drawn = frame_alone(c, *texture, paint, rect(20, 20, 20, 20));
    const pixel got = read_at(c, 30, 30);
    const bool ok = drawn.has_value() && fits(got);
    report(c, "NP11 tinta: a moldura com tinta de cor = 255 x srgb(valor)", ok,
           text_of(got) + " esperado verde " + std::to_string(green_want) + " azul " +
               std::to_string(blue_want));
    // The same tint on draw_texture(): the frame and the texture must agree.
    draw_alone(c, *texture,
               whole(1, 1, glintfx::gltfx_texture_mirror::none,
                     glintfx::gltfx_rgba{1.0F, 0.5F, 0.25F, 1.0F}),
               rect(20, 20, 20, 20));
    const pixel as_texture = read_at(c, 30, 30);
    report(c, "NP11 tinta: draw_texture() com a mesma tinta concorda", fits(as_texture),
           text_of(as_texture));
}

// NP12 (P-21): a frame whose top cut is NaN is refused as one piece. It paints nothing: the green
// texture drawn first under it stays intact, and the report counts one refusal, not_a_number.
void cell_np12_refused_frame_paints_nothing(const cells_context &c) {
    const auto green = make_texture(c, 1, 1, {k_px_green}, glintfx::gltfx_texture_filter::nearest);
    const auto blue = make_texture(c, 1, 1, {k_px_blue}, glintfx::gltfx_texture_filter::nearest);
    if (!green.has_value() || !blue.has_value()) {
        return;
    }
    glintfx::gltfx_nine_patch patch = make_patch(cuts(0, 0, 0, 0), widths(0, 0, 0, 0), true);
    patch.slices.top = k_np_nan;
    c.renderer.begin_frame(
        glintfx::gltfx_frame_2d_desc{.clear_color = glintfx::gltfx_rgba{0.0F, 0.0F, 0.0F, 1.0F}});
    c.renderer.draw_texture(*green, whole(1, 1), rect(20, 20, 40, 40));
    c.renderer.draw_nine_patch(*blue, nine_paint(1, 1, patch), rect(20, 20, 40, 40));
    const auto finished = c.renderer.finish_frame();
    c.gl.finish();
    const pixel got = read_at(c, 40, 40);
    const bool refused =
        finished.has_value() && finished.value().pieces_refused == 1 &&
        finished.value().first_refusal == glintfx::gltfx_draw_2d_refusal::not_a_number;
    report(c, "NP12 recusa: a moldura com corte NaN conta uma recusa not_a_number", refused);
    report(c, "NP12 recusa: a textura de baixo fica intacta", is_exact(got, 0, 255, 0),
           text_of(got));
}

// ---------------------------------------------------------------------------------------------------------
// A4 (R2D-TEXTURE, ordem-atlas-a4.md section 2): the atlas drawing, read pixel by pixel on the real
// context: Q7 (the quad), T10 (the triangles at the edges), A3-E1 (the triangles by hand), Q1-c (a
// moved atlas), Q5/T8 (the kept pieces). Each cell prints what it read; zero is a failure (GL-40).
// ---------------------------------------------------------------------------------------------------------
// One frame cleared to black, with `draw` as its calls; the frame's report.
template <typename Draw>
std::optional<glintfx::gltfx_frame_2d_report> frame_of(const cells_context &c, Draw &&draw) {
    c.renderer.begin_frame(
        glintfx::gltfx_frame_2d_desc{.clear_color = glintfx::gltfx_rgba{0.0F, 0.0F, 0.0F, 1.0F}});
    draw();
    const auto finished = c.renderer.finish_frame();
    c.gl.finish();
    if (finished.has_error()) {
        return std::nullopt;
    }
    return finished.value();
}

// How many pixels of the box [x0, x0 + w) x [y0, y0 + h) were painted (not black).
int painted_in(const cells_context &c, int x0, int y0, int w, int h) {
    int painted = 0;
    for (const pixel p : read_block(c, x0, y0, w, h)) {
        painted += (p.red != 0 || p.green != 0 || p.blue != 0) ? 1 : 0;
    }
    return painted;
}

// The vertex at world point `at` whose texel is (u, v) of the image.
glintfx::gltfx_textured_vertex_2d a4_vertex(glintfx::gltfx_vec2_world at, double u, double v) {
    return glintfx::gltfx_textured_vertex_2d{at, k_opaque_white, glintfx::gltfx_vec2_texel{u, v}};
}

// The quadrilateral of Q7: not a rectangle, and its box is the box read below.
const glintfx::gltfx_quad_world k_a4_quad{
    {100.0, 60.0}, {200.0, 60.0}, {170.0, 150.0}, {130.0, 150.0}};
constexpr int k_a4_quad_x = 100;
constexpr int k_a4_quad_y = 60;
constexpr int k_a4_quad_w = 100;
constexpr int k_a4_quad_h = 90;

// Q7: draw_atlas_quad of an image off the origin is equal, pixel by pixel, to draw_texture_quad
// over atlas.texture() with region_of(), for the four mirrors; a released receipt paints nothing.
// Four-by-four texels in a blue and green checker, with no red channel: any red in the frame is the
// neighbour's colour leaking in through the filter.
std::vector<rgba> nine_patch_frame_texels() {
    const rgba blue{0, 0, 255, 255};
    const rgba green{0, 255, 0, 255};
    std::vector<rgba> texels;
    for (int y = 0; y < 4; ++y) {
        for (int x = 0; x < 4; ++x) {
            texels.push_back(((x + y) % 2 == 0) ? blue : green);
        }
    }
    return texels;
}

// The four-by-four frame texels as one RGBA atlas image, added after the neighbour, so it sits
// outside the atlas origin.
std::optional<glintfx::gltfx_atlas_slot> add_frame_texels(const cells_context &c,
                                                          glintfx::gltfx_texture_atlas &atlas,
                                                          const std::vector<rgba> &texels) {
    std::vector<std::byte> bytes;
    bytes.reserve(texels.size() * 4);
    for (const rgba &texel : texels) {
        for (const std::uint8_t channel : texel) {
            bytes.push_back(static_cast<std::byte>(channel));
        }
    }
    const glintfx::gltfx_image_view image{.pixels = bytes,
                                          .width = 4,
                                          .height = 4,
                                          .bytes_per_row = 16,
                                          .pixel_format =
                                              glintfx::gltfx_pixel_format::rgba8_srgb_straight};
    glintfx::gltfx_rslt<glintfx::gltfx_atlas_slot> added = atlas.add_image(image);
    if (added.has_error()) {
        report(c, "G9 add_image of the frame", false, code_name(added.err()));
        return std::nullopt;
    }
    return added.value();
}

struct nine_patch_case {
    glintfx::gltfx_nine_patch patch{};
    glintfx::gltfx_rect_world where{};
    const char *name = "";
};

// Diagnostic only, printed when a G9 comparison fails: where the differing pixels sit inside the
// block, how far each one is from the nearest junction of the nine parts, and its per-channel delta
// (got minus want). The verdict is decided by the caller and never by this function.
void print_nine_patch_diff(const char *name, const std::vector<pixel> &got,
                           const std::vector<pixel> &want, int width, int height, int border) {
    int off_by_one = 0;
    int off_by_more = 0;
    int max_abs = 0;
    int printed = 0;
    constexpr int k_max_printed = 40;
    for (std::size_t i = 0; i < got.size() && i < want.size(); ++i) {
        const int dr = got[i].red - want[i].red;
        const int dg = got[i].green - want[i].green;
        const int db = got[i].blue - want[i].blue;
        if (dr == 0 && dg == 0 && db == 0) {
            continue;
        }
        const int x = static_cast<int>(i) % width;
        const int y = static_cast<int>(i) / width;
        const int near_x = std::min(std::abs(x - border), std::abs(x - (width - border)));
        const int near_y = std::min(std::abs(y - border), std::abs(y - (height - border)));
        const int to_junction = std::min(near_x, near_y);
        const int worst = std::max({std::abs(dr), std::abs(dg), std::abs(db)});
        max_abs = std::max(max_abs, worst);
        if (worst == 1) {
            ++off_by_one;
        } else {
            ++off_by_more;
        }
        if (printed < k_max_printed) {
            ++printed;
            (void)std::fprintf(
                stderr,
                "G9 diff %s: x=%d y=%d junction_dist=%d got=(%d,%d,%d) want=(%d,%d,%d) "
                "delta=(%d,%d,%d)\n",
                name, x, y, to_junction, got[i].red, got[i].green, got[i].blue, want[i].red,
                want[i].green, want[i].blue, dr, dg, db);
        }
    }
    (void)std::fprintf(stderr,
                       "G9 diff %s: |delta|=1 count=%d, |delta|>1 count=%d, max |delta|=%d\n", name,
                       off_by_one, off_by_more, max_abs);
}

// Draws one nine-patch over a texture and reads back the block it covered.
std::vector<pixel> draw_nine_patch_block(const cells_context &c,
                                         const glintfx::gltfx_texture_2d &texture,
                                         const glintfx::gltfx_nine_patch_paint &paint,
                                         const glintfx::gltfx_rect_world &where) {
    c.renderer.begin_frame(glintfx::gltfx_frame_2d_desc{});
    c.renderer.draw_nine_patch(texture, paint, where);
    static_cast<void>(c.renderer.finish_frame());
    c.gl.finish();
    return read_block(c, static_cast<int>(where.corner.x), static_cast<int>(where.corner.y),
                      where.size.x, where.size.y);
}

// Draws one nine-patch of an atlas receipt, no mirror and white tint, and reads back the block.
std::vector<pixel> draw_atlas_nine_patch_block(const cells_context &c,
                                               const glintfx::gltfx_texture_atlas &atlas,
                                               const glintfx::gltfx_atlas_slot &slot,
                                               const glintfx::gltfx_nine_patch &patch,
                                               const glintfx::gltfx_rect_world &where) {
    c.renderer.begin_frame(glintfx::gltfx_frame_2d_desc{});
    const glintfx::gltfx_atlas_nine_patch_paint paint{
        .slot = slot,
        .mirror = glintfx::gltfx_texture_mirror::none,
        .patch = patch,
        .tint = glintfx::gltfx_rgba{1.0F, 1.0F, 1.0F, 1.0F}};
    c.renderer.draw_atlas_nine_patch(atlas, paint, where);
    static_cast<void>(c.renderer.finish_frame());
    c.gl.finish();
    return read_block(c, static_cast<int>(where.corner.x), static_cast<int>(where.corner.y),
                      where.size.x, where.size.y);
}

// One scene: the atlas block equal, byte for byte, to the reference block, and no pixel with any
// red. The frame texels have no red and the neighbour is pure red, so any red is a leak.
void report_nine_patch_block(const cells_context &c, const nine_patch_case &kase,
                             const std::vector<pixel> &got, const std::vector<pixel> &want,
                             const char *against) {
    int differ = 0;
    int leaked = 0;
    for (std::size_t i = 0; i < got.size() && i < want.size(); ++i) {
        const bool same = got[i].red == want[i].red && got[i].green == want[i].green &&
                          got[i].blue == want[i].blue;
        differ += same ? 0 : 1;
        leaked += got[i].red > 0 ? 1 : 0;
    }
    report(c, (std::string("G9 ") + kase.name + ": pixels equal " + against).c_str(),
           !got.empty() && got.size() == want.size() && differ == 0,
           "differing " + std::to_string(differ) + " of " + std::to_string(got.size()));
    if (differ != 0) {
        print_nine_patch_diff(kase.name, got, want, static_cast<int>(kase.where.size.x),
                              static_cast<int>(kase.where.size.y), 1);
    }
    report(c, (std::string("G9 ") + kase.name + ": no pixel with red > 0").c_str(), leaked == 0,
           "red above zero in " + std::to_string(leaked) + " pixels");
}

// G9: an atlas nine-patch, pixel by pixel, in two comparisons, both exact.
// Against draw_nine_patch() over atlas.texture() and region_of(), the reference the header
// promises: 24x16, 40x16 and 26x18, in both modes of srgb_framebuffer.
// Against the standalone texture of the same image, which the header does not promise: 40x18 in
// both modes, and 26x18 only with srgb_framebuffer off. With it on, llvmpipe gives 3 of 468 pixels
// one level apart at 26x18 (run 48443865555): the color of those pixels falls next to the limit
// between two levels, and the texture size changes the last bits of the computation. 24x16 and
// 40x16 are left out because a sample falls on a triangle diagonal, at a texel center, and WARP
// gives other pixels there.
// The frame image sits outside the atlas origin (margin >= 1) beside a red neighbour that must
// never show, and a stale receipt (a released slot) must paint nothing.
void cell_atlas_nine_patch_pixels(const cells_context &c) {
    auto atlas = make_atlas(c, 64, 2, 0);
    if (!atlas.has_value()) {
        report(c, "G9 make_atlas", false);
        return;
    }
    const auto neighbour = add_solid(c, *atlas, {4, 4}, k_px_red);
    const auto frame_slot = add_frame_texels(c, *atlas, nine_patch_frame_texels());
    if (!neighbour.has_value() || !frame_slot.has_value()) {
        report(c, "G9 setup of the neighbour and the frame", false);
        return;
    }
    const auto region = atlas->region_of(*frame_slot);
    report(c, "G9 frame image is outside the atlas origin, margin >= 1",
           region.has_value() && region.value().corner.x >= 2.0 && region.value().corner.y >= 2.0);

    const auto reference =
        make_texture(c, 4, 4, nine_patch_frame_texels(), glintfx::gltfx_texture_filter::linear);
    if (!reference.has_value()) {
        report(c, "G9 reference texture", false);
        return;
    }

    const auto stretch = make_patch(cuts(1, 1, 1, 1), widths(1, 1, 1, 1), true);
    const auto repeat_x = make_patch(cuts(1, 1, 1, 1), widths(1, 1, 1, 1), true,
                                     glintfx::gltfx_nine_patch_repeat::repeat,
                                     glintfx::gltfx_nine_patch_repeat::stretch);

    // Against atlas.texture() with region_of(), in both modes, as Q7 and AB1 use.
    const nine_patch_case against_atlas[] = {
        {stretch, rect(20, 20, 24, 16), "stretched"},
        {repeat_x, rect(60, 20, 40, 16), "repeat"},
        {stretch, rect(20, 20, 26, 18), "stretched-26x18-atlas"},
    };
    for (const nine_patch_case &kase : against_atlas) {
        const glintfx::gltfx_nine_patch_paint via_texture{
            glintfx::gltfx_texture_region{region.value(), glintfx::gltfx_texture_mirror::none},
            kase.patch, glintfx::gltfx_rgba{1.0F, 1.0F, 1.0F, 1.0F}};
        const std::vector<pixel> want =
            draw_nine_patch_block(c, atlas->texture(), via_texture, kase.where);
        const std::vector<pixel> got =
            draw_atlas_nine_patch_block(c, *atlas, *frame_slot, kase.patch, kase.where);
        report_nine_patch_block(c, kase, got, want, "draw_nine_patch() over atlas.texture()");
    }

    // Against the standalone texture of the same image, which the header does not promise: 40x18 in
    // both modes, 26x18 only with srgb_framebuffer off.
    const auto check_standalone = [&](const nine_patch_case &kase) {
        const std::vector<pixel> want =
            draw_nine_patch_block(c, *reference, nine_paint(4, 4, kase.patch), kase.where);
        const std::vector<pixel> got =
            draw_atlas_nine_patch_block(c, *atlas, *frame_slot, kase.patch, kase.where);
        report_nine_patch_block(c, kase, got, want,
                                "draw_nine_patch() over the standalone texture");
    };
    const nine_patch_case against_standalone[] = {
        {repeat_x, rect(60, 20, 40, 18), "repeat-40x18"},
    };
    for (const nine_patch_case &kase : against_standalone) {
        check_standalone(kase);
    }
    // 26x18 stretched: with srgb_framebuffer on, 3 of 468 pixels differ from the standalone texture
    // (run 48443865555, Linux container job). Not compared under that mode: the absence is printed,
    // never counted.
    if (!c.srgb) {
        check_standalone({stretch, rect(20, 20, 26, 18), "stretched-26x18"});
    } else {
        (void)std::fprintf(stdout, "G9 stretched-26x18: AUSENCIA DECLARADA contra a textura avulsa "
                                   "com srgb_framebuffer=on\n");
    }

    // A stale receipt paints nothing: release the slot, draw again, the block stays black.
    const glintfx::gltfx_rslt<void> released = atlas->release_slot(*frame_slot);
    c.renderer.begin_frame(glintfx::gltfx_frame_2d_desc{});
    const glintfx::gltfx_atlas_nine_patch_paint stale{
        .slot = *frame_slot,
        .mirror = glintfx::gltfx_texture_mirror::none,
        .patch = stretch,
        .tint = glintfx::gltfx_rgba{1.0F, 1.0F, 1.0F, 1.0F}};
    c.renderer.draw_atlas_nine_patch(*atlas, stale, rect(20, 20, 24, 16));
    static_cast<void>(c.renderer.finish_frame());
    c.gl.finish();
    const std::vector<pixel> none = read_block(c, 20, 20, 24, 16);
    int lit = 0;
    for (const pixel &p : none) {
        lit += is_exact(p, 0, 0, 0) ? 0 : 1;
    }
    report(c, "G9 stale receipt: nothing paints", !released.has_error() && lit == 0,
           "non-black pixels " + std::to_string(lit));
}

void cell_a4_quad_equals_texture_quad(const cells_context &c) {
    auto q = make_quarters_atlas(c);
    if (!q.has_value()) {
        return;
    }
    report(c, "Q7 a celula da imagem nao comeca na origem", q->image.rect.x != 0);
    const glintfx::gltfx_rslt<glintfx::gltfx_rect_texel> region = q->atlas.region_of(q->image);
    if (region.has_error()) {
        report(c, "Q7 region_of", false, code_name(region.err()));
        return;
    }
    struct mirror_row {
        glintfx::gltfx_texture_mirror mirror = glintfx::gltfx_texture_mirror::none;
        const char *name = "";
    };
    const std::array<mirror_row, 4> mirrors{{
        {glintfx::gltfx_texture_mirror::none, "none"},
        {glintfx::gltfx_texture_mirror::flip_left_right, "flip_left_right"},
        {glintfx::gltfx_texture_mirror::flip_top_bottom, "flip_top_bottom"},
        {glintfx::gltfx_texture_mirror::flip_left_right_and_top_bottom,
         "flip_left_right_and_top_bottom"},
    }};
    for (const mirror_row &m : mirrors) {
        const auto by_receipt = frame_of(c, [&] {
            c.renderer.draw_atlas_quad(q->atlas, {q->image, m.mirror, k_opaque_white}, k_a4_quad);
        });
        const std::vector<pixel> first =
            read_block(c, k_a4_quad_x, k_a4_quad_y, k_a4_quad_w, k_a4_quad_h);
        const auto by_texture = frame_of(c, [&] {
            c.renderer.draw_texture_quad(
                q->atlas.texture(),
                glintfx::gltfx_texture_paint{{region.value(), m.mirror}, k_opaque_white},
                k_a4_quad);
        });
        int different = 0;
        int painted = 0;
        std::size_t at = 0;
        for (const pixel got : read_block(c, k_a4_quad_x, k_a4_quad_y, k_a4_quad_w, k_a4_quad_h)) {
            different += is_exact(got, first[at].red, first[at].green, first[at].blue) ? 0 : 1;
            painted += (first[at].red != 0 || first[at].green != 0 || first[at].blue != 0) ? 1 : 0;
            ++at;
        }
        const std::string what =
            std::string("Q7 quad por atlas igual a draw_texture_quad, espelho ") + m.name +
            ": pixel a pixel";
        report(c, what.c_str(),
               by_receipt.has_value() && by_texture.has_value() && different == 0 && painted > 0,
               "lidos " + std::to_string(at) + ", diferentes " + std::to_string(different) +
                   ", pintados " + std::to_string(painted));
    }
    report(c, "Q7 quad: a funcao de referencia pintou", q->atlas.texture().is_open(),
           "textura do atlas aberta");
    const glintfx::gltfx_rslt<void> released = q->atlas.release_slot(q->image);
    if (released.has_error()) {
        report(c, "Q7 liberar a imagem", false, code_name(released.err()));
        return;
    }
    const auto stale = frame_of(c, [&] {
        c.renderer.draw_atlas_quad(
            q->atlas, {q->image, glintfx::gltfx_texture_mirror::none, k_opaque_white}, k_a4_quad);
    });
    const int stale_painted = painted_in(c, k_a4_quad_x, k_a4_quad_y, k_a4_quad_w, k_a4_quad_h);
    report(c, "Q7 recibo velho: nada pintado, e contado como stale_region",
           stale.has_value() && stale->pieces_refused_stale_region == 1 &&
               stale->pieces_drawn == 0 && stale_painted == 0,
           "pintados " + std::to_string(stale_painted));
}

// T10: a triangle whose texel touches the edge of its image reads only that image, the blue
// neighbour never shows; a texel past the edge is REFUSED (region_out_of_range), not clamped; a
// released receipt paints nothing in either call.
void cell_a4_triangles_stay_in_the_cell(const cells_context &c) {
    auto atlas = make_atlas(c, 32, 1, 0);
    if (!atlas.has_value()) {
        return;
    }
    const auto red = add_solid(c, *atlas, {4, 4}, k_px_red);
    const auto blue = add_solid(c, *atlas, {4, 4}, k_px_blue);
    if (!red.has_value() || !blue.has_value()) {
        return;
    }
    // The square (100.3, 50.3), 6 x 6 world, over texels (0,0)..(4,4) of the red image (1.5 per
    // texel).
    const glintfx::gltfx_vec2_world origin{100.3, 50.3};
    const double scale = 1.5;
    const std::array<glintfx::gltfx_textured_vertex_2d, 6> square{
        a4_vertex(origin, 0.0, 0.0),
        a4_vertex({origin.x + 4 * scale, origin.y}, 4.0, 0.0),
        a4_vertex({origin.x + 4 * scale, origin.y + 4 * scale}, 4.0, 4.0),
        a4_vertex(origin, 0.0, 0.0),
        a4_vertex({origin.x + 4 * scale, origin.y + 4 * scale}, 4.0, 4.0),
        a4_vertex({origin.x, origin.y + 4 * scale}, 0.0, 4.0),
    };
    const auto drawn = frame_of(c, [&] {
        c.renderer.fill_atlas_triangles(*atlas, glintfx::gltfx_atlas_triangles{*red, square});
    });
    const atlas_reading on_edges = [&] {
        atlas_reading out;
        out.drawn = drawn.has_value();
        const atlas_reading r = read_rect(c, rect(100.3, 50.3, 6, 6), k_px_red);
        out.read = r.read;
        out.wrong = r.wrong;
        return out;
    }();
    report(c, "T10 triangulos nas bordas da imagem: o quadro termina com valor", on_edges.drawn);
    report(c, "T10 nas bordas: 36 pixels, todos vermelho exato, nenhum azul do vizinho",
           on_edges.read == 36 && on_edges.wrong == 0, text_of(on_edges));

    // A texel 0.5 past the right edge: refused as region_out_of_range, nothing painted there.
    const std::array<glintfx::gltfx_textured_vertex_2d, 3> past{
        a4_vertex({200.3, 50.3}, 0.0, 0.0),
        a4_vertex({200.3 + 4.5 * scale, 50.3}, 4.5, 0.0),
        a4_vertex({200.3, 50.3 + 4 * scale}, 0.0, 4.0),
    };
    const auto refused = frame_of(c, [&] {
        c.renderer.fill_atlas_triangles(*atlas, glintfx::gltfx_atlas_triangles{*red, past});
    });
    const int past_painted = painted_in(c, 200, 50, 20, 20);
    report(c, "T10 texel fora da imagem: recusado por region_out_of_range, nada pintado",
           refused.has_value() && refused->pieces_refused_region_out_of_range == 1 &&
               refused->pieces_drawn == 0 && past_painted == 0,
           "pintados " + std::to_string(past_painted));

    // The released receipt: both calls refuse it as stale, in one frame, nothing painted.
    const glintfx::gltfx_rslt<void> released = atlas->release_slot(*red);
    if (released.has_error()) {
        report(c, "T10 liberar a imagem", false, code_name(released.err()));
        return;
    }
    const std::array<std::uint32_t, 3> first_three{0, 1, 2};
    const auto stale = frame_of(c, [&] {
        c.renderer.fill_atlas_triangles(*atlas, glintfx::gltfx_atlas_triangles{*red, square});
        c.renderer.fill_indexed_atlas_triangles(
            *atlas, glintfx::gltfx_atlas_triangles{*red, square}, first_three);
    });
    const int stale_painted = painted_in(c, 100, 50, 8, 8);
    report(c, "T10 recibo velho nas duas chamadas: stale_region 2, nada pintado",
           stale.has_value() && stale->pieces_refused_stale_region == 2 &&
               stale->pieces_drawn == 0 && stale_painted == 0,
           "pintados " + std::to_string(stale_painted));
}

// A3-E1: fill_atlas_triangles and fill_indexed_atlas_triangles of an image off the origin are
// equal, pixel by pixel, to fill_textured_triangles over atlas.texture() with the texels moved BY
// THE TEST (texel + the cell's corner); the inverted-texel case is the mirror the consumer writes.
void cell_a4_atlas_triangles_equal_textured_by_hand(const cells_context &c) {
    auto q = make_quarters_atlas(c);
    if (!q.has_value()) {
        return;
    }
    const glintfx::gltfx_rslt<glintfx::gltfx_rect_texel> region = q->atlas.region_of(q->image);
    if (region.has_error()) {
        report(c, "A3-E1 region_of", false, code_name(region.err()));
        return;
    }
    const glintfx::gltfx_vec2_texel corner = region.value().corner;
    const glintfx::gltfx_vec2_world world{60.0, 40.0}; // 40 world pixels per texel, image 2 x 2
    constexpr int box_x = 60;
    constexpr int box_y = 40;
    constexpr int box_w = 80;
    constexpr int box_h = 80;
    // The texel the library is handed by the consumer: the cell's corner added BY HAND.
    const auto moved = [&](double u, double v) {
        return glintfx::gltfx_vec2_texel{u + corner.x, v + corner.y};
    };
    // Plain: two triangles, texels (0,0)..(2,2); the mirror: the same positions, texel u -> 2 - u.
    const auto plain_vertices = [&](bool mirror_x, bool moved_by_hand) {
        const std::array<std::pair<double, double>, 6> texels{
            {{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}}};
        std::vector<glintfx::gltfx_textured_vertex_2d> out;
        for (const auto &[u, v] : texels) {
            const double tu = mirror_x ? 2.0 - u : u;
            const glintfx::gltfx_vec2_texel texel =
                moved_by_hand ? moved(tu, v) : glintfx::gltfx_vec2_texel{tu, v};
            out.push_back(glintfx::gltfx_textured_vertex_2d{
                {world.x + u * 40.0, world.y + v * 40.0}, k_opaque_white, texel});
        }
        return out;
    };
    struct variant {
        const char *name = "";
        bool mirror_x = false;
        bool indexed = false;
    };
    const std::array<variant, 3> variants{{
        {"plana", false, false},
        {"indexada", false, true},
        {"plana com texel invertido em x", true, false},
    }};
    for (const variant &v : variants) {
        const std::vector<glintfx::gltfx_textured_vertex_2d> list =
            plain_vertices(v.mirror_x, false);
        const std::vector<glintfx::gltfx_textured_vertex_2d> by_hand =
            plain_vertices(v.mirror_x, true);
        const std::array<std::uint32_t, 6> indices{0, 1, 2, 0, 2, 3};
        const auto by_atlas = frame_of(c, [&] {
            if (v.indexed) {
                // The indexed form with the four corners of the square.
                const std::array<glintfx::gltfx_textured_vertex_2d, 4> corners{list[0], list[1],
                                                                               list[2], list[5]};
                c.renderer.fill_indexed_atlas_triangles(
                    q->atlas, glintfx::gltfx_atlas_triangles{q->image, corners}, indices);
            } else {
                c.renderer.fill_atlas_triangles(q->atlas,
                                                glintfx::gltfx_atlas_triangles{q->image, list});
            }
        });
        const std::vector<pixel> first = read_block(c, box_x, box_y, box_w, box_h);
        const auto by_texture = frame_of(c, [&] {
            if (v.indexed) {
                std::vector<glintfx::gltfx_textured_vertex_2d> four;
                for (const glintfx::gltfx_textured_vertex_2d &vx :
                     {list[0], list[1], list[2], list[5]}) {
                    four.push_back(glintfx::gltfx_textured_vertex_2d{
                        vx.position, vx.tint, moved(vx.texel.x, vx.texel.y)});
                }
                c.renderer.fill_indexed_textured_triangles(q->atlas.texture(), four, indices);
            } else {
                c.renderer.fill_textured_triangles(q->atlas.texture(), by_hand);
            }
        });
        int different = 0;
        int painted = 0;
        std::size_t at = 0;
        for (const pixel got : read_block(c, box_x, box_y, box_w, box_h)) {
            different += is_exact(got, first[at].red, first[at].green, first[at].blue) ? 0 : 1;
            painted += (first[at].red != 0 || first[at].green != 0 || first[at].blue != 0) ? 1 : 0;
            ++at;
        }
        const std::string what = std::string("A3-E1 triangulos do atlas, ") + v.name +
                                 ", fora da origem: igual a fill_textured_triangles pixel a pixel";
        report(c, what.c_str(),
               by_atlas.has_value() && by_texture.has_value() && different == 0 && painted > 0,
               "lidos " + std::to_string(at) + ", diferentes " + std::to_string(different) +
                   ", pintados " + std::to_string(painted));
    }
}

// Q1-c: after `b = std::move(a)`, the four atlas calls on the moved-from `a` paint nothing and each
// counts texture_not_open once, the empty indexed call included; on `b` the same calls paint.
void cell_a4_moved_atlas_four_calls(const cells_context &c) {
    auto a = make_atlas(c, 32, 1, 0);
    if (!a.has_value()) {
        return;
    }
    const auto red = add_solid(c, *a, {4, 4}, k_px_red);
    if (!red.has_value()) {
        return;
    }
    glintfx::gltfx_texture_atlas b = std::move(*a);
    // The moved-from atlas is the promise under test (see report_holds_nothing).
    const std::array<glintfx::gltfx_textured_vertex_2d, 6> box_triangles{
        a4_vertex({130.0, 10.0}, 0.0, 0.0), a4_vertex({150.0, 10.0}, 4.0, 0.0),
        a4_vertex({150.0, 30.0}, 4.0, 4.0), a4_vertex({130.0, 10.0}, 0.0, 0.0),
        a4_vertex({150.0, 30.0}, 4.0, 4.0), a4_vertex({130.0, 30.0}, 0.0, 4.0),
    };
    const std::array<glintfx::gltfx_textured_vertex_2d, 4> four{
        a4_vertex({10.0, 60.0}, 0.0, 0.0),
        a4_vertex({30.0, 60.0}, 4.0, 0.0),
        a4_vertex({30.0, 80.0}, 4.0, 4.0),
        a4_vertex({10.0, 80.0}, 0.0, 4.0),
    };
    const std::array<std::uint32_t, 6> indices{0, 1, 2, 0, 2, 3};
    const std::span<const std::uint32_t> no_indices{};
    const glintfx::gltfx_quad_world quad{{60.0, 10.0}, {110.0, 10.0}, {110.0, 50.0}, {60.0, 50.0}};
    // NOLINTBEGIN(bugprone-use-after-move,clang-analyzer-cplusplus.Move) reason: moved-from atlas
    const auto on_moved = frame_of(c, [&] {
        c.renderer.draw_atlas_image(*a, {*red, glintfx::gltfx_texture_mirror::none, k_opaque_white},
                                    rect(10, 10, 20, 20));
        c.renderer.draw_atlas_quad(*a, {*red, glintfx::gltfx_texture_mirror::none, k_opaque_white},
                                   quad);
        c.renderer.fill_atlas_triangles(*a, glintfx::gltfx_atlas_triangles{*red, box_triangles});
        c.renderer.fill_indexed_atlas_triangles(*a, glintfx::gltfx_atlas_triangles{*red, four},
                                                no_indices);
    });
    // NOLINTEND(bugprone-use-after-move,clang-analyzer-cplusplus.Move) reason: closes the block
    const int moved_painted = painted_in(c, 0, 0, 200, 90);
    report(c, "Q1-c o atlas movido: as quatro chamadas nao pintam nada",
           on_moved.has_value() && moved_painted == 0, "pintados " + std::to_string(moved_painted));
    report(c, "Q1-c o atlas movido: texture_not_open uma vez por chamada, a vazia incluida",
           on_moved.has_value() && on_moved->pieces_refused_texture_not_open == 4 &&
               on_moved->pieces_refused == 4 && on_moved->pieces_submitted == 4,
           on_moved.has_value()
               ? "recusadas " + std::to_string(on_moved->pieces_refused_texture_not_open)
               : "sem relatorio");
    const auto on_new = frame_of(c, [&] {
        c.renderer.draw_atlas_image(b, {*red, glintfx::gltfx_texture_mirror::none, k_opaque_white},
                                    rect(10, 10, 20, 20));
        c.renderer.draw_atlas_quad(b, {*red, glintfx::gltfx_texture_mirror::none, k_opaque_white},
                                   quad);
        c.renderer.fill_atlas_triangles(b, glintfx::gltfx_atlas_triangles{*red, box_triangles});
        c.renderer.fill_indexed_atlas_triangles(b, glintfx::gltfx_atlas_triangles{*red, four},
                                                indices);
    });
    const atlas_reading image_r = read_rect(c, rect(10, 10, 20, 20), k_px_red);
    const atlas_reading quad_r = read_rect(c, rect(60, 10, 50, 40), k_px_red);
    const atlas_reading tri_r = read_rect(c, rect(130, 10, 20, 20), k_px_red);
    const atlas_reading idx_r = read_rect(c, rect(10, 60, 20, 20), k_px_red);
    report(c, "Q1-c o atlas que recebeu pinta as quatro chamadas em vermelho exato",
           on_new.has_value() && on_new->pieces_refused == 0 && image_r.wrong == 0 &&
               quad_r.wrong == 0 && tri_r.wrong == 0 && idx_r.wrong == 0 && image_r.read > 0 &&
               quad_r.read > 0 && tri_r.read > 0 && idx_r.read > 0,
           "lidos " + std::to_string(image_r.read + quad_r.read + tri_r.read + idx_r.read) +
               ", errados " +
               std::to_string(image_r.wrong + quad_r.wrong + tri_r.wrong + idx_r.wrong));
    // Q1-c, strengthened (QA round 1): the texture of b is OPEN and the receipt is another
    // atlas's. Only the receipt refuses it (region_other_atlas), so a facade that drops the
    // receipt paints here; the moved-from atlas above cannot tell the two apart (its texture is
    // already null, so texture_not_open comes from the texture check either way).
    auto other = make_atlas(c, 32, 1, 0);
    if (!other.has_value()) {
        return;
    }
    const auto foreign = add_solid(c, *other, {4, 4}, k_px_green);
    if (!foreign.has_value()) {
        return;
    }
    const glintfx::gltfx_quad_world far_quad{
        {60.0, 100.0}, {110.0, 100.0}, {110.0, 130.0}, {60.0, 130.0}};
    const auto on_other = frame_of(c, [&] {
        c.renderer.draw_atlas_image(b,
                                    {*foreign, glintfx::gltfx_texture_mirror::none, k_opaque_white},
                                    rect(10, 100, 20, 20));
        c.renderer.draw_atlas_quad(
            b, {*foreign, glintfx::gltfx_texture_mirror::none, k_opaque_white}, far_quad);
    });
    const int other_painted = painted_in(c, 0, 90, 200, 60);
    report(c, "Q1-c o recibo de outro atlas sobre a textura aberta: as duas chamadas nao pintam",
           on_other.has_value() && other_painted == 0 &&
               on_other->pieces_refused_region_other_atlas == 2 && on_other->pieces_refused == 2,
           on_other.has_value() ? "pintados " + std::to_string(other_painted) +
                                      ", recusadas por region_other_atlas " +
                                      std::to_string(on_other->pieces_refused_region_other_atlas)
                                : "sem relatorio");
}

// Q5 and T8: in one frame, a quad and a triangle call of a receipt; then the cell is released and a
// green image of another colour takes it; then the frame is sent. Both pieces are painted, none is
// refused, and the pixels show green: the receipt is read at the call and not again, and the kept
// piece shows what the texture holds at the send.
void cell_a4_kept_pieces_show_the_cell_at_the_flush(const cells_context &c) {
    auto atlas = make_atlas(c, 32, 1, 0);
    if (!atlas.has_value()) {
        return;
    }
    const auto red = add_solid(c, *atlas, {4, 4}, k_px_red);
    const auto blue = add_solid(c, *atlas, {4, 4}, k_px_blue);
    if (!red.has_value() || !blue.has_value()) {
        return;
    }
    const glintfx::gltfx_quad_world quad{{20.0, 20.0}, {80.0, 20.0}, {80.0, 60.0}, {20.0, 60.0}};
    const std::array<glintfx::gltfx_textured_vertex_2d, 6> box_triangles{
        a4_vertex({100.0, 20.0}, 0.0, 0.0), a4_vertex({140.0, 20.0}, 4.0, 0.0),
        a4_vertex({140.0, 60.0}, 4.0, 4.0), a4_vertex({100.0, 20.0}, 0.0, 0.0),
        a4_vertex({140.0, 60.0}, 4.0, 4.0), a4_vertex({100.0, 60.0}, 0.0, 4.0),
    };
    c.renderer.begin_frame(
        glintfx::gltfx_frame_2d_desc{.clear_color = glintfx::gltfx_rgba{0.0F, 0.0F, 0.0F, 1.0F}});
    c.renderer.draw_atlas_quad(*atlas, {*red, glintfx::gltfx_texture_mirror::none, k_opaque_white},
                               quad);
    c.renderer.fill_atlas_triangles(*atlas, glintfx::gltfx_atlas_triangles{*red, box_triangles});
    const glintfx::gltfx_rslt<void> released = atlas->release_slot(*red);
    const auto green = add_solid(c, *atlas, {4, 4}, k_px_green);
    const auto finished = c.renderer.finish_frame();
    c.gl.finish();
    if (released.has_error() || !green.has_value()) {
        report(c, "Q5 liberar e tomar a celula", false,
               released.has_error() ? code_name(released.err()) : "add_image recusado");
        return;
    }
    report(c, "Q5 a imagem nova toma a celula liberada (mesmo rect do recibo)",
           green->rect.x == red->rect.x && green->rect.y == red->rect.y,
           "rect antigo (" + std::to_string(red->rect.x) + "," + std::to_string(red->rect.y) +
               ") novo (" + std::to_string(green->rect.x) + "," + std::to_string(green->rect.y) +
               ")");
    const bool two_drawn = finished.has_value() && finished.value().pieces_drawn == 2 &&
                           finished.value().pieces_refused == 0;
    report(c, "Q5 duas pecas pintadas, nenhuma recusada", two_drawn,
           finished.has_value()
               ? "pintadas " + std::to_string(finished.value().pieces_drawn) + ", recusadas " +
                     std::to_string(finished.value().pieces_refused)
               : "sem relatorio");
    // The image written AFTER the calls is green (the colour the atlas holds at the send), and the
    // kept pieces show it on the quad box and on the triangle box.
    const atlas_reading quad_r = read_rect(c, rect(20, 20, 60, 40), k_px_green);
    const atlas_reading tri_r = read_rect(c, rect(100, 20, 40, 40), k_px_green);
    report(c, "Q5 a peca guardada mostra a cor da celula no envio",
           quad_r.read > 0 && quad_r.wrong == 0 && tri_r.read > 0 && tri_r.wrong == 0,
           "quad: lidos " + std::to_string(quad_r.read) + ", errados " +
               std::to_string(quad_r.wrong) + "; triangulos: lidos " + std::to_string(tri_r.read) +
               ", errados " + std::to_string(tri_r.wrong));
}

void run_cells(const cells_context &cells) {
    cell_filter_nearest_edge(cells);
    cell_filter_linear_srgb_order(cells);
    cell_filter_linear_no_dark_halo(cells);
    cell_pixel_art_block_centres(cells);
    cell_pixel_art_seam_band(cells);
    cell_pixel_art_integer_equals_nearest(cells);
    cell_linear_integer_one_equals_nearest(cells);
    cell_pixel_art_matches_linear_when_not_magnified(cells);
    cell_projective_trapezoid(cells);
    cell_attribute_of_q(cells);
    cell_order_a_b_a(cells);
    cell_switches_to_and_from_none(cells);
    cell_mirrors(cells);
    cell_tint(cells);
    cell_textured_triangles_quarters(cells);
    cell_textured_triangles_tint(cells);
    cell_sprite_and_mesh_share_a_draw_call(cells);
    cell_atlas_magnified(cells);
    cell_atlas_minified_half(cells);
    cell_atlas_minified_quarter(cells);
    cell_atlas_reused_place(cells);
    cell_atlas_moves(cells);
    cell_atlas_image_mirrors(cells);
    cell_atlas_image_equals_draw_texture(cells);
    cell_atlas_image_refused_receipts(cells);
    cell_atlas_image_does_not_leak(cells);
    cell_atlas_images_share_a_draw_call(cells);
    cell_atlas_image_layer(cells);
    cell_atlas_image_tint(cells);
    cell_atlas_image_is_not_a_barrier(cells);
    cell_atlas_nine_patch_pixels(cells);
    cell_a4_quad_equals_texture_quad(cells);
    cell_a4_triangles_stay_in_the_cell(cells);
    cell_a4_atlas_triangles_equal_textured_by_hand(cells);
    cell_a4_moved_atlas_four_calls(cells);
    cell_a4_kept_pieces_show_the_cell_at_the_flush(cells);
    cell_np1_nine_parts(cells);
    cell_np2_three_part_frames(cells);
    cell_np3_repeat_modes(cells);
    cell_np4_shrunk_corners(cells);
    cell_np5_no_crack(cells);
    cell_np6_mirrors(cells);
    cell_np7_linear_seam(cells);
    cell_np8_paint_order(cells);
    cell_np9_pixel_art(cells);
    cell_np10_defaults_equal_texture(cells);
    cell_np11_tint(cells);
    cell_np12_refused_frame_paints_nothing(cells);
}

mode_result run_mode(glintfx::gltfx_display &display, bool srgb) {
    const char *mode = srgb ? "on" : "off";
    const glintfx::gltfx_window_desc window_desc{
        .title = "janela de paridade do desenho com textura",
        .application_id = "org.glintfx.draw2d_texture_parity_test",
        .logical_size = {.width = 320, .height = 240},
    };
    glintfx::gltfx_rslt<glintfx::gltfx_window> window_opened =
        glintfx::gltfx_window::open(display, window_desc);
    if (window_opened.has_error()) {
        (void)std::fprintf(stderr,
                           "draw2d_texture_parity_test: FAIL gltfx_window::open(srgb=%s): %s\n",
                           mode, code_name(window_opened.err()).c_str());
        return mode_result::fatal;
    }
    glintfx::gltfx_window window = std::move(window_opened.value());
    mode_result result = mode_result::ran;
    std::optional<glintfx::gltfx_gl_context> context = open_context(window, srgb, result);
    if (!context.has_value()) {
        return result;
    }
    gl_api gl;
    if (context->make_current().has_error() || !load_gl(*context, gl)) {
        return mode_result::fatal;
    }
    if (!srgb) {
        // Once per run (the off mode always runs): who draws these pixels, so a red line names the
        // driver of the machine it ran on (ordem PA4, section 2).
        const auto text = [&gl](gl_enum name) {
            const char *value = reinterpret_cast<const char *>(gl.get_string(name));
            return std::string(value != nullptr ? value : "?");
        };
        (void)std::fprintf(
            stdout, "draw2d_texture_parity_test: GL_VENDOR=%s GL_RENDERER=%s GL_VERSION=%s\n",
            text(k_gl_vendor).c_str(), text(k_gl_renderer).c_str(), text(k_gl_version).c_str());
    }
    glintfx::gltfx_rslt<glintfx::gltfx_renderer_2d> renderer_opened =
        glintfx::gltfx_renderer_2d::open(*context, glintfx::gltfx_renderer_2d_desc{});
    if (renderer_opened.has_error()) {
        (void)std::fprintf(stderr,
                           "draw2d_texture_parity_test: FAIL renderer_2d::open(srgb=%s): %s\n",
                           mode, code_name(renderer_opened.err()).c_str());
        return mode_result::fatal;
    }
    glintfx::gltfx_renderer_2d renderer = std::move(renderer_opened.value());
    renderer.begin_frame(glintfx::gltfx_frame_2d_desc{});
    (void)renderer.finish_frame();
    gl_int viewport[4] = {0, 0, 0, 0};
    gl.get_integerv(k_gl_viewport, viewport);
    if (viewport[2] < 320 || viewport[3] < 240) {
        (void)std::fprintf(
            stderr, "draw2d_texture_parity_test: FAIL superficie menor que a geometria (%d x %d)\n",
            viewport[2], viewport[3]);
        return mode_result::fatal;
    }
    run_cells(cells_context{renderer, gl, srgb, viewport[3], mode});
    return mode_result::ran;
}

} // namespace

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
int main() {
    (void)std::setvbuf(stdout, nullptr, _IONBF, 0);
    glintfx::gltfx_rslt<glintfx::gltfx_display> display_opened = glintfx::gltfx_display::open();
    if (display_opened.has_error()) {
        (void)std::fprintf(stderr, "draw2d_texture_parity_test: gltfx_display::open() failed: %s\n",
                           code_name(display_opened.err()).c_str());
        return EXIT_FAILURE;
    }
    glintfx::gltfx_display display = std::move(display_opened.value());
    // The surface that does not encode (the option off, the default every driver has), then the
    // one that does (on), whose refusal by name is a declared absence.
    if (run_mode(display, false) != mode_result::ran) {
        return fail("o modo srgb_framebuffer=off (o padrao) tem de rodar em todo driver");
    }
    const mode_result on = run_mode(display, true);
    if (on == mode_result::fatal) {
        return fail(
            "o modo srgb_framebuffer=on falhou por outro motivo que nao a falta de suporte");
    }
    (void)std::fprintf(stdout, "MEASURED draw2d_texture_parity_test.srgb_on_cells_absent=%d\n",
                       on == mode_result::absent ? 1 : 0);
    // Piso de varredura nao-vazia (GODS_LAWS.md GL-40): a run that checked nothing is not a pass.
    (void)std::fprintf(stdout,
                       "draw2d_texture_parity_test: %d celula(s) conferida(s), %d reprovada(s)\n",
                       g_cells, g_failures);
    if (g_cells < 72) {
        return fail("menos celulas do que o piso (varredura quebrada)");
    }
    return g_failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
