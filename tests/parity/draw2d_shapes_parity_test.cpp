// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include <glintfx/core/color.hpp>
#include <glintfx/core/ellipse.hpp>
#include <glintfx/core/err.hpp>
#include <glintfx/core/polygon.hpp>
#include <glintfx/core/segment.hpp>
#include <glintfx/core/transform.hpp>
#include <glintfx/core/vec2.hpp>
#include <glintfx/draw2d/fill_rule.hpp>
#include <glintfx/draw2d/frame_2d_report.hpp>
#include <glintfx/draw2d/renderer_2d.hpp>
#include <glintfx/draw2d/stroke.hpp>
#include <glintfx/draw2d/vertex_2d.hpp>
#include <glintfx/platform/gl/context.hpp>
#include <glintfx/platform/window/display.hpp>
#include <glintfx/platform/window/window.hpp>

// draw2d_shapes_parity_test.cpp - R2D-SHAPES, fatia S2b (docs/plano-fechamento-w8-r19.md, §3 S2b):
// the triangle methods of the 2D layer through the PUBLIC API only, READ BACK AS PIXELS from a real
// surface. ONE file, no #if, no harness: the Windows side links it into an add_executable() target
// (tests/CMakeLists.txt, if(WIN32)); the Linux side runs it as a container fixture of this exact
// name, inside a nested compositor (GODS_LAWS.md GL-09), never on the live session.
//
// THE CRITERIA ARE FIXED HERE, BEFORE THE DATA EXISTS (GODS_LAWS.md L-43), and asserted on both
// systems:
//   - fill_triangles(): a triangle whose vertices are red, green and blue, read at the pixel
//   (20,20)
//     inside it: the three channels are above 0 and below 255 (the colour is interpolated and the
//     triangle was painted); the pixel (100,100), outside it, is the clear colour, black;
//   - the order of submission: a blue square submitted AFTER the triangle, over (20,20), leaves
//   that
//     pixel exactly blue;
//   - the refusals of one frame are counted per CALL (D-W8-287): five refused calls with five
//     reasons (the six-vertex call with one NaN counts once, not per triangle), one accepted
//     triangle, and two empty calls that are not pieces. The report reads 6 submitted, 1 drawn,
//     5 refused, first_refusal count_not_multiple_of_three, the counter of each reason, and the sum
//     of the seven per-reason counters equals pieces_refused;
//   - a call with no frame open is counted as dropped outside the frame in the NEXT report, and an
//     empty call outside the frame is not counted at all;
//   - stroke_line() (fatia S3), white on black: a horizontal line 4 pixels thick in PIXEL unit,
//     under a zoom of 3, covers exactly 4 rows of a column (rows 58 to 61), never 12 nor 2; the
//     same line in WORLD unit covers 12 (rows 54 to 65); at the end of a line 10 pixels thick, the
//     pixel 3 past the end is black with `flat` and white with `square` and `rounded`, the pixel 6
//     past it is black with `square` and `rounded`, and the pixel (4, 4) past the end corner is
//     white with `square` and black with `rounded` (outside the half disc of radius 5);
//   - a line of zero thickness is a drawn piece that covers no pixel, and a NaN thickness and an
//     unknown cap are refused, one count each.
//   - stroke_rect() (fatia S4), on black: an outline white with alpha 0.5, 4 pixels thick,
//     centered on the rectangle from (10,10) to (50,30), has the SAME value at the four corner
//     pixels (9,9), (50,9), (9,30) and (50,30) as at the middle of a side (30,9), within one level
//     per channel, and that value is neither black nor white: no corner pixel is covered twice; the
//     hole and the outside stay black;
//   - the same rectangle in world unit from (20,40) to (50,60), 3 thick, under a zoom of 2: on row
//     100, centered covers columns 37 to 42, inside 40 to 45 and outside 34 to 39, and the column
//     past each end is black; in pixel unit, 4 thick, centered covers 38 to 41;
//   - an inside outline whose thickness reaches the middle of the rectangle fills it (no hole),
//     one of
//     zero thickness covers no pixel, and a negative width and an unknown alignment are refused,
//     one count each.
//   - fill_ellipse() (fatia S5-C1), white on black: a circle of radius 30 centred at (80,60) has
//     the pixels (80,60) and (101,75) white (26.5 from the centre) and (112,60) and (103,83) black
//     (32 and 33.2 from it); one piece drawn;
//   - open() refuses curve_max_error_pixels NaN and zero by name (invalid_argument,
//     "curve_max_error_pixels"); a renderer opened with 8 draws the same circle as a pentagon
//     (ceil(pi / acos(1 - 8 / 30)) = 5 segments, a vertex at +x): (101,75), inside the circle but
//     past the edge of the pentagon (26.5 from the centre against 24.27 across it), is black, and
//     (107,60), near the vertex, and the centre stay white;
//   - stroke_ellipse() (fatia S5-C1): white with alpha 0.5, 16 pixels thick in pixel unit, around
//     the ellipse of radii 60 and 10 centred at (160,120): the curve bends tighter than half the
//     thickness near the ends of the long axis (10^2 / 60 = 1.67 < 8 < 10), and the band reads, at
//     (200,120), (205,120), (210,120), (218,120) and (225,120), the same value as at (160,110), the
//     middle of the top of the band, within one level per channel, neither black nor white (no
//     pixel covered twice); the hole (160,119) and the outside (160,100) and (230,120) are black.
//   - the layer of an ellipse (fatia S5-C1-fix1): a white circle of radius 30 centred at (80,60)
//     and a white outline 8 pixels thick in pixel unit around the circle of radius 30 centred at
//     (220,120), both in layer 1, then a blue square in layer 0 over each, submitted AFTER them:
//     the centre (80,60) and the band (250,120) stay white, and (115,75) and (268,128), in the
//     squares but off both ellipses, are blue;
//   - open() checks the context before the curve distance: a context that is not open, with a
//     NaN curve_max_error_pixels, is refused naming "context".
// fill_polygon() (R2D-FILL-POLYGON P9, Emenda 22 of ordem-fill-polygon-p4-custo.md), READ BACK AS
// PIXELS: eight scenes, each drawn ALONE in its own frame. THE EXPECTED VALUES ARE FIXED HERE,
// computed by hand before the first run (GODS_LAWS.md L-43). Every pixel read is at least 2 px
// from every edge; the distance is written next to each pixel.
//   1. concave arrow, red, nonzero: outline (80,20) (120,60) (100,60) (100,100) (60,100) (60,60)
//      (40,60). (80,40) is in the head, 14.1 px from both head sides: RED. (80,80) is in the shaft,
//      20 px from x=60, x=100 and y=100: RED. (106,80) is in the notch, inside the convex hull but
//      outside the arrow, 6 px from the shaft side x=100: BLACK.
//   2. square with a hole, red, nonzero: outer (20,20) (120,20) (120,120) (20,120), signed area
//      +10000; hole (50,50) (50,90) (90,90) (90,50), signed area -1600 (opposite sense). (30,70),
//      10 px from x=20 and 20 px from the hole: RED. (70,70), the centre of the hole, 20 px from
//      every hole side: BLACK.
//   3. five-point star {5/2}, red: vertices (240,50) (281.1,176.6) (173.4,98.4) (306.6,98.4)
//      (198.9,176.6), in that order, circumradius 70 around (240,120). The inner pentagon has
//      circumradius 26.7 and apothem 21.6. Nonzero: (240,120), the centre of the inner pentagon
//      (winding 2), 21.6 px from its sides: RED; (240,60), inside the top point, 3.1 px from both
//      of its sides: RED. Even-odd: (240,120): BLACK; (240,60): RED.
//   4. two holes touching at one corner, red, nonzero: outer (160,130) (310,130) (310,230)
//      (160,230), signed area +15000; hole A (180,150) (180,180) (210,180) (210,150), signed area
//      -900; hole B (210,180) (210,210) (240,210) (240,180), signed area -1800. Centre of A
//      (195,165), 15 px from its sides: BLACK. Centre of B (225,195), 15 px from its sides: BLACK.
//      (170,200), 10 px from x=160 and 22 px from the nearest corner of A: RED.
//   5. a hole that shares a side with the outline, red, nonzero: outer (20,20) (140,20) (140,140)
//      (20,140); hole (100,40) (100,80) (140,80) (140,40), shares the side x=140 for y 40 to 80,
//      opposite sense. (120,60), 20 px from every hole side: BLACK. (30,80), 10 px from x=20: RED.
//   6. translucent, white at alpha 0.5 over black: one painted pixel reads 127.5, so 127 or 128.
//      Nothing is painted twice: a pixel covered twice would read 191 or 192, and must not appear.
//      6a: the star of 3, nonzero. The pixels INSIDE the shape (winding number not zero) whose
//      centre is more than 1.5 px from the outline are counted (hand estimate: area about 5500 px
//      less a band of about 760 px, so about 4500; the floor is 500). The reference (240,120) reads
//      127 or 128 in each channel, and EVERY counted pixel is within one level of it. 6b: comb of
//      eight teeth, outline (20,200) (20,100) (35,100) (35,160) (55,160) (55,100) (70,100) (70,160)
//      (90,160) (90,100) (105,100) (105,160) (125,160) (125,100) (140,100) (140,160) (160,160)
//      (160,100) (175,100) (175,160) (195,160) (195,100) (210,100) (210,160) (230,160) (230,100)
//      (245,100) (245,160) (265,160) (265,100) (280,100) (280,200). Hand estimate about 15000
//      counted pixels (floor 500). The reference (150,180) reads 127 or 128, 20 px from y=200 and
//      22 px from (140,160), and every counted pixel is within one level.
//   7. the arrow of 1 under the batch transform {translation (30,20), scale 2}: pixel = 2 * world +
//      (30,20). The arrow's vertices become (190,60) (270,140) (230,140) (230,220) (150,220)
//      (150,140) (110,140), all inside the surface. (80,40) becomes (190,100): RED, 28 px from the
//      sides. (80,80) becomes (190,180): RED. (106,80) becomes (242,180): BLACK, 12 px from x=230.
//   8. the report of one frame: a valid square (20,180) (60,180) (60,220) (20,220), red. A refused
//      call on the square (200,20) (260,20) (260,60) (200,60), contour_ends (4,2,4): it decreases.
//      An empty call (no points, no contour_ends) is not a piece. Expected report: submitted 2,
//      drawn 1, refused 1, pieces_refused_invalid_contour_ends 1, first_refusal
//      invalid_contour_ends. The valid square's pixel (40,200), 20 px from its sides: RED. The
//      control pixel (230,40), inside the refused call's square: BLACK.
// Cells C18 to C41 are these 24 readings. The floor of cells becomes 68 (44 before, C1 to C17).
// Geometry assumes a scale factor of 1: pixels are the numbers written below (as in
// draw2d_parity_test.cpp). The surface is 320 by 240.

namespace {

using gl_enum = unsigned int;
using gl_int = int;
using gl_sizei = int;

constexpr gl_enum k_gl_viewport = 0x0BA2;
constexpr gl_enum k_gl_rgba = 0x1908;
constexpr gl_enum k_gl_unsigned_byte = 0x1401;

// The GL entry points the cells need, resolved through the PUBLIC gltfx_gl_context::proc_address().
struct gl_api {
    void (*get_integerv)(gl_enum, gl_int *) = nullptr;
    void (*read_pixels)(gl_int, gl_int, gl_sizei, gl_sizei, gl_enum, gl_enum, void *) = nullptr;
};

template <typename F> bool resolve(glintfx::gltfx_gl_context &context, const char *name, F &out) {
    void *address = context.proc_address(name);
    if (address == nullptr) {
        (void)std::fprintf(
            stderr, "draw2d_shapes_parity_test: FAIL %s nao resolvido pelo contexto\n", name);
        return false;
    }
    out = reinterpret_cast<F>(address);
    return true;
}

bool load_gl(glintfx::gltfx_gl_context &context, gl_api &gl) {
    return resolve(context, "glGetIntegerv", gl.get_integerv) &&
           resolve(context, "glReadPixels", gl.read_pixels);
}

struct pixel {
    int red = 0;
    int green = 0;
    int blue = 0;
};

// Everything a cell needs: the renderer under test, the GL entry points and the surface height
// (glReadPixels counts rows from the BOTTOM, the drawing from the top).
struct session {
    glintfx::gltfx_renderer_2d &renderer;
    const gl_api &gl;
    int height = 0;
};

int g_cells = 0;
int g_failures = 0;

void cell(bool ok, const char *name) {
    ++g_cells;
    if (!ok) {
        ++g_failures;
        (void)std::fprintf(stderr, "draw2d_shapes_parity_test: FAIL %s\n", name);
    }
}

pixel read_at(const session &s, int x, int y) {
    unsigned char rgba[4] = {0, 0, 0, 0};
    s.gl.read_pixels(x, s.height - 1 - y, 1, 1, k_gl_rgba, k_gl_unsigned_byte, rgba);
    return pixel{rgba[0], rgba[1], rgba[2]};
}

bool is_exact(const pixel &got, int red, int green, int blue) {
    return got.red == red && got.green == green && got.blue == blue;
}

// Strictly inside the channel range, all three: the colour was interpolated, not left at zero.
bool is_interpolated(const pixel &got) {
    return got.red > 0 && got.green > 0 && got.blue > 0 && got.red < 255 && got.green < 255 &&
           got.blue < 255;
}

glintfx::gltfx_vertex_2d_world vertex(double x, double y, glintfx::gltfx_rgba color) {
    return glintfx::gltfx_vertex_2d_world{glintfx::gltfx_vec2_world{x, y}, color};
}

// The three corners of the triangle, one colour each, and its pixels of interest.
glintfx::gltfx_vertex_2d_world corner(int which) {
    constexpr glintfx::gltfx_rgba red{1.0F, 0.0F, 0.0F, 1.0F};
    constexpr glintfx::gltfx_rgba green{0.0F, 1.0F, 0.0F, 1.0F};
    constexpr glintfx::gltfx_rgba blue{0.0F, 0.0F, 1.0F, 1.0F};
    if (which == 0) {
        return vertex(10.0, 10.0, red);
    }
    if (which == 1) {
        return vertex(110.0, 10.0, green);
    }
    return vertex(10.0, 110.0, blue);
}

void draw_triangle(glintfx::gltfx_renderer_2d &renderer) {
    const glintfx::gltfx_vertex_2d_world triangle[3] = {corner(0), corner(1), corner(2)};
    renderer.fill_triangles(triangle, glintfx::gltfx_draw_layer{});
}

// C1: the triangle is painted, and a piece submitted AFTER it covers it on the same layer.
void cell_triangle_and_order(const session &s) {
    s.renderer.begin_frame(glintfx::gltfx_frame_2d_desc{});
    draw_triangle(s.renderer);
    s.renderer.fill_rect(glintfx::gltfx_rect_world{{15.0, 15.0}, {10.0, 10.0}},
                         glintfx::gltfx_rgba{0.0F, 0.0F, 1.0F, 1.0F});
    const auto finished = s.renderer.finish_frame();
    cell(finished.has_value(), "C1 finish_frame() com o triangulo e o quadrado tem valor");
    cell(is_exact(read_at(s, 20, 20), 0, 0, 255),
         "C1 o quadrado azul, enviado depois, cobre o triangulo em (20,20)");
    cell(is_exact(read_at(s, 100, 100), 0, 0, 0),
         "C1 o fundo fora do triangulo e a cor de limpeza, preto");
}

// C2: the triangle alone, painted with its colours interpolated, and one piece in the report.
void cell_triangle_alone(const session &s) {
    s.renderer.begin_frame(glintfx::gltfx_frame_2d_desc{});
    draw_triangle(s.renderer);
    const auto finished = s.renderer.finish_frame();
    cell(finished.has_value(), "C2 finish_frame() com so o triangulo tem valor");
    cell(is_interpolated(read_at(s, 20, 20)),
         "C2 o triangulo pinta (20,20) com as tres cores interpoladas (nenhuma a zero)");
    cell(is_exact(read_at(s, 100, 100), 0, 0, 0), "C2 (100,100) continua preto, fora do triangulo");
    if (finished.has_value()) {
        const glintfx::gltfx_frame_2d_report &report = finished.value();
        cell(report.pieces_submitted == 1 && report.pieces_drawn == 1 && report.pieces_refused == 0,
             "C2 o relatorio conta 1 peca enviada, 1 desenhada e nenhuma recusada");
    }
}

// C3: five refusals with five reasons, one accepted triangle, two empty calls. The counters add up.
void cell_refusals(const session &s) {
    const glintfx::gltfx_vertex_2d_world quad[4] = {
        vertex(0.0, 0.0, {1.0F, 1.0F, 1.0F, 1.0F}), vertex(10.0, 0.0, {1.0F, 1.0F, 1.0F, 1.0F}),
        vertex(10.0, 10.0, {1.0F, 1.0F, 1.0F, 1.0F}), vertex(0.0, 10.0, {1.0F, 1.0F, 1.0F, 1.0F})};
    const double not_a_number = std::numeric_limits<double>::quiet_NaN();
    const glintfx::gltfx_vertex_2d_world hexagon[6] = {
        corner(0), corner(1),
        corner(2), corner(0),
        corner(1), vertex(not_a_number, 0.0, glintfx::gltfx_rgba{1.0F, 1.0F, 1.0F, 1.0F})};
    const float infinity = std::numeric_limits<float>::infinity();
    const glintfx::gltfx_vertex_2d_world infinite_colour[3] = {
        corner(0), corner(1), vertex(0.0, 110.0, glintfx::gltfx_rgba{1.0F, infinity, 1.0F, 1.0F})};
    const std::uint32_t out_of_range[3] = {0U, 1U, 4U};
    const std::uint32_t two_indices[2] = {0U, 1U};

    s.renderer.begin_frame(glintfx::gltfx_frame_2d_desc{});
    s.renderer.fill_triangles(quad, glintfx::gltfx_draw_layer{});                       // R1
    s.renderer.fill_indexed_triangles(quad, out_of_range, glintfx::gltfx_draw_layer{}); // R2
    s.renderer.fill_triangles(hexagon, glintfx::gltfx_draw_layer{});                    // R3
    s.renderer.fill_triangles(infinite_colour, glintfx::gltfx_draw_layer{});            // R4
    s.renderer.fill_indexed_triangles(infinite_colour, two_indices,
                                      glintfx::gltfx_draw_layer{}); // R5
    draw_triangle(s.renderer);                                      // accepted
    s.renderer.fill_triangles(std::span<const glintfx::gltfx_vertex_2d_world>{},
                              glintfx::gltfx_draw_layer{}); // empty
    // Empty by its indices: three vertices and no index (the table's cell 11), not a refused call.
    const glintfx::gltfx_vertex_2d_world three[3] = {corner(0), corner(1), corner(2)};
    s.renderer.fill_indexed_triangles(three, std::span<const std::uint32_t>{},
                                      glintfx::gltfx_draw_layer{}); // empty
    const auto finished = s.renderer.finish_frame();
    if (!finished.has_value()) {
        cell(false, "C3 finish_frame() com as recusas tem valor");
        return;
    }
    const glintfx::gltfx_frame_2d_report &report = finished.value();
    cell(report.pieces_submitted == 6 && report.pieces_drawn == 1 && report.pieces_refused == 5,
         "C3 o relatorio conta 6 enviadas, 1 desenhada e 5 recusadas (uma por chamada)");
    cell(report.first_refusal == glintfx::gltfx_draw_2d_refusal::count_not_multiple_of_three,
         "C3 a primeira recusa e count_not_multiple_of_three");
    cell(report.pieces_refused_count_not_multiple_of_three == 2 &&
             report.pieces_refused_index_out_of_range == 1 &&
             report.pieces_refused_not_a_number == 1 && report.pieces_refused_infinite == 1,
         "C3 cada motivo recusado aparece no seu contador");
    const std::uint64_t reasons =
        report.pieces_refused_not_a_number + report.pieces_refused_infinite +
        report.pieces_refused_negative_size + report.pieces_refused_index_out_of_range +
        report.pieces_refused_count_not_multiple_of_three + report.pieces_refused_unknown_option +
        report.pieces_refused_too_many_vertices + report.pieces_refused_pixel_position_out_of_range;
    cell(reasons == report.pieces_refused, "C3 a soma dos oito motivos e igual a pieces_refused");
}

// C4: a call with no frame open is counted in the next report; an empty call is not counted at all.
void cell_outside_frame(const session &s) {
    draw_triangle(s.renderer);
    s.renderer.fill_triangles(std::span<const glintfx::gltfx_vertex_2d_world>{},
                              glintfx::gltfx_draw_layer{});
    s.renderer.begin_frame(glintfx::gltfx_frame_2d_desc{});
    const auto finished = s.renderer.finish_frame();
    cell(finished.has_value() && finished.value().pieces_dropped_outside_frame == 1,
         "C4 a chamada sem quadro aberto conta 1 fora do quadro, e a vazia nao conta");
}

// The white pixels of column `x` from row `first` to row `last`, both included.
int white_rows(const session &s, int x, int first, int last) {
    int count = 0;
    for (int y = first; y <= last; ++y) {
        if (is_exact(read_at(s, x, y), 255, 255, 255)) {
            ++count;
        }
    }
    return count;
}

constexpr glintfx::gltfx_rgba k_white{1.0F, 1.0F, 1.0F, 1.0F};

glintfx::gltfx_line_style line_style(double thickness, glintfx::gltfx_stroke_unit unit,
                                     glintfx::gltfx_line_cap cap) {
    glintfx::gltfx_line_style style;
    style.stroke.thickness = thickness;
    style.stroke.unit = unit;
    style.cap = cap;
    return style;
}

// The line of C5 and C6, from world (10,20) to (40,20), under a zoom of 3: pixels (30,60) to
// (120,60).
void draw_zoomed_line(const session &s, glintfx::gltfx_stroke_unit unit) {
    s.renderer.begin_frame(glintfx::gltfx_frame_2d_desc{});
    s.renderer.begin_batch(glintfx::gltfx_transform{
        .translation = {0.0, 0.0}, .rotation = {0.0}, .scale = {3.0, 3.0}});
    s.renderer.stroke_line(glintfx::gltfx_segment_world{{10.0, 20.0}, {40.0, 20.0}},
                           line_style(4.0, unit, glintfx::gltfx_line_cap::flat), k_white);
}

// C5: pixel unit, thickness 4, zoom 3: 4 rows (58 to 61), whatever the zoom.
void cell_line_pixel_unit(const session &s) {
    draw_zoomed_line(s, glintfx::gltfx_stroke_unit::pixel);
    const auto finished = s.renderer.finish_frame();
    cell(finished.has_value(), "C5 finish_frame() com a linha em pixel tem valor");
    cell(white_rows(s, 75, 50, 70) == 4, "C5 a coluna 75 tem 4 linhas brancas, nem 12 nem 2");
    cell(is_exact(read_at(s, 75, 58), 255, 255, 255) &&
             is_exact(read_at(s, 75, 61), 255, 255, 255) && is_exact(read_at(s, 75, 57), 0, 0, 0) &&
             is_exact(read_at(s, 75, 62), 0, 0, 0),
         "C5 as linhas brancas sao 58 a 61, e 57 e 62 sao pretas");
}

// C6: world unit, thickness 4, zoom 3: 12 rows (54 to 65).
void cell_line_world_unit(const session &s) {
    draw_zoomed_line(s, glintfx::gltfx_stroke_unit::world);
    const auto finished = s.renderer.finish_frame();
    cell(finished.has_value() && white_rows(s, 75, 40, 80) == 12,
         "C6 em mundo, a coluna 75 tem 12 linhas brancas (4 vezes o zoom 3)");
    cell(is_exact(read_at(s, 75, 54), 255, 255, 255) &&
             is_exact(read_at(s, 75, 65), 255, 255, 255) && is_exact(read_at(s, 75, 53), 0, 0, 0) &&
             is_exact(read_at(s, 75, 66), 0, 0, 0),
         "C6 as linhas brancas sao 54 a 65, e 53 e 66 sao pretas");
}

// The line of C7: pixels (100,150) to (140,150), 10 pixels thick, no transform.
void draw_capped_line(const session &s, glintfx::gltfx_line_cap cap) {
    s.renderer.begin_frame(glintfx::gltfx_frame_2d_desc{});
    s.renderer.stroke_line(glintfx::gltfx_segment_world{{100.0, 150.0}, {140.0, 150.0}},
                           line_style(10.0, glintfx::gltfx_stroke_unit::pixel, cap), k_white);
    (void)s.renderer.finish_frame();
}

// C7: the three caps at the end of the line.
void cell_line_caps(const session &s) {
    const auto white = [&s](int x, int y) { return is_exact(read_at(s, x, y), 255, 255, 255); };
    const auto black = [&s](int x, int y) { return is_exact(read_at(s, x, y), 0, 0, 0); };
    draw_capped_line(s, glintfx::gltfx_line_cap::flat);
    cell(white(138, 150) && black(143, 150), "C7 flat: (138,150) branco, (143,150) preto");
    draw_capped_line(s, glintfx::gltfx_line_cap::square);
    cell(white(143, 150) && black(146, 150) && white(144, 154),
         "C7 square: (143,150) e (144,154) brancos, (146,150) preto");
    draw_capped_line(s, glintfx::gltfx_line_cap::rounded);
    cell(white(143, 150) && black(146, 150) && black(144, 154),
         "C7 rounded: (143,150) branco, (146,150) e (144,154) pretos");
}

// C8: a line of zero thickness is drawn and covers nothing; two refusals, one count each.
void cell_line_report(const session &s) {
    glintfx::gltfx_line_style unknown =
        line_style(4.0, glintfx::gltfx_stroke_unit::pixel, glintfx::gltfx_line_cap::flat);
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: the cast is the case
    unknown.cap = static_cast<glintfx::gltfx_line_cap>(9);
    const glintfx::gltfx_segment_world line{{60.0, 100.0}, {90.0, 100.0}};
    s.renderer.begin_frame(glintfx::gltfx_frame_2d_desc{});
    s.renderer.stroke_line(
        line, line_style(0.0, glintfx::gltfx_stroke_unit::pixel, glintfx::gltfx_line_cap::flat),
        k_white);
    s.renderer.stroke_line(line,
                           line_style(std::numeric_limits<double>::quiet_NaN(),
                                      glintfx::gltfx_stroke_unit::pixel,
                                      glintfx::gltfx_line_cap::flat),
                           k_white);
    s.renderer.stroke_line(line, unknown, k_white);
    const auto finished = s.renderer.finish_frame();
    cell(finished.has_value() && finished.value().pieces_submitted == 3 &&
             finished.value().pieces_drawn == 1 && finished.value().pieces_refused == 2 &&
             finished.value().pieces_refused_not_a_number == 1 &&
             finished.value().pieces_refused_unknown_option == 1,
         "C8 3 linhas: 1 desenhada (espessura zero), 1 NaN e 1 ponta desconhecida recusadas");
    cell(is_exact(read_at(s, 75, 100), 0, 0, 0) && is_exact(read_at(s, 75, 99), 0, 0, 0),
         "C8 a linha de espessura zero nao cobre pixel nenhum");
}

// Within one level per channel: the same coverage, read through the driver's rounding.
bool within_one_level(const pixel &got, const pixel &want) {
    const auto close = [](int a, int b) { return a - b <= 1 && b - a <= 1; };
    return close(got.red, want.red) && close(got.green, want.green) && close(got.blue, want.blue);
}

glintfx::gltfx_rect_outline_style outline_style(double thickness, glintfx::gltfx_stroke_unit unit,
                                                glintfx::gltfx_stroke_align align) {
    return glintfx::gltfx_rect_outline_style{glintfx::gltfx_stroke{thickness, unit}, align};
}

// C9: the half-transparent corner (D-W8-06, D-W8-271).
void cell_rect_corner(const session &s) {
    s.renderer.begin_frame(glintfx::gltfx_frame_2d_desc{});
    s.renderer.stroke_rect(glintfx::gltfx_rect_world{{10.0, 10.0}, {40.0, 20.0}},
                           outline_style(4.0, glintfx::gltfx_stroke_unit::pixel,
                                         glintfx::gltfx_stroke_align::centered),
                           glintfx::gltfx_rgba{1.0F, 1.0F, 1.0F, 0.5F});
    const auto finished = s.renderer.finish_frame();
    const pixel side = read_at(s, 30, 9);
    cell(finished.has_value() && side.red > 0 && side.red < 255,
         "C9 o meio do lado (30,9) e o branco meio transparente sobre preto, nem preto nem branco");
    cell(within_one_level(read_at(s, 9, 9), side) && within_one_level(read_at(s, 50, 9), side) &&
             within_one_level(read_at(s, 9, 30), side) &&
             within_one_level(read_at(s, 50, 30), side),
         "C9 os quatro cantos tem o valor do meio do lado: nenhum canto coberto duas vezes");
    cell(is_exact(read_at(s, 30, 20), 0, 0, 0) && is_exact(read_at(s, 30, 5), 0, 0, 0),
         "C9 o buraco (30,20) e o lado de fora (30,5) continuam pretos");
}

// The rectangle of C10 and C11, from world (20,40) to (50,60), under a zoom of 2: pixels (40,80) to
// (100,120). True when row 100 is white from column `first` to column `last` and black just past
// both.
bool row_100_white_from(const session &s, int first, int last) {
    return is_exact(read_at(s, first - 1, 100), 0, 0, 0) &&
           is_exact(read_at(s, first, 100), 255, 255, 255) &&
           is_exact(read_at(s, last, 100), 255, 255, 255) &&
           is_exact(read_at(s, last + 1, 100), 0, 0, 0);
}

void draw_zoomed_outline(const session &s, double thickness, glintfx::gltfx_stroke_unit unit,
                         glintfx::gltfx_stroke_align align) {
    s.renderer.begin_frame(glintfx::gltfx_frame_2d_desc{});
    s.renderer.begin_batch(glintfx::gltfx_transform{
        .translation = {0.0, 0.0}, .rotation = {0.0}, .scale = {2.0, 2.0}});
    s.renderer.stroke_rect(glintfx::gltfx_rect_world{{20.0, 40.0}, {30.0, 20.0}},
                           outline_style(thickness, unit, align), k_white);
    (void)s.renderer.finish_frame();
}

// C10: the three alignments in world unit, 3 thick under a zoom of 2: 6 columns each.
void cell_rect_alignments(const session &s) {
    const auto world = glintfx::gltfx_stroke_unit::world;
    draw_zoomed_outline(s, 3.0, world, glintfx::gltfx_stroke_align::centered);
    cell(row_100_white_from(s, 37, 42), "C10 centrado, mundo 3 sob zoom 2: colunas 37 a 42");
    draw_zoomed_outline(s, 3.0, world, glintfx::gltfx_stroke_align::inside);
    cell(row_100_white_from(s, 40, 45), "C10 dentro, mundo 3 sob zoom 2: colunas 40 a 45");
    draw_zoomed_outline(s, 3.0, world, glintfx::gltfx_stroke_align::outside);
    cell(row_100_white_from(s, 34, 39), "C10 fora, mundo 3 sob zoom 2: colunas 34 a 39");
}

// C11: pixel unit, 4 thick under a zoom of 2: 4 columns, whatever the zoom.
void cell_rect_pixel_unit(const session &s) {
    draw_zoomed_outline(s, 4.0, glintfx::gltfx_stroke_unit::pixel,
                        glintfx::gltfx_stroke_align::centered);
    cell(row_100_white_from(s, 38, 41), "C11 pixel 4 sob zoom 2: colunas 38 a 41, nem 8 nem 2");
}

// C12: no hole when an inside outline reaches the middle, zero thickness covers nothing, two
// refusals.
void cell_rect_report(const session &s) {
    const auto pixel_unit = glintfx::gltfx_stroke_unit::pixel;
    glintfx::gltfx_rect_outline_style unknown =
        outline_style(4.0, pixel_unit, glintfx::gltfx_stroke_align::centered);
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: the cast is the case
    unknown.align = static_cast<glintfx::gltfx_stroke_align>(9);
    s.renderer.begin_frame(glintfx::gltfx_frame_2d_desc{});
    s.renderer.stroke_rect(glintfx::gltfx_rect_world{{150.0, 20.0}, {6.0, 30.0}},
                           outline_style(4.0, pixel_unit, glintfx::gltfx_stroke_align::inside),
                           k_white);
    s.renderer.stroke_rect(glintfx::gltfx_rect_world{{200.0, 100.0}, {30.0, 20.0}},
                           outline_style(0.0, pixel_unit, glintfx::gltfx_stroke_align::centered),
                           k_white);
    s.renderer.stroke_rect(glintfx::gltfx_rect_world{{200.0, 100.0}, {-1.0, 20.0}},
                           outline_style(4.0, pixel_unit, glintfx::gltfx_stroke_align::centered),
                           k_white);
    s.renderer.stroke_rect(glintfx::gltfx_rect_world{{200.0, 100.0}, {30.0, 20.0}}, unknown,
                           k_white);
    const auto finished = s.renderer.finish_frame();
    cell(finished.has_value() && finished.value().pieces_submitted == 4 &&
             finished.value().pieces_drawn == 2 && finished.value().pieces_refused == 2 &&
             finished.value().pieces_refused_negative_size == 1 &&
             finished.value().pieces_refused_unknown_option == 1,
         "C12 4 contornos: 2 desenhados (cheio e espessura zero), 1 negativo e 1 desconhecido");
    cell(is_exact(read_at(s, 152, 35), 255, 255, 255) &&
             is_exact(read_at(s, 153, 35), 255, 255, 255) &&
             is_exact(read_at(s, 200, 100), 0, 0, 0) && is_exact(read_at(s, 215, 100), 0, 0, 0),
         "C12 o contorno de dentro que alcanca o meio enche o retangulo; o de espessura zero nao "
         "cobre nada");
}

// C13: a filled circle, white on black (S5-C1).
void cell_ellipse_fill(const session &s) {
    s.renderer.begin_frame(glintfx::gltfx_frame_2d_desc{});
    s.renderer.fill_ellipse(glintfx::gltfx_ellipse_world{{80.0, 60.0}, 30.0, 30.0, {0.0}}, k_white);
    const auto finished = s.renderer.finish_frame();
    cell(finished.has_value() && finished.value().pieces_drawn == 1,
         "C13 o circulo cheio e uma peca desenhada");
    cell(is_exact(read_at(s, 80, 60), 255, 255, 255) &&
             is_exact(read_at(s, 101, 75), 255, 255, 255),
         "C13 o centro (80,60) e (101,75), a 26,5 do centro, brancos");
    cell(is_exact(read_at(s, 112, 60), 0, 0, 0) && is_exact(read_at(s, 103, 83), 0, 0, 0),
         "C13 (112,60) e (103,83), a 32 e 33,2 do centro, pretos");
}

// True when open() refuses `pixels` as invalid_argument naming the field.
bool open_refuses_curve_error(glintfx::gltfx_gl_context &context, double pixels) {
    glintfx::gltfx_renderer_2d_desc desc{};
    desc.curve_max_error_pixels = pixels;
    const auto opened = glintfx::gltfx_renderer_2d::open(context, desc);
    return opened.has_error() && opened.err().code() == glintfx::gltfx_err_code::invalid_argument &&
           opened.err().rejected_value() == "curve_max_error_pixels";
}

// C14: the curve distance of open(), refused by name, and read: 8 pixels draw the pentagon.
void cell_ellipse_curve_error(const session &s, glintfx::gltfx_gl_context &context) {
    cell(open_refuses_curve_error(context, std::numeric_limits<double>::quiet_NaN()),
         "C14 open() recusa curve_max_error_pixels NaN pelo nome");
    cell(open_refuses_curve_error(context, 0.0),
         "C14 open() recusa curve_max_error_pixels zero pelo nome");
    glintfx::gltfx_renderer_2d_desc coarse{};
    coarse.curve_max_error_pixels = 8.0;
    auto opened = glintfx::gltfx_renderer_2d::open(context, coarse);
    bool pentagon = false;
    if (opened.has_value()) {
        glintfx::gltfx_renderer_2d renderer = std::move(opened.value());
        renderer.begin_frame(glintfx::gltfx_frame_2d_desc{});
        renderer.fill_ellipse(glintfx::gltfx_ellipse_world{{80.0, 60.0}, 30.0, 30.0, {0.0}},
                              k_white);
        (void)renderer.finish_frame();
        pentagon = is_exact(read_at(s, 101, 75), 0, 0, 0) &&
                   is_exact(read_at(s, 107, 60), 255, 255, 255) &&
                   is_exact(read_at(s, 80, 60), 255, 255, 255);
    }
    cell(pentagon, "C14 com 8 pixels o circulo vira o pentagono: (101,75) preto, (107,60) branco");
}

// C15: the outline of a long ellipse bent tighter than half its thickness covers each pixel once.
void cell_ellipse_outline_once(const session &s) {
    s.renderer.begin_frame(glintfx::gltfx_frame_2d_desc{});
    s.renderer.stroke_ellipse(glintfx::gltfx_ellipse_world{{160.0, 120.0}, 60.0, 10.0, {0.0}},
                              glintfx::gltfx_stroke{16.0, glintfx::gltfx_stroke_unit::pixel},
                              glintfx::gltfx_rgba{1.0F, 1.0F, 1.0F, 0.5F});
    const auto finished = s.renderer.finish_frame();
    const pixel top = read_at(s, 160, 110);
    cell(
        finished.has_value() && top.red > 0 && top.red < 255,
        "C15 o meio do topo da faixa (160,110) e o branco meio transparente, nem preto nem branco");
    cell(within_one_level(read_at(s, 200, 120), top) &&
             within_one_level(read_at(s, 205, 120), top) &&
             within_one_level(read_at(s, 210, 120), top) &&
             within_one_level(read_at(s, 218, 120), top) &&
             within_one_level(read_at(s, 225, 120), top),
         "C15 a faixa na ponta do eixo longo tem o valor do topo: nenhum pixel coberto duas vezes");
    cell(is_exact(read_at(s, 160, 119), 0, 0, 0) && is_exact(read_at(s, 160, 100), 0, 0, 0) &&
             is_exact(read_at(s, 230, 120), 0, 0, 0),
         "C15 o buraco (160,119) e o lado de fora (160,100) e (230,120) pretos");
}

// C16: each ellipse is painted in its layer (S5-C1-fix1): the two ellipses of layer 1 over the
// blue squares of layer 0 submitted after them.
void cell_ellipse_layers(const session &s) {
    constexpr glintfx::gltfx_draw_layer top{1};
    constexpr glintfx::gltfx_rgba blue{0.0F, 0.0F, 1.0F, 1.0F};
    s.renderer.begin_frame(glintfx::gltfx_frame_2d_desc{});
    s.renderer.fill_ellipse(glintfx::gltfx_ellipse_world{{80.0, 60.0}, 30.0, 30.0, {0.0}}, k_white,
                            top);
    s.renderer.stroke_ellipse(glintfx::gltfx_ellipse_world{{220.0, 120.0}, 30.0, 30.0, {0.0}},
                              glintfx::gltfx_stroke{8.0, glintfx::gltfx_stroke_unit::pixel},
                              k_white, top);
    s.renderer.fill_rect(glintfx::gltfx_rect_world{{60.0, 40.0}, {60.0, 40.0}}, blue);
    s.renderer.fill_rect(glintfx::gltfx_rect_world{{240.0, 110.0}, {30.0, 20.0}}, blue);
    const auto finished = s.renderer.finish_frame();
    cell(finished.has_value() && is_exact(read_at(s, 115, 75), 0, 0, 255) &&
             is_exact(read_at(s, 268, 128), 0, 0, 255),
         "C16 os quadrados azuis da camada 0 pintam (115,75) e (268,128), fora das elipses");
    cell(is_exact(read_at(s, 80, 60), 255, 255, 255),
         "C16 o circulo cheio da camada 1 cobre o quadrado azul enviado depois: (80,60) branco");
    cell(is_exact(read_at(s, 250, 120), 255, 255, 255),
         "C16 o contorno da camada 1 cobre o quadrado azul enviado depois: (250,120) branco");
}

// fill_polygon() scenes (R2D-FILL-POLYGON P9, Emenda 22): one frame per scene, read as pixels.
// The expected values are in the header comment, written before the first run.

using point = glintfx::gltfx_vec2_world;

constexpr int k_surface_width = 320;
constexpr glintfx::gltfx_rgba k_red_opaque{1.0F, 0.0F, 0.0F, 1.0F};
constexpr glintfx::gltfx_rgba k_white_half{1.0F, 1.0F, 1.0F, 0.5F};

// The whole surface in one read. Row 0 of the buffer is the BOTTOM row, as glReadPixels returns it.
std::vector<unsigned char> read_frame(const session &s) {
    std::vector<unsigned char> rgba(
        static_cast<std::size_t>(k_surface_width) * static_cast<std::size_t>(s.height) * 4U, 0);
    s.gl.read_pixels(0, 0, k_surface_width, s.height, k_gl_rgba, k_gl_unsigned_byte, rgba.data());
    return rgba;
}

pixel frame_at(const std::vector<unsigned char> &rgba, const session &s, int x, int y) {
    const auto row = static_cast<std::size_t>(s.height - 1 - y);
    const std::size_t i =
        (row * static_cast<std::size_t>(k_surface_width) + static_cast<std::size_t>(x)) * 4U;
    return pixel{rgba[i], rgba[i + 1], rgba[i + 2]};
}

void begin_polygon_frame(const session &s) {
    s.renderer.begin_frame(glintfx::gltfx_frame_2d_desc{});
}

void fill_polygon_scene(const session &s, std::span<const point> pts,
                        std::span<const std::uint32_t> ends, glintfx::gltfx_fill_rule rule,
                        glintfx::gltfx_rgba color) {
    s.renderer.fill_polygon(glintfx::gltfx_polygon_world{pts, ends}, rule, color);
}

// Distance from p to the segment ab.
double segment_distance(point p, point a, point b) {
    const double dx = b.x - a.x;
    const double dy = b.y - a.y;
    const double length_squared = dx * dx + dy * dy;
    double t = 0.0;
    if (length_squared > 0.0) {
        t = ((p.x - a.x) * dx + (p.y - a.y) * dy) / length_squared;
    }
    t = std::clamp(t, 0.0, 1.0);
    const double qx = a.x + t * dx - p.x;
    const double qy = a.y + t * dy - p.y;
    return std::sqrt(qx * qx + qy * qy);
}

// Winding number of p around a closed outline of one contour (Sunday's algorithm). Not zero means
// inside under the nonzero rule.
int winding_number(point p, std::span<const point> pts) {
    int winding = 0;
    for (std::size_t i = 0; i < pts.size(); ++i) {
        const point a = pts[i];
        const point b = pts[(i + 1) % pts.size()];
        const double side = (b.x - a.x) * (p.y - a.y) - (p.x - a.x) * (b.y - a.y);
        if (a.y <= p.y) {
            if (b.y > p.y && side > 0.0) {
                ++winding;
            }
        } else if (b.y <= p.y && side < 0.0) {
            --winding;
        }
    }
    return winding;
}

// Distance from p to a closed outline of one contour.
double outline_distance(point p, std::span<const point> pts) {
    double best = std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i < pts.size(); ++i) {
        best = std::min(best, segment_distance(p, pts[i], pts[(i + 1) % pts.size()]));
    }
    return best;
}

struct band_scan {
    int counted = 0;
    int off = 0;
};

// Each pixel INSIDE the shape (winding number not zero) whose centre is more than 1.5 px from the
// outline is counted; `off` counts those that differ from the reference by more than one level
// in some channel.
band_scan scan_band(const std::vector<unsigned char> &rgba, const session &s,
                    std::span<const point> pts, pixel reference) {
    band_scan out;
    for (int y = 0; y < s.height; ++y) {
        for (int x = 0; x < k_surface_width; ++x) {
            const point centre{static_cast<double>(x) + 0.5, static_cast<double>(y) + 0.5};
            if (winding_number(centre, pts) == 0 || outline_distance(centre, pts) <= 1.5) {
                continue;
            }
            ++out.counted;
            const pixel got = frame_at(rgba, s, x, y);
            if (std::abs(got.red - reference.red) > 1 ||
                std::abs(got.green - reference.green) > 1 ||
                std::abs(got.blue - reference.blue) > 1) {
                ++out.off;
            }
        }
    }
    return out;
}

// White at alpha 0.5 over black is 127.5 per channel: 127 or 128, and never 0, 191 or 255.
bool is_half_white(const pixel &got) {
    return (got.red == 127 || got.red == 128) && got.green == got.red && got.blue == got.red;
}

std::vector<point> arrow_outline() {
    return {{80.0, 20.0},  {120.0, 60.0}, {100.0, 60.0}, {100.0, 100.0},
            {60.0, 100.0}, {60.0, 60.0},  {40.0, 60.0}};
}

std::vector<point> star_outline() {
    return {{240.0, 50.0}, {281.1, 176.6}, {173.4, 98.4}, {306.6, 98.4}, {198.9, 176.6}};
}

std::vector<point> comb_outline() {
    return {{20.0, 200.0},  {20.0, 100.0},  {35.0, 100.0},  {35.0, 160.0},  {55.0, 160.0},
            {55.0, 100.0},  {70.0, 100.0},  {70.0, 160.0},  {90.0, 160.0},  {90.0, 100.0},
            {105.0, 100.0}, {105.0, 160.0}, {125.0, 160.0}, {125.0, 100.0}, {140.0, 100.0},
            {140.0, 160.0}, {160.0, 160.0}, {160.0, 100.0}, {175.0, 100.0}, {175.0, 160.0},
            {195.0, 160.0}, {195.0, 100.0}, {210.0, 100.0}, {210.0, 160.0}, {230.0, 160.0},
            {230.0, 100.0}, {245.0, 100.0}, {245.0, 160.0}, {265.0, 160.0}, {265.0, 100.0},
            {280.0, 100.0}, {280.0, 200.0}};
}

// C18 to C20, scene 1: the concave arrow, red, nonzero.
void cell_polygon_arrow(const session &s) {
    const std::vector<point> arrow = arrow_outline();
    begin_polygon_frame(s);
    fill_polygon_scene(s, arrow, {}, glintfx::gltfx_fill_rule::nonzero, k_red_opaque);
    const auto finished = s.renderer.finish_frame();
    cell(finished.has_value() && is_exact(read_at(s, 80, 40), 255, 0, 0),
         "C18 cena 1: a ponta (80,40) sai vermelha, e finish_frame() tem valor");
    cell(is_exact(read_at(s, 80, 80), 255, 0, 0), "C19 cena 1: a haste (80,80) sai vermelha");
    cell(is_exact(read_at(s, 106, 80), 0, 0, 0),
         "C20 cena 1: o entalhe (106,80), dentro do fecho e fora da seta, sai preto");
}

// C21 and C22, scene 2: a square with a hole of the opposite sense, nonzero.
void cell_polygon_hole(const session &s) {
    const std::vector<point> pts = {{20.0, 20.0}, {120.0, 20.0}, {120.0, 120.0}, {20.0, 120.0},
                                    {50.0, 50.0}, {50.0, 90.0},  {90.0, 90.0},   {90.0, 50.0}};
    const std::vector<std::uint32_t> ends = {4, 8};
    begin_polygon_frame(s);
    fill_polygon_scene(s, pts, ends, glintfx::gltfx_fill_rule::nonzero, k_red_opaque);
    const auto finished = s.renderer.finish_frame();
    cell(finished.has_value() && is_exact(read_at(s, 30, 70), 255, 0, 0),
         "C21 cena 2: o anel (30,70) sai vermelho, e finish_frame() tem valor");
    cell(is_exact(read_at(s, 70, 70), 0, 0, 0), "C22 cena 2: o centro do furo (70,70) sai preto");
}

// C23 to C26, scene 3: the star {5/2}, under nonzero and under even_odd.
void cell_polygon_star(const session &s) {
    const std::vector<point> star = star_outline();
    begin_polygon_frame(s);
    fill_polygon_scene(s, star, {}, glintfx::gltfx_fill_rule::nonzero, k_red_opaque);
    const auto nonzero_frame = s.renderer.finish_frame();
    cell(nonzero_frame.has_value() && is_exact(read_at(s, 240, 120), 255, 0, 0),
         "C23 cena 3 nonzero: o centro do pentagono interno (240,120) sai vermelho");
    cell(is_exact(read_at(s, 240, 60), 255, 0, 0),
         "C24 cena 3 nonzero: a ponta (240,60) sai vermelha");
    begin_polygon_frame(s);
    fill_polygon_scene(s, star, {}, glintfx::gltfx_fill_rule::even_odd, k_red_opaque);
    const auto even_odd_frame = s.renderer.finish_frame();
    cell(even_odd_frame.has_value() && is_exact(read_at(s, 240, 120), 0, 0, 0),
         "C25 cena 3 even_odd: o centro (240,120) sai preto");
    cell(is_exact(read_at(s, 240, 60), 255, 0, 0),
         "C26 cena 3 even_odd: a ponta (240,60) sai vermelha");
}

// C27 to C29, scene 4: two holes touching at one corner.
void cell_polygon_touching_holes(const session &s) {
    const std::vector<point> pts = {{160.0, 130.0}, {310.0, 130.0}, {310.0, 230.0}, {160.0, 230.0},
                                    {180.0, 150.0}, {180.0, 180.0}, {210.0, 180.0}, {210.0, 150.0},
                                    {210.0, 180.0}, {210.0, 210.0}, {240.0, 210.0}, {240.0, 180.0}};
    const std::vector<std::uint32_t> ends = {4, 8, 12};
    begin_polygon_frame(s);
    fill_polygon_scene(s, pts, ends, glintfx::gltfx_fill_rule::nonzero, k_red_opaque);
    const auto finished = s.renderer.finish_frame();
    cell(finished.has_value() && is_exact(read_at(s, 195, 165), 0, 0, 0),
         "C27 cena 4: o centro do furo A (195,165) sai preto, e finish_frame() tem valor");
    cell(is_exact(read_at(s, 225, 195), 0, 0, 0),
         "C28 cena 4: o centro do furo B (225,195) sai preto");
    cell(is_exact(read_at(s, 170, 200), 255, 0, 0),
         "C29 cena 4: o contorno (170,200), longe do ponto de toque, sai vermelho");
}

// C30 and C31, scene 5: a hole that shares the side x=140 with the outline.
void cell_polygon_hole_on_outline(const session &s) {
    const std::vector<point> pts = {{20.0, 20.0},  {140.0, 20.0}, {140.0, 140.0}, {20.0, 140.0},
                                    {100.0, 40.0}, {100.0, 80.0}, {140.0, 80.0},  {140.0, 40.0}};
    const std::vector<std::uint32_t> ends = {4, 8};
    begin_polygon_frame(s);
    fill_polygon_scene(s, pts, ends, glintfx::gltfx_fill_rule::nonzero, k_red_opaque);
    const auto finished = s.renderer.finish_frame();
    cell(finished.has_value() && is_exact(read_at(s, 120, 60), 0, 0, 0),
         "C30 cena 5: o furo que encosta no contorno, centro (120,60), sai preto");
    cell(is_exact(read_at(s, 30, 80), 255, 0, 0),
         "C31 cena 5: o lado oposto do contorno (30,80) sai vermelho");
}

// C32 and C33, scene 6a: the star at alpha 0.5, every pixel painted once.
void cell_polygon_translucent_star(const session &s) {
    const std::vector<point> star = star_outline();
    begin_polygon_frame(s);
    fill_polygon_scene(s, star, {}, glintfx::gltfx_fill_rule::nonzero, k_white_half);
    const auto finished = s.renderer.finish_frame();
    const std::vector<unsigned char> rgba = read_frame(s);
    const pixel reference = frame_at(rgba, s, 240, 120);
    const band_scan scan = scan_band(rgba, s, star, reference);
    (void)std::fprintf(
        stdout,
        "draw2d_shapes_parity_test: varredura 6a: %d pixel(s) de dentro a mais de 1,5 px "
        "do contorno, valor comum %d,%d,%d, fora da faixa %d\n",
        scan.counted, reference.red, reference.green, reference.blue, scan.off);
    cell(finished.has_value() && scan.counted >= 500,
         "C32 cena 6a: ha pelo menos 500 pixels a mais de 1,5 px do contorno");
    cell(is_half_white(reference) && scan.off == 0,
         "C33 cena 6a: o centro vale 127 ou 128, e nenhum pixel da faixa passa de uma unidade");
}

// C34 and C35, scene 6b: the comb of eight teeth at alpha 0.5.
void cell_polygon_translucent_comb(const session &s) {
    const std::vector<point> comb = comb_outline();
    begin_polygon_frame(s);
    fill_polygon_scene(s, comb, {}, glintfx::gltfx_fill_rule::nonzero, k_white_half);
    const auto finished = s.renderer.finish_frame();
    const std::vector<unsigned char> rgba = read_frame(s);
    const pixel reference = frame_at(rgba, s, 150, 180);
    const band_scan scan = scan_band(rgba, s, comb, reference);
    (void)std::fprintf(
        stdout,
        "draw2d_shapes_parity_test: varredura 6b: %d pixel(s) de dentro a mais de 1,5 px "
        "do contorno, valor comum %d,%d,%d, fora da faixa %d\n",
        scan.counted, reference.red, reference.green, reference.blue, scan.off);
    cell(finished.has_value() && scan.counted >= 500,
         "C34 cena 6b: o pente tem pelo menos 500 pixels a mais de 1,5 px do contorno");
    cell(
        is_half_white(reference) && scan.off == 0,
        "C35 cena 6b: a referencia (150,180) vale 127 ou 128, e nenhum pixel passa de uma unidade");
}

// C36 to C38, scene 7: the arrow of scene 1 under the transform {translation (30,20), scale 2}.
void cell_polygon_transformed(const session &s) {
    const std::vector<point> arrow = arrow_outline();
    begin_polygon_frame(s);
    s.renderer.begin_batch(glintfx::gltfx_transform{
        .translation = {30.0, 20.0}, .rotation = {0.0}, .scale = {2.0, 2.0}});
    fill_polygon_scene(s, arrow, {}, glintfx::gltfx_fill_rule::nonzero, k_red_opaque);
    const auto finished = s.renderer.finish_frame();
    cell(finished.has_value() && is_exact(read_at(s, 190, 100), 255, 0, 0),
         "C36 cena 7: a ponta, (80,40) levada a (190,100), sai vermelha");
    cell(is_exact(read_at(s, 190, 180), 255, 0, 0),
         "C37 cena 7: a haste, (80,80) levada a (190,180), sai vermelha");
    cell(is_exact(read_at(s, 242, 180), 0, 0, 0),
         "C38 cena 7: o entalhe, (106,80) levado a (242,180), sai preto");
}

// C39 to C41, scene 8: the report of one frame with a valid call, a refused call and an empty call.
void cell_polygon_report(const session &s) {
    const std::vector<point> valid = {{20.0, 180.0}, {60.0, 180.0}, {60.0, 220.0}, {20.0, 220.0}};
    const std::vector<point> refused = {{200.0, 20.0}, {260.0, 20.0}, {260.0, 60.0}, {200.0, 60.0}};
    const std::vector<std::uint32_t> refused_ends = {4, 2, 4};
    begin_polygon_frame(s);
    fill_polygon_scene(s, valid, {}, glintfx::gltfx_fill_rule::nonzero, k_red_opaque);
    fill_polygon_scene(s, refused, refused_ends, glintfx::gltfx_fill_rule::nonzero, k_red_opaque);
    fill_polygon_scene(s, {}, {}, glintfx::gltfx_fill_rule::nonzero, k_red_opaque);
    const auto finished = s.renderer.finish_frame();
    cell(finished.has_value() && finished.value().pieces_submitted == 2 &&
             finished.value().pieces_drawn == 1 && finished.value().pieces_refused == 1 &&
             finished.value().pieces_refused_invalid_contour_ends == 1 &&
             finished.value().first_refusal == glintfx::gltfx_draw_2d_refusal::invalid_contour_ends,
         "C39 cena 8: 2 submetidas, 1 desenhada, 1 recusada por invalid_contour_ends; o vazio nao "
         "e peca");
    cell(is_exact(read_at(s, 40, 200), 255, 0, 0),
         "C40 cena 8: o quadrado valido, (40,200), sai vermelho");
    cell(is_exact(read_at(s, 230, 40), 0, 0, 0),
         "C41 cena 8: o controle (230,40), dentro do quadrado recusado, sai preto");
}

// C17: open() checks the context before the curve distance (S5-C1-fix1). The context that is not
// open is the moved-from handle (the technique of loop_parity_test.cpp, P10): the live context
// goes to `alive` and comes back after the call, so the cells after this one find it unchanged.
void cell_open_checks_the_context_first(glintfx::gltfx_gl_context &context) {
    glintfx::gltfx_gl_context alive = std::move(context);
    glintfx::gltfx_renderer_2d_desc desc{};
    desc.curve_max_error_pixels = std::numeric_limits<double>::quiet_NaN();
    const auto opened = glintfx::gltfx_renderer_2d::open(context, desc);
    context = std::move(alive);
    cell(opened.has_error() && opened.err().code() == glintfx::gltfx_err_code::invalid_argument &&
             opened.err().rejected_value() == "context",
         "C17 open() com o contexto fechado e a distancia NaN recusa \"context\", nao a distancia");
}

// Every cell, in order: the triangles, the lines, the rectangle outlines and the ellipses.
void run_all_cells(const session &s, glintfx::gltfx_gl_context &context) {
    cell_triangle_and_order(s);
    cell_triangle_alone(s);
    cell_refusals(s);
    cell_outside_frame(s);
    cell_line_pixel_unit(s);
    cell_line_world_unit(s);
    cell_line_caps(s);
    cell_line_report(s);
    cell_rect_corner(s);
    cell_rect_alignments(s);
    cell_rect_pixel_unit(s);
    cell_rect_report(s);
    cell_ellipse_fill(s);
    cell_ellipse_curve_error(s, context);
    cell_ellipse_outline_once(s);
    cell_ellipse_layers(s);
    cell_polygon_arrow(s);
    cell_polygon_hole(s);
    cell_polygon_star(s);
    cell_polygon_touching_holes(s);
    cell_polygon_hole_on_outline(s);
    cell_polygon_translucent_star(s);
    cell_polygon_translucent_comb(s);
    cell_polygon_transformed(s);
    cell_polygon_report(s);
    cell_open_checks_the_context_first(context);
}

// Piso de varredura nao-vazia (GODS_LAWS.md GL-40): a run that checked nothing is not a pass.
int verdict() {
    (void)std::fprintf(stdout,
                       "draw2d_shapes_parity_test: %d celula(s) conferida(s), %d reprovada(s)\n",
                       g_cells, g_failures);
    // The floor is exact (GL-40): 68 cells is what this file checks on every system. Fewer, or
    // more, means a cell was skipped or added, and the run is not the proof the CI relies on.
    if (g_cells != 68) {
        (void)std::fprintf(stderr, "draw2d_shapes_parity_test: %d celula(s), esperadas 68\n",
                           g_cells);
        return EXIT_FAILURE;
    }
    return g_failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

// The renderer over a current context, the surface size checked, then every cell (S5-C1: the
// steps of the old main(), split so that each stays within 40 lines, GL-17).
int run_with_context(glintfx::gltfx_gl_context &context) {
    if (const glintfx::gltfx_rslt<void> current = context.make_current(); current.has_error()) {
        (void)std::fprintf(stderr, "draw2d_shapes_parity_test: FAIL make_current()\n");
        return EXIT_FAILURE;
    }
    gl_api gl;
    if (!load_gl(context, gl)) {
        return EXIT_FAILURE;
    }
    glintfx::gltfx_rslt<glintfx::gltfx_renderer_2d> renderer_opened =
        glintfx::gltfx_renderer_2d::open(context, glintfx::gltfx_renderer_2d_desc{});
    if (renderer_opened.has_error()) {
        (void)std::fprintf(stderr, "draw2d_shapes_parity_test: FAIL gltfx_renderer_2d::open()\n");
        return EXIT_FAILURE;
    }
    glintfx::gltfx_renderer_2d renderer = std::move(renderer_opened.value());

    // The surface size: the viewport the layer leaves covers all of it (one frame, drawn empty).
    renderer.begin_frame(glintfx::gltfx_frame_2d_desc{});
    (void)renderer.finish_frame();
    gl_int viewport[4] = {0, 0, 0, 0};
    gl.get_integerv(k_gl_viewport, viewport);
    if (viewport[2] < 320 || viewport[3] < 240) {
        (void)std::fprintf(stderr,
                           "draw2d_shapes_parity_test: FAIL superficie menor que 320 x 240\n");
        return EXIT_FAILURE;
    }
    run_all_cells(session{renderer, gl, viewport[3]}, context);
    return verdict();
}

// The window of 320 by 240 and its context, then run_with_context().
int run_with_display(glintfx::gltfx_display &display) {
    const glintfx::gltfx_window_desc window_desc{
        .title = "janela de paridade das formas 2D",
        .application_id = "org.glintfx.draw2d_shapes_parity_test",
        .logical_size = {.width = 320, .height = 240},
    };
    glintfx::gltfx_rslt<glintfx::gltfx_window> window_opened =
        glintfx::gltfx_window::open(display, window_desc);
    if (window_opened.has_error()) {
        (void)std::fprintf(stderr, "draw2d_shapes_parity_test: FAIL gltfx_window::open()\n");
        return EXIT_FAILURE;
    }
    glintfx::gltfx_window window = std::move(window_opened.value());
    glintfx::gltfx_rslt<glintfx::gltfx_gl_context> opened =
        glintfx::gltfx_gl_context::open(window, glintfx::gltfx_gl_context_desc{});
    if (opened.has_error()) {
        (void)std::fprintf(stderr, "draw2d_shapes_parity_test: FAIL gltfx_gl_context::open(): %s\n",
                           std::string(opened.err().rejected_value()).c_str());
        return EXIT_FAILURE;
    }
    glintfx::gltfx_gl_context context = std::move(opened.value());
    return run_with_context(context);
}

} // namespace

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
int main() {
    (void)std::setvbuf(stdout, nullptr, _IONBF, 0);
    glintfx::gltfx_rslt<glintfx::gltfx_display> display_opened = glintfx::gltfx_display::open();
    if (display_opened.has_error()) {
        (void)std::fprintf(stderr, "draw2d_shapes_parity_test: gltfx_display::open() falhou: %s\n",
                           std::string(display_opened.err().rejected_value()).c_str());
        return EXIT_FAILURE;
    }
    glintfx::gltfx_display display = std::move(display_opened.value());
    return run_with_display(display);
}
