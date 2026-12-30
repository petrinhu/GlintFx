// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <span>

#include <glintfx/core/color.hpp>
#include <glintfx/core/ellipse.hpp>
#include <glintfx/core/err.hpp>
#include <glintfx/core/image_view.hpp>
#include <glintfx/core/polygon.hpp>
#include <glintfx/core/quad.hpp>
#include <glintfx/core/rect.hpp>
#include <glintfx/core/segment.hpp>
#include <glintfx/core/transform.hpp>
#include <glintfx/draw2d/clip_shape.hpp>
#include <glintfx/draw2d/draw_layer.hpp>
#include <glintfx/draw2d/fill_rule.hpp>
#include <glintfx/draw2d/frame_2d_desc.hpp>
#include <glintfx/draw2d/frame_2d_report.hpp>
#include <glintfx/draw2d/image_resolver.hpp>
#include <glintfx/draw2d/nine_patch.hpp>
#include <glintfx/draw2d/renderer_2d_desc.hpp>
#include <glintfx/draw2d/stroke.hpp>
#include <glintfx/draw2d/texture_2d.hpp>
#include <glintfx/draw2d/texture_2d_desc.hpp>
#include <glintfx/draw2d/texture_region.hpp>
#include <glintfx/draw2d/vertex_2d.hpp>
#include <glintfx/export.hpp>
#include <glintfx/platform/gl/context.hpp>

// draw2d/renderer_2d.hpp: filled rectangles and quadrilaterals, drawn into a
// gltfx_gl_context, gathered into as few draw calls as the order you
// asked for allows.
//
// ============================================================
// HOW A FRAME LOOKS
// ============================================================
//
//   renderer.begin_frame({});                  // clears to black
//   renderer.fill_rect({{10, 10}, {100, 50}}, red);        // pixels
//   renderer.begin_batch(camera);              // world from here on
//   renderer.fill_rect(tree, green, gltfx_draw_layer{2});
//   renderer.fill_quad(turned_sign, white);
//   auto report = renderer.finish_frame();     // the ONE report
//   // ...then present: gltfx_gl_context::swap_buffers(), or let
//   // gltfx_loop present after your on_render callback returns.
//
// ============================================================
// THE THREE DECISIONS OF THE PROJECT LEADER THIS HEADER CARRIES
// (19/09/2026, not to be reopened)
// ============================================================
//
//   1. POSITIONS ARE WORLD POSITIONS, plus ONE transform per batch.
//      There is no camera object with state inside the library: you
//      hand over a transform, it applies to every piece until the next
//      begin_batch(), flush() or finish_frame(). With no transform, a
//      world position IS a pixel position.
//   2. A PROBLEM IS REPORTED ONCE, when the frame ends. The drawing
//      calls return nothing. finish_frame() returns the report.
//   3. (For R2D-TEXTURE, not this header.) Images receive ready pixels.
//
// ============================================================
// PIXELS, frozen
// ============================================================
//
// A pixel position is a PHYSICAL pixel of the context's surface - the
// size the context reports, never a size you pass in. Origin at the top
// left corner, x grows to the right, y grows DOWN. The edge of a
// rectangle lies on the edge of a pixel; the center of the first pixel
// is (0.5, 0.5). Two rectangles that share an edge - the end of one and
// the start of the other written with the same coordinate - cover every
// pixel along it exactly once: no gap, no overlap. To draw in logical units
// on a scaled display, begin a batch whose transform scales by the
// window's scale factor.
// Proved by: draw2d_parity_test (two rectangles sharing an edge, read
// back pixel by pixel, on both systems).
//
// PRECISION, frozen: the transform is applied by the library in DOUBLE
// precision, to world positions that were never narrowed, and only the
// finished pixel positions become single precision. A world position
// keeps the precision of a double until that last step, far from the
// origin as much as near it (the reason core/vec2.hpp keeps world and
// screen apart).
// Proved by: quad_vertices_test (a camera at a position single
// precision cannot hold still lands the piece on the exact pixel).
//
// COLOR, frozen: gltfx_rgba is linear light with straight alpha
// (core/color.hpp). Blending happens with premultiplied alpha inside
// the library, so a half-transparent edge never grows a dark fringe.
// With the context option `srgb_framebuffer` on, blending happens in
// linear light; with it off, the color is encoded to sRGB before
// blending, which is what most 2D libraries do.
// Proved by: triangle_batch_test (the color stored for the graphics
// card is premultiplied).
// Proved by: draw2d_parity_test (a half-transparent edge, and the same
// piece with srgb_framebuffer on and off, read back as pixels).
//
// ============================================================
// WHAT THIS HEADER DOES NOT PROMISE (so nobody infers it from silence)
// ============================================================
//
//   - A number of frames per second, or of pieces per draw call. The
//     report counts draw calls for you to measure; nothing here
//     promises a count.
//   - Drawing from more than one thread. One renderer is used from one
//     thread, the same thread its context is used from.
//   - Surviving the loss of the GPU context by the driver. OpenGL 3.3
//     without the robustness extension cannot detect it.
//   - A color brighter than white on an 8-bit surface. A value above
//     1.0 is clipped by the surface, not by the type.

namespace glintfx {

struct renderer_2d_impl;
// The calls that draw from an atlas take these; <glintfx/draw2d/texture_atlas.hpp> declares them.
class gltfx_texture_atlas;
struct gltfx_atlas_paint;
struct gltfx_atlas_nine_patch_paint;
struct gltfx_atlas_triangles;

// Internal access to the private layout, for the library's own code
// only - the same "friend struct" shape gltfx_gl_context uses. Never
// part of the public contract, never exported.
struct renderer_2d_internal_access {
    [[nodiscard]] static renderer_2d_impl *get(class gltfx_renderer_2d &renderer) noexcept;
};

// One handle per subject (GODS_LAWS.md GL-19): this one draws 2D
// pieces. Opaque (PIMPL): the layout lives only inside the library.
class gltfx_renderer_2d {
  public:
    // Opens a renderer that draws into `context`. Fallible for real:
    // the drawing program may not compile on this driver, a GL function
    // it needs may be missing, memory may run out. Refusals, as a
    // gltfx_err, never an exception (docs/api-conventions.md R1, R3):
    //   - `invalid_argument`, rejected_value() "context": `context` is
    //     not open.
    //   - `invalid_argument`, rejected_value() "curve_max_error_pixels":
    //     that field of `desc` is not a finite number greater than zero
    //     (renderer_2d_desc.hpp). Checked right after the context.
    //     When open() refuses `context` or `curve_max_error_pixels`, the
    //     library has made nothing for the call: no GL object, and none
    //     of its memory is kept.
    //   - `unsupported`, rejected_value() naming the missing GL
    //     function (for example "glGenVertexArrays").
    //   - `platform_failure`, rejected_value() "vertex_shader",
    //     "fragment_shader" or "program_link": the driver refused one of
    //     the library's own drawing programs. The driver's own message is
    //     sent to the log sink (core/log) as the field `driver_log` of
    //     the event `draw2d_program_rejected`; it is never put in the
    //     error, because it is a sentence in the driver's language.
    //   - `platform_failure`, rejected_value() "clip_block": a drawing
    //     program of the clip shapes was built, but the library could not
    //     connect its uniform block to the uniform buffer (the driver
    //     reports no such block, or an unusable offset alignment). No
    //     message is logged for it.
    //   - `platform_failure`, rejected_value() "vertex_array_create":
    //     the graphics card did not give the renderer its vertex array
    //     or buffers (the GL error code, when there is one, is in
    //     os_error_code()).
    //   - `out_of_memory`: the room asked for by `desc` could not be
    //     reserved, or the graphics card itself ran out of memory while
    //     creating the renderer's objects (rejected_value()
    //     "vertex_array_create", the GL error code in os_error_code()).
    //
    // `context` MUST OUTLIVE the renderer - the same rule gltfx_window
    // sets for its display, gltfx_gl_context for its window and
    // gltfx_loop for its context. Moving the context handle while the
    // renderer is alive is harmless: the renderer holds what the handle
    // points to, not the handle. Several renderers may be opened over
    // the same context; each owns its own GPU objects. `desc` is read,
    // never stored.
    //
    // WHAT open() DOES IN GL for the clip shapes: besides the other
    // objects, it makes a uniform buffer and two drawing programs, and it
    // leaves the generic GL_UNIFORM_BUFFER binding with no buffer.
    //
    // Proved by: renderer_2d_facade_refusal_test (over a link seam, no
    // window: each of the two refusals above reaches neither the
    // context, nor the loading of GL functions, nor the making of the
    // renderer, while a valid call reaches each once; and the heap's
    // live bytes stay where they were after each of them, by a count
    // of this test binary's operator new and operator delete, while a
    // valid call keeps the block its control expects).
    // Proved by: draw2d_shapes_parity_test (cells C14 and C17, on a
    // real context: each refusal by name, the context checked first).
    [[nodiscard]] GLINTFX_API static gltfx_rslt<gltfx_renderer_2d>
    open(gltfx_gl_context &context, const gltfx_renderer_2d_desc &desc) noexcept;

    // Move-only, like every handle in this library. Every method below
    // except is_open(), the destructor and the move operations must
    // never be called on a moved-from renderer (the same precondition
    // gltfx_loop states).
    gltfx_renderer_2d(const gltfx_renderer_2d &) = delete;
    gltfx_renderer_2d &operator=(const gltfx_renderer_2d &) = delete;
    GLINTFX_API gltfx_renderer_2d(gltfx_renderer_2d &&other) noexcept;
    GLINTFX_API gltfx_renderer_2d &operator=(gltfx_renderer_2d &&other) noexcept;

    // Releases the renderer's GPU objects in its context, then its
    // memory. Never refused.
    GLINTFX_API ~gltfx_renderer_2d();

    [[nodiscard]] GLINTFX_API bool is_open() const noexcept;

    // Starts a frame: reads the size of the context's surface, clears
    // it if `desc` asks for that, and opens the pixel-direct batch every
    // frame starts with (as if begin_batch() had been called). Called
    // while a frame is already open, it throws the open frame away,
    // undrawn, and counts it in the next report's frames_abandoned.
    //
    // begin_frame(), flush() and finish_frame() make this renderer's
    // context current on the calling thread before they touch GL, so a
    // program with two windows never draws into the wrong one. A
    // failure to make it current is reported by finish_frame().
    // create_texture() and update_texture() make it current too, before
    // they touch GL, and return the failure (see each one).
    // Proved by: draw2d_parity_test (two windows, each with its own
    // context, and the other window's context made current before every
    // begin_frame(), flush() and finish_frame(): each window's clear and
    // pieces read back as pixels in that window only, on both systems).
    GLINTFX_API void begin_frame(const gltfx_frame_2d_desc &desc) noexcept;

    // Starts a batch with no transform: from here on, a world position
    // is a pixel position.
    GLINTFX_API void begin_batch() noexcept;

    // Starts a batch whose pieces are placed by `world_to_pixel`: scale
    // first, then rotation, then translation (core/transform.hpp),
    // turning a world position into a pixel position. A camera looking
    // at world point C, zoomed by Z and showing C at pixel P, with no
    // rotation, is {.translation = P - Z * C, .rotation = {0},
    // .scale = {Z, Z}}. A y-up world is a negative y scale.
    //
    // Changing batch does not by itself cost a draw call: the transform
    // is applied before the graphics card sees the pieces.
    GLINTFX_API void begin_batch(gltfx_transform world_to_pixel) noexcept;

    // A filled axis-aligned rectangle (in world space; turned only if
    // the batch transform turns it). `rect.corner` is the corner with
    // the smallest x and y, `rect.size` its width and height. A
    // negative width or height is refused (counted in the report);
    // zero is drawn and covers nothing.
    GLINTFX_API void fill_rect(gltfx_rect_world rect, gltfx_rgba color,
                               gltfx_draw_layer layer = {}) noexcept;

    // A filled quadrilateral with four free corners (core/quad.hpp),
    // painted as the two triangles (top_left, top_right, bottom_right)
    // and (top_left, bottom_right, bottom_left). A quad that crosses
    // itself is painted as those two triangles, as they are; nothing is
    // refused for its shape, only for a corner that is not a finite
    // number.
    GLINTFX_API void fill_quad(gltfx_quad_world corners, gltfx_rgba color,
                               gltfx_draw_layer layer = {}) noexcept;
    // A filled polygon (D-WP1-0211): the region of `polygon` that `rule` says is inside, painted
    // with one colour. The colour is the same for the whole call; a colour per point is not in this
    // version, and if it comes it is a new method, never a field of this one (D-WP1-0213). The
    // outlines may be concave, may have holes, and may cross each other. A polygon that crosses
    // itself is painted by `rule` as it is, and is never refused (D-WP1-0210).
    //
    // The list of points and its outlines follow D-WP1-0212. Holes and separate regions need no
    // other argument: every outline of `polygon` belongs to the same drawing, and `rule` decides
    // what is a hole (D-WP1-0208). With even_odd the direction of an outline does not matter. With
    // nonzero, a hole runs in the opposite direction to the outline around it.
    //
    // The library moves each point of the polygon to pixel coordinates with the batch transform,
    // rounds it once to single precision, and triangulates those pixel positions. The triangles are
    // then drawn under the same rules as fill_triangles() (D-WP1-0225). How it triangulates is not
    // part of this promise (D-WP1-0207). A function that hands the triangles back to the consumer
    // is not in this version (D-WP1-0219). The edge is not smoothed here; msaa_samples applies as
    // it does to the other shapes (D-WP1-0219).
    //
    // Promise, per call (D-WP1-0217, D-WP1-0225): for the triangles that the library hands to the
    // card, at the single-precision positions it hands over, no two triangles of one call overlap
    // in area, and no vertex of one triangle lies in the middle of an edge of another (no
    // T-junction). The promise does not extend across calls. Every crossing point is rounded to
    // single precision before any decision is taken on it, so the decisions are taken on the
    // positions the card receives. Whether the card paints each pixel once along a shared edge
    // depends on the card, and is not promised: the rounding the card itself does to subpixel
    // positions is outside this promise. A triangle whose area is zero covers no pixel.
    // An outline of one or two points encloses no area: it is accepted, adds nothing to the fill,
    // and does not change the other outlines of the call.
    //
    // For one call, the triangles the library hands to the card are the same on all supported
    // systems.
    //
    // One call is one piece (D-W8-287). An empty `points` is nothing, not a piece, and is checked
    // first (D-WP1-0218). Otherwise a refused call is refused WHOLE, counted once in the report,
    // and never an exception. The first rule that applies gives the reason (D-WP1-0214):
    //   1. more than 2^32 - 1 points: too_many_vertices. The last value of contour_ends must fit in
    //      32 bits and equal points.size(), so the count stops one short of 2^32;
    //   2. contour_ends not empty and decreasing somewhere, or its last value different from
    //      points.size(): invalid_contour_ends;
    //   3. a NaN in a point or in the colour: not_a_number; then an infinity in any of them:
    //   infinite;
    //   4. a rule outside gltfx_fill_rule: unknown_option;
    //   5. a point that the batch transform turns into a pixel coordinate larger in magnitude than
    //      about 1.7e38, where the vertex program would overflow: pixel_position_out_of_range. This
    //      comes before rule 6 (D-WP1-0225);
    //   6. more crossings than the library handles in one call: too_many_crossings. The crossings
    //       counted
    //      here are crossings between the input edges of the call, counted on the input positions
    //      after the batch transform, in single precision (D-WP1-0225): where two input edges
    //      cross, and where an overlap of two input edges starts or ends inside an edge (each end
    //      counts once). A point that two input edges already share (outlines that touch at a
    //      point) does not count. A point made by rounding to single precision does not count here.
    //      A call with more crossings than the library handles in one call is refused with
    //      too_many_crossings; that limit is not part of this promise (D-WP1-0215, D-WP1-0214,
    //      D-WP1-0282).
    // A point outside the surface is not a refusal: its triangles are drawn and cover no pixel of
    // the surface. A piece the library cannot store for lack of memory is counted in
    // pieces_dropped_out_of_memory and is not a refusal. `rule` has no default argument: the zero
    // value of gltfx_fill_rule is the rule nonzero: gltfx_fill_rule{} names it (its value is 0),
    // and the rule is always written in the call (D-WP1-0224).
    // Proved by: polygon_call_check_test (rules 0 to 4)
    // Proved by: polygon_crossings_test (rule 6)
    // Proved by: polygon_triangulation_test (the promise per call)
    // Proved by: renderer_2d_impl_test (one piece, refusals, rule 5, memory, borrowed lists)
    // Proved by: frame_report_tally_test (the counters)
    // Proved by: renderer_2d_impl_test (outlines of one and two points)
    // Proved by: polygon_triangulation_test (the anchor of every seed, on every leg of the CI)
    // Proved by: draw2d_shapes_parity_test (pixels on both systems)
    GLINTFX_API void fill_polygon(gltfx_polygon_world polygon, gltfx_fill_rule rule,
                                  gltfx_rgba color, gltfx_draw_layer layer = {}) noexcept;

    // A barrier: everything submitted so far is sent to the graphics
    // card NOW, in its order. Layer order does not cross a barrier: a
    // piece submitted after flush() is painted over everything before
    // it, whatever its layer. The current batch transform carries on.
    //
    // Use it before calling GL yourself in the middle of a frame (the
    // same contract SDL_FlushRenderer has). The renderer trusts NO GL
    // state when it draws again: it sets everything it depends on. And
    // after flush() and finish_frame() it leaves GL like this, and
    // nothing else is promised:
    //   - no program, no vertex array, no buffer and no texture bound
    //     (all zero), texture unit 0 active;
    //   - when the pieces sent used a clip shape (push_clip_shape()),
    //     also no buffer on binding point 0 of GL_UNIFORM_BUFFER nor on
    //     its generic binding; with no shape, those are not touched;
    //   - blending on, as (ONE, ONE_MINUS_SRC_ALPHA) for color and
    //     alpha, with the blend equation ADD for both;
    //   - the polygon mode FILL for both faces;
    //   - depth test, stencil test, scissor test and face culling off;
    //     color mask all on;
    //   - the values GL starts with for the stencil, both faces: the
    //     function ALWAYS with reference 0 over every bit, the operation
    //     KEEP for all three outcomes, and every bit writable;
    //   - rasterizer discard, color logic op and sample-alpha-to-coverage
    //     off;
    //   - the DRAW framebuffer 0 (the surface itself);
    //   - the viewport covering the whole surface;
    //   - GL_FRAMEBUFFER_SRGB on exactly when the context option
    //     `srgb_framebuffer` is on.
    // Proved by: draw2d_parity_test (hostile state planted before the
    // frame - depth test on, blending swapped, a one-pixel scissor,
    // front faces culled, color mask off - and the pixels still right;
    // then every state above but the values of the stencil read back after
    // flush()).
    // Proved by: draw2d_shadow_parity_test (the values of the stencil read
    // back after a flush() with shadows and after one without).
    // Proved by: gl_state_contract_test (both halves of the state set them).
    GLINTFX_API void flush() noexcept;

    // Ends the frame: sends what is left to the graphics card and
    // returns the frame's report. It does NOT present: present after it
    // (gltfx_gl_context::swap_buffers(), or the loop does it for you).
    //
    // An error means the frame was not drawn as asked:
    //   - `out_of_memory`: pieces were dropped for lack of memory, or
    //     the graphics card itself ran out of memory (then
    //     rejected_value() names the step and os_error_code() holds the
    //     GL error code);
    //   - `platform_failure`: the graphics card refused the frame's data
    //     (rejected_value() "vertex_upload", "index_upload",
    //     "clip_upload" or "draw", the GL error code in os_error_code()), or the context could
    //     not be made current (the context's own error, passed on);
    //   - `invalid_argument`, rejected_value() "frame": no frame was
    //     open.
    // Refused pieces are NOT an error: the frame is drawn without them,
    // and the report counts them. When there is an error, the report is
    // still there: read it with last_frame_report().
    [[nodiscard]] GLINTFX_API gltfx_rslt<gltfx_frame_2d_report> finish_frame() noexcept;

    // The report of the last finish_frame() call - the same value it
    // returned on success, and still readable when it returned an
    // error. All counters zero before the first frame.
    [[nodiscard]] GLINTFX_API gltfx_frame_2d_report last_frame_report() const noexcept;

    // Clip: drawing after push_clip_rect() is painted only inside the
    // rectangle, and it stays so until the matching pop_clip(). Pushes nest: each one is
    // intersected with the clip in force, so a child can never paint outside its parent.
    // `rect` is in SCREEN PIXELS of the surface, never moved by the batch transform
    // (begin_batch()). Its edges are rounded by pixel centre, once.
    //   - An empty rectangle (zero width or height) clips everything: nothing it covers is painted.
    //   - A rectangle with a NaN, an infinity or a negative width or height is refused: it still
    //     pushes the empty clip, so pop_clip() stays balanced.
    //   - More than 64 clips open at once: the push is refused, and everything is clipped until its
    //     matching pop.
    //   - A pop with nothing to undo, a push or a pop with no frame open: refused, and counted.
    // Clip calls are counted in clip_calls_refused of the report, one count per CALL, and the
    // first of them is named by first_clip_refusal. A refused clip call is not an error of the
    // frame. The clip table of a segment has no limit: when its memory cannot grow, the piece is
    // dropped and counted in pieces_dropped_out_of_memory, and it paints nothing. The stack is
    // emptied by begin_frame(), and it is kept across begin_batch() and flush(). Clears (the colour
    // clear of begin_frame() and the stencil clear of the shadows) ignore the clip.
    // push_clip_rect() clips to an axis-aligned rectangle; a turned or rounded clip is
    // push_clip_shape() below. Pieces clipped away still count in pieces_drawn: the library does
    // not cull them on the CPU. Proved by: renderer_2d_impl_test (the refused clip
    // calls reach the report, one per call). A batch transform set before or after the push never
    // moves the clip: the box it sets is the pixels of the surface, whatever translation, zoom or
    // rotation the batch carries. Proved by: renderer_2d_impl_test (the six renderer_2d_impl_q2_*
    // cases: translation, zoom and rotation, before and after the push)
    GLINTFX_API void push_clip_rect(gltfx_rect_screen rect) noexcept;
    // Proved by: renderer_2d_impl_test (a pop with no push to undo is counted once)
    GLINTFX_API void pop_clip() noexcept;
    // A clip with rounded corners and a turn (draw2d/clip_shape.hpp). It intersects the clip in
    // force, and pop_clip() undoes it as it undoes a rectangle: one stack, and the ceiling of 64
    // counts both kinds. `shape` is in SCREEN PIXELS of the surface, never moved by the batch
    // transform.
    //   - RADII that do not fit a side are all scaled down together, as CSS scales them. A radius
    //     of zero on either axis makes a square corner.
    //   - A shape of zero width or height clips everything.
    //   - Refused, counted once, as invalid_value: a NaN or an infinity anywhere; a negative width,
    //     height or radius; a corner radius, after the CSS scaling, above 65536 pixels, the same
    //     on every surface; or a turned shape with a position or a size above 2^21 pixels. A
    //     refused push still pushes the empty clip, so pop_clip() stays balanced.
    //   - A shape that leaves the surface, partly or wholly, is not refused: what is outside is
    //     not painted.
    //   - edge hard: a pixel is painted when its centre is inside. A hard shape with no turn and no
    //     radius is the clip push_clip_rect() makes of the same rectangle.
    //   - edge smooth: pixels near the edge are partly painted, in a band one pixel wide.
    // Nested shapes multiply their coverages. Two limits of the smooth edge: a shadow drawn after
    // an opaque piece darkens the band less, and a child filled with exactly the shape of its clip
    // shows the ground faintly in the band. Pieces clipped away still count in pieces_drawn.
    // A frame that used a shape leaves binding point 0 of GL_UNIFORM_BUFFER, and the generic
    // uniform buffer binding, with no buffer at flush() and finish_frame(): bind yours again if
    // your own programs use them.
    // Proved by: renderer_2d_facade_clip_test (refusals, the empty clip, the ceiling, outside a
    // frame). Proved by: draw2d_clip_parity_test (the pixels of rounded, turned, nested and smooth
    // clips).
    GLINTFX_API void push_clip_shape(const gltfx_clip_shape &shape) noexcept;

    // Filled triangles, each corner with its own colour. `vertices` and
    // `indices` are read only during this call (docs/api-conventions.md R11);
    // the library copies what it needs. `fill_triangles` reads the vertices
    // in order, three at a time. `fill_indexed_triangles` reads each three
    // indices as three vertices of the span. Two names, not one overload with
    // an empty span: `fill_triangles(v, {})` is ambiguous in g++ and clang++
    // (D-W8-282).
    //
    // One call is one piece, whatever the method (D-W8-287). A refused call is
    // refused WHOLE and counted once, never triangle by triangle. An empty
    // call (no vertices, or no indices) does nothing and is not a piece.
    // Refused, counted in the report, never an exception. The first rule
    // that applies names the reason:
    //   1. more than 2^32 vertices, which a 32-bit index cannot address:
    //      too_many_vertices;
    //   2. a vertex count (no indices) or an index count that is not a
    //      multiple of three: count_not_multiple_of_three;
    //   3. an index that is not a vertex of this span: index_out_of_range;
    //   4. a NaN in any position or colour: not_a_number; then an
    //      infinity in any of them: infinite;
    //   5. a position that the batch transform turns into a pixel
    //      coordinate larger in magnitude than about 1.7e38, where the
    //      vertex program would overflow: pixel_position_out_of_range.
    GLINTFX_API void fill_triangles(std::span<const gltfx_vertex_2d_world> vertices,
                                    gltfx_draw_layer layer = {}) noexcept;
    GLINTFX_API void fill_indexed_triangles(std::span<const gltfx_vertex_2d_world> vertices,
                                            std::span<const std::uint32_t> indices,
                                            gltfx_draw_layer layer = {}) noexcept;

    // A straight line from `segment.start` to `segment.end`, `style.stroke.thickness`
    // wide, with the end caps `style.cap`. The thickness is in the unit
    // `style.stroke.unit` (stroke.hpp): world by default, pixel on request. A
    // zero-length line (start equals end) draws the cap alone: nothing for `flat`,
    // a square for `square`, a disc for `rounded`, as SVG 2 defines it (D-W8-270).
    // D-W8-354: segment, style and colour are grouped; four parameters at most.
    //
    // One call is one piece. A line of zero thickness, or of zero length with
    // `flat`, is a piece of zero area: drawn, covering no pixel. The square of
    // a zero-length line is aligned with the axes of the space of its unit: the
    // world's (turned and scaled with the batch) or the screen's. A rounded cap
    // is half a disc of radius half the thickness: on the screen, half an
    // ellipse when a world-unit line is scaled unevenly. On the surface, its
    // edge is made of straight segments at most `curve_max_error_pixels`
    // (renderer_2d_desc.hpp, default 0.25) away from the true curve on the
    // screen, plus the rounding of their corners that fill_ellipse() states,
    // under the two conditions of fill_ellipse(): its larger radius on the
    // screen is at most 2^40 pixels, and the 1024 segments one cap may use
    // are enough for that distance. The part of a cap that lies off the
    // surface may be drawn coarser; no pixel on the surface changes for that.
    // Refused, counted in the report, never an exception.
    // The first rule that applies names the reason:
    //   1. a NaN in the start, the end, the thickness or the colour:
    //      not_a_number; then an infinity in any of them: infinite;
    //   2. a negative thickness: negative_size;
    //   3. a thickness unit or a cap outside its enumeration: unknown_option;
    //   4. a point of the outline that the batch transform turns into a pixel
    //      coordinate larger in magnitude than about 1.7e38, where the vertex
    //      program would overflow, or a rounded cap whose larger radius on the
    //      screen passes the largest double: pixel_position_out_of_range.
    // Proved by: stroke_geometry_test (the outline of each cap and unit).
    // Proved by: stroke_line_check_test (the order of the refusals).
    // Proved by: stroke_line_pixels_test (caps in both units, under a
    // turned and unevenly scaled transform, of radius 1 to 2^40 pixels on
    // the screen and distance 1/16 to 8 pixels, swept on a surface of 800 by
    // 600 pixels with their float corners within the distance plus the
    // rounding, and the ends of every segment on it within their reach of the
    // band, the largest larger radius checked to pass 2^39; a cap of radius 50000
    // pixels; the distance read by the
    // cap; a cap just off the surface cut with no reach; the cap that cannot
    // be measured, refused).
    // Proved by: renderer_2d_impl_test (the distance given to open() sets the
    // segments of a cap).
    // Proved by: arc_parameters_test (the two conditions of the distance; the
    // half curve of a cap swept with a larger radius of 1 to 2^40 pixels, the
    // largest checked to pass 2^39.5, and distance 1/16 to 8 pixels, on
    // surfaces of 1920 by 1080 and 16384 by 16384 pixels, on its parameters,
    // in double, before any rounding to single precision; the coarser edge
    // off the surface).
    GLINTFX_API void stroke_line(gltfx_segment_world segment, gltfx_line_style style,
                                 gltfx_rgba color, gltfx_draw_layer layer = {}) noexcept;

    // The outline of an axis-aligned rectangle, grown by `style.align`: centered
    // on the edge (the default), inside the rectangle, or outside it. The
    // four sides do not overlap at the corners, so a half-transparent
    // outline has no darker corner. D-W8-354: four parameters at most.
    //
    // One call is one piece. The corners are square: each side meets the next
    // at a right angle. The thickness is in the unit `style.stroke.unit`
    // (stroke.hpp): in world unit the outline is the world outline carried by
    // the batch transform; in pixel unit it keeps its thickness on the screen
    // at every zoom. When the part of the outline that grows inward reaches
    // the middle of the rectangle's shorter side (the sides measured in the
    // unit of the thickness), there is no hole: the outline fills its outer
    // rectangle. Centered, that is a thickness of the whole shorter side or
    // more; inside, of half of it or more; outside, never. A rectangle
    // with no width or no height has no hole either, and the outline is, by
    // alignment: centered, the bar of the thickness around the segment;
    // inside, a piece of zero area, drawn, covering no pixel; outside, the
    // rectangle grown by the thickness, filled. A thickness of zero is a piece
    // of zero area: drawn, covering no pixel. Refused, counted in the report,
    // never an exception. The first rule that applies names the reason:
    //   1. a NaN in the corner, the size, the thickness or the colour:
    //      not_a_number; then an infinity in any of them: infinite;
    //   2. a negative width, height or thickness: negative_size;
    //   3. a thickness unit or an alignment outside its enumeration:
    //      unknown_option;
    //   4. a point of the outline that the batch transform turns into a pixel
    //      coordinate larger in magnitude than about 1.7e38, where the vertex
    //      program would overflow: pixel_position_out_of_range.
    // Proved by: stroke_rect_geometry_test (the outline of each alignment and unit).
    // Proved by: stroke_rect_check_test (the order of the refusals).
    // Proved by: draw2d_shapes_parity_test (the half-transparent corner).
    GLINTFX_API void stroke_rect(gltfx_rect_world rect, gltfx_rect_outline_style style,
                                 gltfx_rgba color, gltfx_draw_layer layer = {}) noexcept;

    // Makes a texture from `image`, on this renderer's context. The pixels
    // are read only during this call (docs/api-conventions.md R11): the
    // library converts them (core/image_view.hpp says to what) and keeps
    // its own copy on the graphics card (made updatable and with reduced
    // levels, one in the library's memory as well: see update_texture()).
    // Refused as gltfx_err, never an
    // exception (R1, R3), and the first refusal of this list wins:
    //   - invalid_argument: "width" or "height" is zero; "pixel_format" is
    //     `unspecified` or a value this build does not know; "bytes_per_row"
    //     or "pixels" does not hold the image (see image_view.hpp); "filter"
    //     is not a value of gltfx_texture_filter; "mipmap_levels" is more
    //     reduced levels than this size allows (texture_2d_desc.hpp).
    //   - the error of this renderer's context, as it came, when the
    //     context cannot be made current (nothing was touched).
    //   - unsupported, rejected_value() "width" or "height": larger than
    //     the card allows (the limit is read from the card, never assumed).
    //   - out_of_memory, rejected_value() "texture_create": the library ran
    //     out of memory (os_error_code() zero), or the card did
    //     (os_error_code() the GL code).
    //   - platform_failure, rejected_value() "texture_create": the card
    //     refused the texture for another reason (os_error_code() the GL
    //     code).
    // Like begin_frame(), this call makes this renderer's context current
    // before it touches GL. It sets the pixel-unpack state it reads with (no
    // unpack buffer, alignment 1, row length and skips zero) and leaves it
    // so, with no texture bound and texture unit 0 active.
    // Proved by: texture_desc_validation_test (each invalid_argument, by
    // name and in this order, in the check this call makes first).
    // Proved by: texture_upload_test (the creation this call forwards to,
    // over a fake GL: the context first, the card's limit, the two memory
    // failures, the unpack state set and left so, the stored texels
    // uploaded as sRGB, every reduced level).
    // Proved by: draw2d_parity_test (this call on a real context, over a
    // pixel-unpack buffer and unpack state left by the caller: the texture
    // opens with its size, the unpack state, the binding and the unit read
    // back as said above, and a zero width is refused by name).
    [[nodiscard]] GLINTFX_API gltfx_rslt<gltfx_texture_2d>
    create_texture(gltfx_image_view image, gltfx_texture_2d_desc desc = {}) noexcept;

    // Overwrites the part of `texture` that starts at texel (x, y) with
    // `image`, on this renderer's context. The pixels are read only during
    // this call, as create_texture() reads them
    // (docs/api-conventions.md R11). Only a texture made with
    // gltfx_texture_2d_desc::updatable can be changed. Refused as gltfx_err,
    // never an exception, and the first refusal of this list wins:
    //   - invalid_argument, rejected_value() "texture": the texture is not
    //     open, or belongs to another renderer;
    //   - invalid_argument, rejected_value() "updatable": the texture was
    //     made without gltfx_texture_2d_desc::updatable;
    //   - invalid_argument: "pixel_format", "bytes_per_row" or "pixels" as
    //     for create_texture(); "rect": the rectangle from (x, y), of the
    //     image's size, reaches past the texture (an image with no width may
    //     start at x equal to the texture's width, and likewise for y);
    //   - the error of this renderer's context, as it came, when the
    //     context cannot be made current (nothing was touched);
    //   - out_of_memory, rejected_value() "texture_update": the library ran
    //     out of memory (os_error_code() zero), or the card did
    //     (os_error_code() the GL code);
    //   - platform_failure, rejected_value() "texture_update": the card
    //     refused the writing for another reason (os_error_code() the GL
    //     code).
    // Every GL error the writing raised is read by this call, so none is
    // left for a later call to report. When the library runs out of
    // memory, nothing was touched. When the card refuses (out_of_memory or
    // platform_failure with a GL code), the library's memory is given back
    // exactly as it was before the call, so no refused texel reaches the
    // card through a later update; on the card, what the rectangle and the
    // reduced texels it touches hold is unspecified until an update that
    // covers the rectangle succeeds (OpenGL ignores the write it refuses,
    // not the writes before it). After out_of_memory from the card, OpenGL
    // leaves its whole state undefined: the texture's content on the card
    // is unspecified, and the way back is to make the texture again.
    //
    // An image with no width or no height is an empty update: once the
    // checks above pass, the call succeeds and does nothing (no texel
    // written, no GL call, the context not made current).
    //
    // The texture is READ at the send: updating it changes what the pieces
    // not yet sent show. This call does NOT send the batch. To keep the
    // previous content in those pieces, call flush() before it. The barrier
    // belongs to the consumer and is explicit.
    //
    // A texture with reduced levels has the reduced texels the change
    // touches recomputed, exactly as create_texture() computes them. For
    // that, an updatable texture with reduced levels keeps the texels of
    // every level in the library's memory too, from its creation to its
    // destruction: at least width x height x 4 bytes and less than twice
    // that (gltfx_texture_2d_desc::updatable gives the exact count); any
    // other texture keeps none.
    // Like create_texture(), this call makes this renderer's context current
    // before it touches GL, sets the pixel-unpack state it reads with (no
    // unpack buffer, alignment 1, row length and skips zero) and leaves it
    // so, with no texture bound and texture unit 0 active.
    // Proved by: texture_update_region_test (each invalid_argument, by name
    // and in this order, and the empty update).
    // Proved by: texture_update_test (the writing, over a fake GL: the
    // context first, the memory, the rectangle of each level, the reduced
    // texels equal to those of a texture made from the whole new image, the
    // unpack state set and left so; a writing the card refuses gives the
    // library's memory back, leaves no GL error behind, and never reaches
    // the card through a later update; the texels kept, counted).
    // Proved by: texture_update_kept_test (the rectangle each level
    // touches; the same swap twice gives the kept texels back, byte for
    // byte).
    // Proved by: renderer_2d_impl_test (an update in an open frame sends
    // nothing; an empty update makes no GL call).
    // Proved by: draw2d_parity_test (this call on a real context, over a
    // hostile unpack state: the state read back as said above; a rectangle
    // past the texture and a texture made without updatable refused by
    // name; an empty update succeeds).
    [[nodiscard]] GLINTFX_API gltfx_rslt<void> update_texture(gltfx_texture_2d &texture,
                                                              std::uint32_t x, std::uint32_t y,
                                                              gltfx_image_view image) noexcept;

    // Draws the region of `paint.region` from `texture` into the axis-aligned
    // rectangle `rect` (world space, like fill_rect), multiplied by `paint.tint`
    // as texture_region.hpp says. Mirroring is applied to the source, not to
    // the rectangle. Refused as ONE piece, counted in the report, never an
    // exception, for the first of these reasons, in this order:
    //   - not_a_number, then infinite: a value of the rectangle, of the
    //     source region or of the tint that is not a finite number;
    //   - negative_size: the rectangle or the source region with a negative
    //     width or height;
    //   - unknown_option: the mirror is a value outside its enumeration;
    //   - texture_not_open: the texture is released or was never opened;
    //   - texture_other_renderer: the texture belongs to another renderer;
    //   - region_out_of_range: the source rectangle is outside the texture;
    //   - pixel_position_out_of_range: the batch transform takes a corner
    //     outside the range the drawing program can scale, as for fill_rect.
    // A textured piece is painted in the same order as every other piece
    // (layer, then submission); a change of texture never reorders. In a
    // flush the graphics card accepts, each texture the library binds to
    // draw counts once in texture_switches: a change of texture between two
    // draw calls, a change to or from no texture, and the first texture of
    // every flush (the count starts again from no texture at every flush).
    // A flush the card refuses counts none (frame_2d_report.hpp).
    // D-W8-354: texture, paint and rect with the layer; four parameters at most.
    // Proved by: renderer_2d_impl_test (each reason in this order, over a
    // fake GL; the corners read the region by role and mirror; a texture
    // between two untextured pieces is three draw calls in paint order and
    // two switches; a flush the card refuses adds no switch).
    // Proved by: draw2d_texture_parity_test (on a real context, in both
    // values of srgb_framebuffer: textures A, B, A painted in that order
    // with three switches; a solid, a textured and a solid piece with two;
    // the four mirrors read back texel by texel; the tint over black).
    GLINTFX_API void draw_texture(const gltfx_texture_2d &texture, gltfx_texture_paint paint,
                                  gltfx_rect_world rect, gltfx_draw_layer layer = {}) noexcept;

    // Draws the frame `paint.patch`, cut from the region `paint.region` of `texture`, into the
    // axis-aligned rectangle `rect` (world space, like fill_rect), multiplied by `paint.tint` as
    // texture_region.hpp says; nine_patch.hpp says how the frame is cut, sized, tiled, mirrored
    // and sampled. The whole frame is ONE piece, whatever the number of its parts and tiles.
    // Refused as one piece, counted in the report, never an exception, for the first of these
    // reasons, in this order:
    //   - not_a_number, then infinite: a value of the rectangle, of the source region, of the
    //     tint, of a cut or of a width that is not a finite number;
    //   - negative_size: the rectangle or the source region with a negative width or height, or
    //     a negative cut or width;
    //   - unknown_option: the mirror or a repeat mode is a value outside its enumeration;
    //   - texture_not_open: the texture is released or was never opened;
    //   - texture_other_renderer: the texture belongs to another renderer;
    //   - region_out_of_range: the source rectangle is outside the texture;
    //   - too_many_vertices: the frame would need more than 65536 tiles, each corner, each
    //     stretched part and each repetition of a tiled part counting as one;
    //   - pixel_position_out_of_range: the batch transform takes a corner of the rectangle
    //     outside the range the drawing program can scale, as for fill_rect.
    // A refused frame draws nothing, not even the parts that alone would have been valid. A
    // frame that is drawn is counted in the report as a piece of draw_texture() is, and is
    // painted in the same order as every other piece (layer, then submission). Frames of one
    // texture painted one after the other, with nothing between them, share the draw call and
    // the texture switch of the first of them. A frame never shares a draw call with a piece
    // that is not a frame, not even one of the same texture.
    // D-W8-354: texture, paint and rect with the layer; four parameters at most.
    // Proved by: nine_patch_check_test (each reason in this order, each pair of neighbors
    // crossed; 65536 tiles drawn and 65537 refused).
    // Proved by: renderer_2d_impl_test (over a fake GL, the crossings the renderer decides
    // itself: a released texture of another renderer is refused as texture_not_open, not as
    // texture_other_renderer; a frame of 65537 tiles under a batch transform that takes a
    // corner out of range is refused as too_many_vertices, not as pixel_position_out_of_range;
    // and a rotated rectangle with only its bottom-right corner out of range is refused as
    // pixel_position_out_of_range).
    //
    // Proved by: renderer_2d_impl_test (over a fake GL: a frame is one piece, counted
    // once, drawn or refused; a refused frame sends nothing; the layer; two frames of one
    // texture in one draw call with one switch; a draw_texture() piece, a frame and
    // another draw_texture() piece, all of one texture, in three draw calls in that
    // order).
    // Proved by: draw2d_texture_parity_test (NP3: the four repeat modes of the top edge; NP8: the
    // order of paint between a frame and textures; NP11: the tint; NP12: a refused frame paints
    // nothing, and the report counts it).
    GLINTFX_API void draw_nine_patch(const gltfx_texture_2d &texture, gltfx_nine_patch_paint paint,
                                     gltfx_rect_world rect, gltfx_draw_layer layer = {}) noexcept;

    // Draws the frame `paint.patch`, cut from the image of the receipt `paint.slot`
    // (texture_atlas.hpp), into the axis-aligned rectangle `rect` (world space, like fill_rect),
    // multiplied by `paint.tint`: the pixels draw_nine_patch() gives from atlas.texture(), with
    // atlas.region_of(paint.slot) as the region and the same mirror, frame and tint. The frame
    // reads only its own image: where a sample reaches past an edge of the image, it reads the
    // margin of the image's cell, made of copies of the image's edge texels (texture_atlas.hpp,
    // THE CELL), never another image of the atlas, not at a reduced level either (MARGIN AND
    // REDUCED LEVELS). Against the same image in a standalone texture the pixels are not promised
    // equal: the two textures differ in size, so the same texel has another coordinate, and the
    // filtered color may round to another value. Include <glintfx/draw2d/texture_atlas.hpp> to call
    // it. The whole frame is ONE piece, whatever the number of its parts and tiles. Refused as one
    // piece, counted in the report, never an exception, for the first of these reasons, in this
    // order:
    //   - not_a_number, then infinite: a value of the rectangle, of the tint, of a cut or of a
    //     width that is not a finite number;
    //   - negative_size: the rectangle with a negative width or height, or a negative cut or
    //     width;
    //   - unknown_option: the mirror or a repeat mode is a value outside its enumeration;
    //   - texture_not_open: the atlas was moved from;
    //   - texture_other_renderer: the atlas was opened on another renderer;
    //   - region_other_atlas: another atlas handed the receipt out (its owner is not 0 and not
    //     the atlas's), as draw_atlas_image() says in full;
    //   - stale_region: the receipt is not current (its owner is 0, or its rect, id and
    //     generation are not those of a cell in use now), as draw_atlas_image() says in full;
    //   - too_many_vertices: the frame would need more than 65536 tiles, counted as for
    //     draw_nine_patch();
    //   - pixel_position_out_of_range: the batch transform takes a corner of the rectangle
    //     outside the range the drawing program can scale, as for fill_rect.
    // A refused frame draws nothing, not even the parts that alone would have been valid. The
    // receipt is read at this call. Nothing reads it again: a frame accepted before
    // release_slot() waits with the other pieces until the batch is sent, and shows what the
    // texture holds then (texture_atlas.hpp, NOT A BARRIER). An accepted frame is painted,
    // counted and sent as a frame of draw_nine_patch() on atlas.texture() is: frames of one atlas
    // painted one after the other, with nothing between them, share the draw call and the texture
    // switch of the first of them, and a frame never shares a draw call with a piece that is not
    // a frame, not even an image of the same atlas.
    // D-W8-354: four parameters at most.
    // Proved by: renderer_2d_impl_test (over a fake GL: each reason in this order, counted once
    // in its own counter, sending nothing; each pair of neighboring reasons crossed, except two:
    // region_other_atlas with stale_region, which the atlas decides when it reads the receipt,
    // as draw_atlas_image() says, and stale_region with too_many_vertices, which no call can
    // hold: a receipt that is not current gives the frame no image to cut, so no tile; the
    // vertices sent, byte for byte, those of draw_nine_patch() over atlas.texture() and
    // region_of() for each of the four mirrors, in a cell that does not start at the origin, with
    // a repeat edge; the limits each tile of that cell sends, against values decided in the test;
    // a frame accepted before release_slot() sent at the flush; a call counted as one piece,
    // drawn, refused or dropped for lack of memory; two frames of one atlas in one draw call with
    // one switch; an image of the atlas, a frame and another image, in three draw calls in that
    // order).
    // Proved by: atlas_receipt_check_test (the check of the receipt this call shares with
    // draw_atlas_image(): one case per reason, and the owner's reasons before the receipt's).
    // Proved by: draw2d_texture_parity_test (on a real context, in both values of
    // srgb_framebuffer: a frame of an image whose cell sits beside a cell of another color, drawn
    // larger with the linear filter, stretched at 24x16 and 26x18 and with repeat at 40x16, its
    // pixels equal, byte for byte, to those of draw_nine_patch() over atlas.texture() and
    // atlas.region_of() for the same region, with no pixel of the neighbor's color; the same frame
    // with repeat at 40x18 and, only with srgb_framebuffer off, stretched at 26x18, equal, byte for
    // byte, to those of draw_nine_patch() over the same image in a standalone texture; a stale
    // receipt paints nothing). The equality with the standalone texture is what was measured at
    // those sizes, not a promise. It was measured different on Windows (WARP), srgb_framebuffer
    // off: 4 of 384 pixels at 24x16 and 19 of 640 at 40x16, by up to 13 levels of 255; and on Linux
    // (llvmpipe), srgb_framebuffer on: 3 of 468 at 26x18 and 4 of 180 at 18x10, by 1 level. On
    // Windows srgb_framebuffer=on is a declared absence of the test.
    GLINTFX_API void draw_atlas_nine_patch(const gltfx_texture_atlas &atlas,
                                           gltfx_atlas_nine_patch_paint paint,
                                           gltfx_rect_world rect,
                                           gltfx_draw_layer layer = {}) noexcept;

    // Draws the region of `paint.region` from `texture` into a free
    // quadrilateral, with PROJECTIVE interpolation: a straight line of the
    // texture stays a straight line on the screen, even when the quad is a
    // trapezoid. The corner roles of gltfx_quad_world say where the texture's
    // top-left lands. Refused as ONE piece, counted in the report, for the
    // reasons of draw_texture (negative_size only for the source region: a
    // quadrilateral has no size), in its order, with `degenerate_quad` just
    // before pixel_position_out_of_range: the corners do not define a
    // projective mapping (three of them on one line, a quad whose edges
    // cross, or a corner that points inward; a quad of zero area has its
    // corners on one line, so it is refused the same way). Whether the
    // corners define a mapping is decided exactly, for any finite corners,
    // at any size, place and mix of magnitudes: no rounding enters that
    // answer. Quads that do define a mapping are refused as
    // `degenerate_quad` in one case only: when the diagonals cross so close
    // to one corner (closer than about 2^-64 of the diagonal's length) that
    // a projective weight of the quad would be 2^63 or more. Every quad
    // that does define a mapping and is drawn carries its four weights to
    // the graphics card multiplied by one common power of two, which leaves
    // the mapping as it is, so that each weight lies between 2^-32 and 2^32
    // (OpenGL 3.3 core profile specification, section 2.1.1: the largest
    // magnitude a texture coordinate can hold must be at least 2^32).
    // D-W8-354: four parameters at most.
    // Proved by: renderer_2d_impl_test (degenerate_quad after the texture's
    // reasons; the projective weight of each corner reaches the vertex).
    // Proved by: textured_quad_corners_test (a quad whose largest weight is
    // 2^63 or more, refused, the one past the largest float included; one
    // of 2^64/3, carried with the others below 2^32 by one power of two).
    // Proved by: projective_quad_test (the decision for quads of mixed
    // magnitudes, from slivers a few multiples of the smallest double tall
    // to half widths of 2^1023, and for every small whole-number quad; a
    // quad whose weight would pass the largest double, refused).
    // Proved by: draw2d_texture_parity_test (on a real context: a
    // checkerboard drawn into a trapezoid reads back, pixel by pixel, the
    // square the homography of the four corners puts there, including
    // pixels a drawing that ignored the projective weight would get wrong).
    GLINTFX_API void draw_texture_quad(const gltfx_texture_2d &texture, gltfx_texture_paint paint,
                                       gltfx_quad_world corners,
                                       gltfx_draw_layer layer = {}) noexcept;

    // Draws the image of the receipt `paint.slot` (texture_atlas.hpp) into the axis-aligned
    // rectangle `rect` (world space, like fill_rect), multiplied by `paint.tint`, the whole image
    // and nothing around it: the pixels draw_texture() gives from atlas.texture() and
    // atlas.region_of(paint.slot) with the same mirror and tint. Mirroring is applied inside the
    // image, wherever in the atlas its cell is. Include <glintfx/draw2d/texture_atlas.hpp> to call
    // it. Refused as ONE piece, counted in the report, never an exception, for the first of these
    // reasons, in this order:
    //   - not_a_number, then infinite: a value of the rectangle or of the tint that is not a
    //     finite number;
    //   - negative_size: the rectangle with a negative width or height;
    //   - unknown_option: the mirror is a value outside its enumeration;
    //   - texture_not_open: the atlas was moved from;
    //   - texture_other_renderer: the atlas was opened on another renderer;
    //   - region_other_atlas: the owner of the receipt is not 0 and not the atlas's, whatever the
    //     other fields say: another atlas handed it out, its owner was changed, or the atlas had
    //     it before it received another atlas by move assignment;
    //   - stale_region: the owner of the receipt is 0 (it was never handed out, the default
    //     gltfx_atlas_slot among them), or it is the atlas's and the rect, id and generation are
    //     not those of a cell in use now (the cell was released, or one of them was changed);
    //   - pixel_position_out_of_range: the batch transform takes a corner outside the range the
    //     drawing program can scale, as for fill_rect.
    // The receipt is read at this call, and reading it asks for no memory. Nothing reads it again:
    // a piece kept before release_slot() stays in the frame, and shows what the texture holds when
    // the batch is sent (texture_atlas.hpp, NOT A BARRIER). A kept piece is painted, counted and
    // sent as a piece of draw_texture() on the same texture is: images of one atlas painted one
    // after the other, with nothing between them, share the draw call and the texture switch of
    // the first of them: each one after it adds neither.
    // Proved by: renderer_2d_impl_test (each reason in this order, each pair of neighbours crossed,
    // over a fake GL; the vertices sent, byte for byte, those of draw_texture() for each mirror and
    // a tint; each reason's own counter; the layer; no frame open; two images in one draw call
    // with one switch).
    // Proved by: texture_atlas_test (over a fake GL, the atlas itself: what each kind of receipt
    // reads, the region of the image by hand, and that reading it asks for no memory, counted).
    // Proved by: draw2d_texture_parity_test (on a real context, in both values of srgb_framebuffer,
    // through the library: each mirror read back by quarter in a cell that does not start at the
    // origin; pixels equal to draw_texture()'s; a default, a released and another atlas's receipt,
    // and a moved-from atlas, counted and painting nothing; a position of half a pixel, a moving
    // transform and one texel stretched reading only the image; two images in one draw call with
    // one switch; the layer; the tint; a kept piece showing what the cell holds at the flush).
    GLINTFX_API void draw_atlas_image(const gltfx_texture_atlas &atlas, gltfx_atlas_paint paint,
                                      gltfx_rect_world rect, gltfx_draw_layer layer = {}) noexcept;

    // Draws the image of the receipt `paint.slot` (texture_atlas.hpp) into a free quadrilateral,
    // multiplied by `paint.tint`, the whole image and nothing around it, with the PROJECTIVE
    // interpolation of draw_texture_quad(): the pixels draw_texture_quad() gives from
    // atlas.texture() and atlas.region_of(paint.slot) with the same mirror and tint. The corner
    // roles of gltfx_quad_world say where the top-left of the image lands. Mirroring is applied
    // inside the image, not to the corners, wherever in the atlas its cell is. Include
    // <glintfx/draw2d/texture_atlas.hpp> to call it. Refused as ONE piece, counted in the
    // report, never an exception, for the first of these reasons, in this order:
    //   - not_a_number, then infinite: a value of a corner or of the tint that is not a finite
    //     number;
    //   - unknown_option: the mirror is a value outside its enumeration;
    //   - texture_not_open: the atlas was moved from;
    //   - texture_other_renderer: the atlas was opened on another renderer;
    //   - region_other_atlas: another atlas handed the receipt out (its owner is not 0 and not
    //     the atlas's), as draw_atlas_image() says in full;
    //   - stale_region: the receipt is not current (its owner is 0, or its rect, id and
    //     generation are not those of a cell in use now), as draw_atlas_image() says in full;
    //   - degenerate_quad: the corners do not define a projective mapping, decided as for
    //     draw_texture_quad();
    //   - pixel_position_out_of_range: the batch transform takes a corner outside the range the
    //     drawing program can scale, as for fill_rect.
    // The receipt is read at this call. Nothing reads it again: a piece kept before
    // release_slot() stays in the frame, and shows what the texture holds when the batch is sent
    // (texture_atlas.hpp, NOT A BARRIER). A kept piece is painted, counted and sent as a piece of
    // draw_texture_quad() on atlas.texture() is: right after a textured piece of the same atlas,
    // with nothing between them, it shares that piece's draw call and texture switch.
    // Proved by: renderer_2d_impl_test (each reason in this order, each pair of neighbours
    // crossed, over a fake GL; each reason's own counter, once, and nothing painted; the vertices
    // sent, byte for byte, those of draw_texture_quad() over atlas.texture() and region_of() for
    // each of the four mirrors and a tint, in a cell that does not start at the origin; the
    // layer; a piece kept before release_slot() sent at the flush; an image and a quad of one
    // atlas, one after the other, in one draw call with one switch).
    // Proved by: atlas_receipt_check_test (the check of the receipt this call shares with
    // draw_atlas_image(): one case per reason, in this order).
    // Proved by: draw2d_texture_parity_test (on a real context: the quad of an atlas equal,
    // pixel by pixel, to draw_texture_quad() over the same region; a stale receipt paints
    // nothing).
    GLINTFX_API void draw_atlas_quad(const gltfx_texture_atlas &atlas, gltfx_atlas_paint paint,
                                     gltfx_quad_world corners,
                                     gltfx_draw_layer layer = {}) noexcept;

    // Filled triangles textured from `texture`, each vertex with its own position (world space,
    // like fill_triangles), tint and texel coordinate (gltfx_textured_vertex_2d,
    // texture_region.hpp). `vertices` and `indices` are read only during this call
    // (docs/api-conventions.md R11). `fill_textured_triangles` reads the vertices in order, three
    // at a time; `fill_indexed_textured_triangles` reads each three indices as three vertices of
    // the span (two names, as fill_triangles and fill_indexed_triangles). The texture is read
    // AFFINELY across each triangle, with the filter of the texture (draw_texture_quad() is the
    // projective reading), and each texel is multiplied by the tint of its vertex, interpolated
    // across the triangle, as texture_region.hpp says.
    //
    // Texel (0, 0) is the top-left corner of the texture: the outer corner of the first texel of
    // its first row, the first row of the image it was made from. x grows along the row and y
    // grows DOWN, from one row to the next. The edges of a texel lie on whole numbers, so the
    // center of the first texel is (0.5, 0.5), as PIXELS says for the surface.
    // A triangle is drawn whatever the order of its three vertices, clockwise or counter-clockwise
    // on the screen: none is dropped for its orientation, because face culling is off whenever the
    // renderer draws (flush() lists the state it sets).
    // The triangles are blended over what the surface already holds as every piece is: the color
    // premultiplied, (ONE, ONE_MINUS_SRC_ALPHA), as COLOR and flush() say.
    // The call checks each vertex and each index a fixed number of times and copies the vertices,
    // their texel coordinates and the indices into the frame's storage; its work and the memory it
    // takes grow linearly with the number of vertices and indices, and the checking and the
    // copying happen in this call, before the frame is sent.
    //
    // One call is one piece. An empty call (no vertices, or no indices) does nothing and
    // is not a piece, whatever the texture. Refused WHOLE, counted once in the report, never an
    // exception, for the first of these reasons, in this order:
    //   1. more than 2^32 vertices, which a 32-bit index cannot address: too_many_vertices;
    //   2. a vertex count (no indices) or an index count that is not a multiple of three:
    //      count_not_multiple_of_three;
    //   3. an index that is not a vertex of this span: index_out_of_range;
    //   4. a NaN in any position, tint or texel coordinate: not_a_number; then an infinity in
    //      any of them: infinite;
    //   5. texture_not_open, then texture_other_renderer, as for draw_texture();
    //   6. a texel coordinate outside 0..width by 0..height of the texture (its edges are inside):
    //      region_out_of_range. A coordinate past an edge is refused, never clamped nor repeated;
    //   7. a position that the batch transform turns into a pixel coordinate larger in magnitude
    //      than about 1.7e38, where the vertex program would overflow: pixel_position_out_of_range.
    // A textured triangle piece is painted in the same order as every other piece and counts its
    // texture in texture_switches as draw_texture() says; right after a textured piece of the same
    // texture, it is drawn in the same draw call.
    // Proved by: renderer_2d_impl_test (each reason in this order but too_many_vertices, over a
    // fake GL; an empty call asks nothing of the texture; each vertex reaches the card with its
    // texel coordinate divided by the texture's size, q = 1 and the tint premultiplied; a
    // rectangle and a triangle of one texture are one draw call).
    // Proved by: triangle_list_check_test (too_many_vertices, from a count handed to the check
    // and not from a span: the counts alone refuse 2^32 + 1 vertices, before the multiple of
    // three; an infinity in a position, a tint or either texel coordinate is infinite; and,
    // within one call, a NaN before an infinity).
    // Proved by: draw2d_texture_parity_test (on a real context, in both values of
    // srgb_framebuffer: two indexed triangles of opposite orientations put each texel of a 2 x 2
    // texture in its quarter, the first texel of the first row at the top left; a vertex tint of
    // alpha 0.5 over black reads the value the tint of draw_texture() is held to; a rectangle and
    // a triangle of one texture are one draw call and one switch).
    // Proved by: draw2d_parity_test (front faces culled before the frame, and face culling read
    // back off after flush()).
    // Proved by: piece_list_test and triangle_store_test (a textured triangle piece keeps its
    // texture and one read per vertex in the frame's storage; an untextured one grows no read
    // storage).
    GLINTFX_API void fill_textured_triangles(const gltfx_texture_2d &texture,
                                             std::span<const gltfx_textured_vertex_2d> vertices,
                                             gltfx_draw_layer layer = {}) noexcept;
    GLINTFX_API void fill_indexed_textured_triangles(
        const gltfx_texture_2d &texture, std::span<const gltfx_textured_vertex_2d> vertices,
        std::span<const std::uint32_t> indices, gltfx_draw_layer layer = {}) noexcept;

    // Filled triangles textured from the image of the receipt `atlas_triangles.slot`
    // (texture_atlas.hpp), each vertex with its own position (world space, like fill_triangles),
    // tint and texel coordinate (gltfx_textured_vertex_2d, texture_region.hpp). The texel
    // coordinate is in texels of the IMAGE, not of the atlas: texel (0, 0) is the top-left
    // corner of the image, as fill_textured_triangles() says with the image in place of the
    // texture, so the center of its first texel is (0.5, 0.5) and (width, height) of the image
    // is its bottom-right corner, wherever in the atlas its cell is. The library moves each
    // coordinate into the cell, adding the top-left corner of
    // atlas.region_of(atlas_triangles.slot): the vertices sent are those fill_textured_triangles()
    // sends for atlas.texture() with the coordinates so moved. There is no mirror field: to mirror
    // the image, write the texel coordinates mirrored. `atlas_triangles.vertices` and `indices` are
    // read only during this call (docs/api-conventions.md R11). `fill_atlas_triangles` reads the
    // vertices in order, three at a time; `fill_indexed_atlas_triangles` reads each three indices
    // as three vertices of the span (two names, as fill_textured_triangles and
    // fill_indexed_textured_triangles). Include <glintfx/draw2d/texture_atlas.hpp> to call them.
    // Proved by: renderer_2d_impl_a_bad_list_is_refused_the_same_way_by_both_triangle_calls (the
    // same invalid list, for each list reason, refused for the same first reason by
    // fill_textured_triangles() and by fill_atlas_triangles()); triangle_list_check_test (the
    // checks of the span, the count taken from the span).
    //
    // One call is one piece. An empty call (no vertices, or no indices) paints nothing and sends
    // nothing, and only its receipt is checked, at the call: texture_not_open if the atlas was
    // moved from, then region_other_atlas, then stale_region, as below, and never the renderer
    // the atlas was opened on. If one of them applies, the empty call is one piece, refused for
    // that reason and counted in the counter a call with vertices uses for it; if none applies,
    // it is not a piece and counts nothing. Any other call is refused WHOLE, counted once in the
    // report, never an exception, for the first of these reasons, in this order:
    //   1. more than 2^32 vertices, which a 32-bit index cannot address: too_many_vertices;
    //   2. a vertex count (no indices) or an index count that is not a multiple of three:
    //      count_not_multiple_of_three;
    //   3. an index that is not a vertex of this span: index_out_of_range;
    //   4. a NaN in any position, tint or texel coordinate: not_a_number; then an infinity in any
    //      of them: infinite;
    //   5. texture_not_open (the atlas was moved from), then texture_other_renderer (the atlas
    //      was opened on another renderer);
    //   6. region_other_atlas, then stale_region: the receipt, as draw_atlas_image() says;
    //   7. a texel coordinate outside 0..width by 0..height of the image (its edges are inside):
    //      region_out_of_range. The coordinate is checked as it was written, before it is moved
    //      into the cell. A coordinate past an edge is refused, never clamped nor repeated, so a
    //      triangle reads only the cell of its own image (texture_atlas.hpp, THE CELL);
    //   8. a position that the batch transform turns into a pixel coordinate larger in magnitude
    //      than about 1.7e38, where the vertex program would overflow: pixel_position_out_of_range.
    // The receipt is read at this call. Nothing reads it again: a piece kept before
    // release_slot() stays in the frame, and shows what the texture holds when the batch is sent
    // (texture_atlas.hpp, NOT A BARRIER). A piece of these calls is painted, counted and sent as a
    // piece of fill_textured_triangles() on atlas.texture() is: right after a textured piece of
    // the same atlas, it is drawn in the same draw call.
    // Proved by: draw2d_texture_parity_test (on a real context: triangles inside a cell read
    // no colour of the neighbouring cell; a stale receipt paints nothing).
    GLINTFX_API void fill_atlas_triangles(const gltfx_texture_atlas &atlas,
                                          gltfx_atlas_triangles atlas_triangles,
                                          gltfx_draw_layer layer = {}) noexcept;
    GLINTFX_API void fill_indexed_atlas_triangles(const gltfx_texture_atlas &atlas,
                                                  gltfx_atlas_triangles atlas_triangles,
                                                  std::span<const std::uint32_t> indices,
                                                  gltfx_draw_layer layer = {}) noexcept;

    // A filled ellipse (core/ellipse.hpp; a circle when its two radii are
    // equal): `ellipse.radius_x` and `ellipse.radius_y` turned by
    // `ellipse.rotation` about `ellipse.center`, in the world, then placed by
    // the batch transform like every other piece. D-W8-354: four parameters
    // at most.
    //
    // One call is one piece, painted as a fan of triangles from the centre.
    // On the surface, its edge is made of straight segments at most
    // `curve_max_error_pixels` (renderer_2d_desc.hpp, default 0.25) away from
    // the true edge on the screen, plus the rounding of their corners, while
    // two conditions hold: the larger radius on the screen is at most 2^40
    // pixels, and the 1024 segments one call may use are enough for that
    // distance. A very small distance on a very large surface can need more,
    // and then the distance drawn is larger than asked for. The part of the
    // edge that lies off the surface may be drawn coarser; no pixel on the
    // surface changes for that. THE ROUNDING OF THE CORNERS: every position
    // becomes single precision last (PRECISION, above), and rounding moves a
    // corner by at most 2^-24 of its distance from the origin of the screen,
    // or by 2^-149 pixel, whichever is more.
    // So the library ends every segment that reaches the surface within 1024
    // pixels of the BAND, the surface grown by one pixel on every side (or
    // within 652 times the distance, when that is more), unless the 1024
    // segments are enough for the distance but not for ending them that
    // near: then the segments are cut for the distance alone, and their
    // corners are rounded where they lie. Where the ends lie that near, the
    // rounding added to the distance is at most 2^-24 of the distance from
    // the origin of the farthest point the band and that reach allow: with
    // the default distance, less than 1/4000 of a pixel on a surface of 1920
    // by 1080 pixels, and less than 1/600 on one of 16384 by 16384. A radius
    // of zero is not refused: with one or
    // both radii zero, the filled ellipse is a piece of zero area, drawn,
    // covering no pixel. Refused, counted in the report, never an exception.
    // The first rule that applies names the reason:
    //   1. a NaN in the centre, a radius, the rotation or the colour:
    //      not_a_number; then an infinity in any of them: infinite;
    //   2. a radius below zero (-0.0 is zero): negative_size;
    //   3. a point of the edge that the batch transform turns into a pixel
    //      coordinate larger in magnitude than about 1.7e38, where the vertex
    //      program would overflow: pixel_position_out_of_range.
    // Proved by: ellipse_check_test (the order of the refusals).
    // Proved by: ellipse_pixels_test (the edge within the distance on the
    // surface; 400 ellipses of a larger radius of 64 to 2^39.5 pixels on the
    // screen, under a turned and unevenly scaled transform, at distances of
    // 1/16 to 8 pixels, swept on a surface of 800 by 600 pixels with their
    // float corners within the distance plus the rounding, and the ends of
    // every segment on it within their reach of the band, the largest larger
    // radius, measured on the true ellipse, checked to pass 2^39; the
    // rounding of a corner by the library's one narrowing, at most 2^-24 of
    // its distance from the origin, and all of it at a tie).
    // Proved by: arc_parameters_test (the two conditions of the distance; the
    // coarser edge off the surface; the ends of every segment on the surface
    // within their reach of the band, swept on 400 whole and half curves of a
    // larger radius of 1 to 2^40 pixels, the largest checked to pass 2^39.5,
    // at distances of 1/16 to 8 pixels, with reaches up to 4096 pixels, on
    // surfaces of 1920 by 1080 and 16384 by 16384 pixels; the segments cut
    // for the distance alone when the 1024 are too few to end them near, on
    // a curve built for it).
    // Proved by: renderer_2d_impl_test (one call is one piece; the distance
    // given to open() sets the segments).
    // Proved by: draw2d_shapes_parity_test (a filled circle read back as
    // pixels; a distance of 8 pixels draws the circle as a pentagon).
    GLINTFX_API void fill_ellipse(gltfx_ellipse_world ellipse, gltfx_rgba color,
                                  gltfx_draw_layer layer = {}) noexcept;

    // The outline of an ellipse, `stroke.thickness` wide, centred on its
    // curve: half the thickness on each side. There is no alignment for an
    // ellipse (D-W8-281). D-W8-354: four parameters at most.
    //
    // One call is one piece. The thickness is in the unit `stroke.unit`
    // (stroke.hpp): in world unit the outline is the world outline carried by
    // the batch transform (a non-uniform scale makes it thicker on one axis);
    // in pixel unit it is built on the screen, half the thickness away from
    // the screen ellipse across its curve, at every zoom. On the surface, its
    // two edges are within `curve_max_error_pixels` of their true curves,
    // plus the rounding of their corners that fill_ellipse() states, under
    // the two conditions of fill_ellipse(). Its band is the surface grown by
    // one pixel and by the reach of half the thickness on the screen (half
    // the thickness in pixel unit; in world unit, half the thickness times
    // the largest stretch of the batch transform), and the corners lie that
    // reach or less off the curve, so their rounding is at most that of a
    // point twice the reach farther out. Where the curve bends
    // tighter than half the thickness, the inner edge is the true boundary of
    // the points farther than half the thickness from the curve, so it never
    // folds over itself, and a half-transparent outline covers each pixel
    // once. When half the thickness reaches the shorter half axis of the
    // ellipse (measured in the unit of the thickness), there is no hole: the
    // outline fills its outer edge. A radius of zero is not refused: the
    // outline is the one the same thickness gives every other ellipse,
    // continued (a disc of radius half the thickness when both radii are
    // zero, a bar with rounded ends when one is). A thickness of zero is a
    // piece of zero area: drawn, covering no pixel. Refused, counted in the
    // report, never an exception. The first rule that applies names the
    // reason:
    //   1. a NaN in the centre, a radius, the rotation, the thickness or the
    //      colour: not_a_number; then an infinity in any of them: infinite;
    //   2. a radius or a thickness below zero (-0.0 is zero): negative_size;
    //   3. a thickness unit outside its enumeration: unknown_option;
    //   4. a point of the outline that the batch transform turns into a pixel
    //      coordinate larger in magnitude than about 1.7e38, where the vertex
    //      program would overflow: pixel_position_out_of_range.
    // Proved by: ellipse_check_test (the order of the refusals).
    // Proved by: ellipse_outline_test (the inner edge within the true
    // boundary; the ring turning with the outline; no hole once half the
    // thickness reaches the shorter half axis).
    // Proved by: ellipse_pixels_test (the outline of each unit; the shapes of
    // radius zero).
    // Proved by: renderer_2d_impl_test (one call is one piece).
    // Proved by: arc_parameters_test (the ends of every segment of the curve
    // on the surface within their reach of the band, the half thickness
    // included, swept with reaches up to 4096 pixels, in double). The
    // corners of the outline in single precision are not swept: their
    // rounding is the one of the library's narrowing that
    // ellipse_pixels_test pins.
    // Proved by: draw2d_shapes_parity_test (a half-transparent outline of a
    // long ellipse, bent tighter than half its thickness, reads the same
    // value along its band and black in its hole).
    GLINTFX_API void stroke_ellipse(gltfx_ellipse_world ellipse, gltfx_stroke stroke,
                                    gltfx_rgba color, gltfx_draw_layer layer = {}) noexcept;

    // Installs the resolver of this renderer. Returns the one installed before,
    // for whoever wants to put it back. Not [[nodiscard]]: almost everyone
    // installs once and does not use the previous one (the same criterion as
    // gltfx_log_set_sink, core/log/sink.hpp). A null function removes it. Each
    // renderer keeps its own: installing in one never changes another. In this
    // version no draw call asks the resolver, so the library never calls it
    // and nothing can reenter it. From the first paint bridge on, the swap is
    // valid from the next paint call, and a call that reenters the resolver
    // (the resolver asks a paint, or installs another resolver) is a refusal,
    // counted in the frame report.
    // Proved by: draw2d_parity_test (this method on two renderers open at
    // once, each on its own real context, on both systems: the first install
    // in each hands back none, neither gets the other's, emptying each hands
    // back the one installed in it, and emptying again hands back none).
    // Proved by: renderer_2d_impl_test (the interior this method forwards to:
    // the previous one comes back, and two renderers keep their own).
    GLINTFX_API gltfx_image_resolver set_image_resolver(gltfx_image_resolver resolver) noexcept;

    // A SHADOW: a filled quadrilateral that darkens what is already drawn
    // under it. gltfx_project_directional_shadow() and
    // gltfx_project_point_shadow() (core/projected_shadow.hpp) give one.
    // `tint` is the colour of the shadow, mixed over what is under it by
    // src-over. A black tint with alpha a gives dst * (1 - a): darkening. Any
    // other colour mixes towards that colour. `tint` is a REQUIRED parameter
    // with no default colour: the look of a shadow belongs to the consumer.
    //
    // SHADOW SEGMENT. A pixel is darkened by the shadows of a segment at most
    // once, until an opaque piece of that segment is drawn over it. An opaque
    // piece is one whose colour has alpha 1 on that pixel: a half-transparent
    // piece does not release the mark. A segment is the drawing between two
    // barriers, flush() or finish_frame(). Every piece drawn in the segment
    // takes part, shadow or not, so a shadow drawn over an opaque piece darkens
    // that piece. A barrier ends the segment, the same way it ends the layer
    // order: a shadow drawn after a barrier darkens again. begin_batch() does
    // not end a segment. What is on top is the paint order (layer, then
    // submission): a shadow painted before its own piece does not darken it.
    //
    // THE STENCIL BUFFER IS NOT YOURS WHILE A SEGMENT DRAWS A SHADOW. A segment
    // that draws a shadow clears the stencil buffer of the surface before its
    // first shadow, and leaves its marks there: write what you need again
    // after the barrier. A segment that draws none does not touch the buffer,
    // and neither does the clear of begin_frame(). What you left in it never
    // changes what a shadow darkens. The state of the stencil after a barrier
    // is the closed list of flush().
    //
    // THE COST. The first ordinary run after a shadow, and each one after it,
    // costs one more draw call (draw_calls, draw2d/frame_2d_report.hpp), and a
    // segment with a shadow clears the stencil once (shadow_segments). Before
    // the first shadow of a segment an ordinary piece costs nothing more.
    //
    // A shadow is one piece, as draw2d/frame_2d_report.hpp counts pieces.
    // Refused as one piece, counted in the report, never an exception. The
    // first rule that applies names the reason:
    //   1. a NaN in a corner or in the tint: not_a_number; then an infinity in
    //      any of them: infinite;
    //   2. a surface with no stencil bits: stencil_unavailable. Such a surface
    //      would darken a pixel twice and the graphics card would say nothing,
    //      so the shadow is refused instead. open() reads the bits once, from
    //      the surface as it came, whatever was asked for. Both systems ask
    //      for 8 bits and accept no less, so this takes a driver that gives
    //      less than it was asked. When the card answers that reading with an
    //      error, the library trusts what it asked for, and the shadow is
    //      drawn: an error says nothing about the bits. That is sent to the log
    //      sink (core/log), the event `draw2d_stencil_bits_unread` with the GL
    //      error in the field `gl_error`;
    //   3. a corner that the batch transform turns into a pixel coordinate
    //      larger in magnitude than about 1.7e38, where the vertex program
    //      would overflow: pixel_position_out_of_range.
    // A shadow of zero area is drawn and covers no pixel.
    // Proved by: shadow_group_test (the stencil sequence of a batch).
    // Proved by: surface_stencil_test (the reading of the bits, the error
    // included).
    // Proved by: renderer_2d_impl_test (the order of the refusals, and one
    // call is one piece).
    // Proved by: draw2d_shadow_parity_test (the pixels, on both systems).
    GLINTFX_API void fill_shadow(gltfx_quad_world shadow, gltfx_rgba tint,
                                 gltfx_draw_layer layer = {}) noexcept;

    // The silhouette of `texture` as a shadow, through `paint.region`: the
    // texture's alpha is the shape, and `paint.tint` (the colour of the shadow,
    // D-W8-321) and the segment rule are those of fill_shadow(). The colour of
    // the texels is not read. A texel that darkens nothing marks nothing: the
    // mark starts at half a level of alpha, tint and texel multiplied, the same
    // limit as a shadow of one colour. The tint you do not choose is the opaque
    // white of gltfx_texture_paint, and that is a white shadow: choose one.
    // The corners of `shadow` carry the corners of the region in the roles of
    // gltfx_quad_world (core/projected_shadow.hpp), with PROJECTIVE
    // interpolation, as draw_texture_quad(), so the silhouette in the trapezoid
    // of a point light does not bend. The texture comes by reference, the paint
    // as a value. D-W8-354: four parameters at most, with the layer.
    //
    // Refused as ONE piece, counted in the report, for the reasons of
    // draw_texture_quad(), in its order, with stencil_unavailable (fill_shadow())
    // right after the texture's reasons. A shadow whose four corners lie on one
    // line is not refused: it has zero area, the shadow of a piece of height
    // zero or under a sun overhead (core/projected_shadow.hpp), and as in
    // fill_shadow() it is drawn and covers no pixel. Corners that define no
    // mapping any other way are degenerate_quad, as in draw_texture_quad().
    // Proved by: embedded_program_test (the third value of u_textured).
    // Proved by: vertex_stream_test (the value is set for its run, and going
    // from a textured piece to a silhouette of the same texture is not a
    // texture switch).
    // Proved by: renderer_2d_impl_test (the order of the refusals; zero area).
    // Proved by: projective_quad_test (four corners on one line, decided
    // exactly).
    // Proved by: draw2d_shadow_parity_test (the pixels, on both systems: a
    // texel that does not darken and does not mark, the colour of the texel
    // that does not enter, and a trapezoid read as draw_texture_quad() reads
    // it).
    GLINTFX_API void draw_shadow_texture(const gltfx_texture_2d &texture, gltfx_texture_paint paint,
                                         gltfx_quad_world shadow,
                                         gltfx_draw_layer layer = {}) noexcept;

  private:
    explicit gltfx_renderer_2d(renderer_2d_impl *interior) noexcept : impl(interior) {}
    friend struct renderer_2d_internal_access;
    renderer_2d_impl *impl = nullptr;
};

} // namespace glintfx
