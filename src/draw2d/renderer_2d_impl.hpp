// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>

#include <glintfx/core/ellipse.hpp>
#include <glintfx/core/err.hpp>
#include <glintfx/core/image_view.hpp>
#include <glintfx/core/polygon.hpp>
#include <glintfx/core/quad.hpp>
#include <glintfx/core/rect.hpp>
#include <glintfx/core/segment.hpp>
#include <glintfx/core/transform.hpp>
#include <glintfx/draw2d/draw_layer.hpp>
#include <glintfx/draw2d/fill_rule.hpp>
#include <glintfx/draw2d/frame_2d_desc.hpp>
#include <glintfx/draw2d/frame_2d_report.hpp>
#include <glintfx/draw2d/nine_patch.hpp>
#include <glintfx/draw2d/stroke.hpp>
#include <glintfx/draw2d/texture_region.hpp>
#include <glintfx/draw2d/vertex_2d.hpp>

#include "draw2d/clip_shape.hpp"
#include "draw2d/frame_report_tally.hpp"
#include "draw2d/gl_frame_output.hpp"
#include "draw2d/image_resolution.hpp"
#include "draw2d/piece_list.hpp"
#include "draw2d/pod_buffer.hpp"
#include "draw2d/quad_vertices.hpp"
#include "draw2d/shape_pixel_storage.hpp"
#include "draw2d/texture_2d_impl.hpp"
#include "draw2d/texture_release_queue.hpp"
#include "gl_functions.hpp"

// draw2d/renderer_2d_impl.hpp - R2D-BATCH, fatia B4 (docs/auditoria-api-draw2d.md B0): the interior
// of the public handle gltfx_renderer_2d (renderer_2d.hpp declares it, opaque) - the frame machine
// that turns fill_rect()/fill_quad() into pieces, holds them until a flush, puts them in paint
// order, and sends them to the graphics card through the atoms of B2 and B3 (piece_list,
// triangle_batch, vertex_stream, gl_state_contract, embedded_program, frame_tally).
//
// It asks of its context only what renderer_2d_host says (make it current, how big is the surface),
// and it takes the GL functions as an already loaded table, so all of it - the whole frame machine
// - runs on all five systems against a fake host and a fake table (tests/renderer_2d_impl_test.cpp)
// with no window and no GL. The public facade (renderer_2d_facade.cpp) is the thin piece that
// builds the real host from a gltfx_gl_context.
//
// Nothing here includes a header of src/platform/ or of the operating system (GODS_LAWS.md GL-19).
namespace glintfx {

namespace draw2d {
// What one textured call submits (T4b-B1): grouped so submit_textured() stays within four
// parameters. `projective` is false for draw_texture() (q = 1 at every corner). `stencil` is the
// role of a silhouette (H3b-3). `texture` and `paint` are read only during the call.
struct textured_submission {
    const texture_2d_impl *texture = nullptr;
    const gltfx_texture_paint *paint = nullptr;
    gltfx_quad_world corners{};
    bool projective = false;
    stencil_role stencil = stencil_role::ordinary;
};

// What one textured triangle call submits (T5): the texture, the vertices and the indices (read
// only during the call), and whether the call is indexed. Grouped so submit_textured_triangles()
// stays within four parameters.
struct textured_triangle_call {
    const texture_2d_impl *texture = nullptr;
    std::span<const gltfx_textured_vertex_2d> vertices;
    std::span<const std::uint32_t> indices;
    bool indexed = false;
};

// What one draw_atlas_image() call submits (T6-B2), the atlas already read by the facade
// (renderer_2d_facade_atlas.cpp), so the frame machine never knows an atlas: the texture of the
// atlas (null for a moved-from atlas), the paint with the region of the image, and the reason the
// receipt gave (none when it is current; then the region is the image's).
struct atlas_image_call {
    const texture_2d_impl *texture = nullptr;
    gltfx_texture_paint paint{};
    gltfx_draw_2d_refusal receipt = gltfx_draw_2d_refusal::none;
};

// What one draw_atlas_quad() call submits (A2): the same three things as atlas_image_call, read
// the same way by the facade (renderer_2d_facade_atlas.cpp). The corners travel apart, as they do
// for draw_texture_quad(), so the call stays within four parameters.
struct atlas_quad_call {
    const texture_2d_impl *texture = nullptr;
    gltfx_texture_paint paint{};
    gltfx_draw_2d_refusal receipt = gltfx_draw_2d_refusal::none;
};

// What the frame path of one call receives once its owner is read: the texture, the paint, and the
// reason the owner gave (none when it is open). The entry that reads the owner passes it on, so the
// frame body never reads one itself (N7a; the atlas entry of N7b passes the reason of its receipt).
struct frame_owner_call {
    const texture_2d_impl *texture = nullptr;
    gltfx_nine_patch_paint paint{};
    gltfx_draw_2d_refusal owner = gltfx_draw_2d_refusal::none;
};

// What one draw_atlas_nine_patch() call submits (N7b): the atlas already read by the facade, in the
// shape of atlas_image_call: the texture of the atlas (null for a moved-from atlas), the nine-patch
// paint with the region of the image, and the reason the receipt gave (none when it is current).
struct atlas_nine_patch_call {
    const texture_2d_impl *texture = nullptr;
    gltfx_nine_patch_paint paint{};
    gltfx_draw_2d_refusal receipt = gltfx_draw_2d_refusal::none;
};

// What one fill_atlas_triangles() or fill_indexed_atlas_triangles() call submits (A3): the atlas
// texture, the receipt the facade read at the call (none when it is current), the image's cell in
// texels of the atlas (its top-left corner is added to each texel coordinate, its size is the
// image's), and the vertices and indices, read only during the call.
struct atlas_triangles_call {
    const texture_2d_impl *texture = nullptr;
    gltfx_draw_2d_refusal receipt = gltfx_draw_2d_refusal::none;
    gltfx_rect_texel source{};
    std::span<const gltfx_textured_vertex_2d> vertices;
    std::span<const std::uint32_t> indices;
    bool indexed = false;
};
} // namespace draw2d

// What the renderer asks of its context (D-API-07: it makes ITS OWN context current before it
// touches GL).
struct renderer_2d_host {
    void *context = nullptr;
    gltfx_rslt<void> (*make_current)(void *context) noexcept = nullptr;
    // The size of the surface in physical pixels {width, height}, read at begin_frame(). It only
    // reads the context, so it takes a pointer to const.
    std::pair<std::uint32_t, std::uint32_t> (*surface_size)(const void *context) noexcept = nullptr;
};

// What create() is told besides the host and the GL functions (D-B7-1, Introduce Parameter Object):
// the surface encoding the context was opened with, how many pieces to make room for (0 lets the
// renderer choose), the allocator of the piece and batch storage (a test arms its own), and the
// largest distance of a drawn curve from the true one on the screen (open() checked it: finite and
// above zero; S5-C1, D-W8-566).
struct renderer_2d_options {
    bool srgb_framebuffer = false;
    std::size_t reserve_pieces = 0;
    draw2d::batch_allocator allocator = draw2d::default_batch_allocator();
    double curve_max_error_pixels = 0.25;
};

struct renderer_2d_impl {
    // The context is current (the caller made it so) and `gl` is loaded. Builds the program and the
    // vertex stream and reserves `reserve_pieces` pieces (0 lets the renderer choose). Refusals as
    // the header of renderer_2d.hpp lists them for open(); a failed create leaves no GL object
    // alive.
    [[nodiscard]] static gltfx_rslt<renderer_2d_impl *>
    create(const renderer_2d_host &host, const render::gl_function_table &gl,
           const renderer_2d_options &options) noexcept;

    // Makes the context current, deletes the GL objects, deletes `impl` (null is harmless). Never
    // refused.
    static void destroy(renderer_2d_impl *impl) noexcept;

    void begin_frame(const gltfx_frame_2d_desc &desc) noexcept;
    // APP-RUN 2b, criterion 4c (renderer_2d_background.hpp): the background of one step of the
    // application. The step starts with begin_background_step(); arm_background() sets the colour
    // that the next begin_frame() with no clear colour paints; settle_background() paints it on a
    // frame of its own when the step began none, and disarms.
    void begin_background_step() noexcept;
    void arm_background(gltfx_rgba color) noexcept;
    [[nodiscard]] gltfx_rslt<void> settle_background() noexcept;
    void begin_batch() noexcept;
    void begin_batch(const gltfx_transform &world_to_pixel) noexcept;
    void fill_rect(const gltfx_rect_world &rect, gltfx_rgba color, gltfx_draw_layer layer) noexcept;
    void fill_quad(const gltfx_quad_world &corners, gltfx_rgba color,
                   gltfx_draw_layer layer) noexcept;
    // A shadow (R2D-SPRITE-SHADE H3b, renderer_2d_impl_shadows.cpp): a filled quadrilateral of one
    // color, `tint`, refused for its corners and tint as fill_quad() is, then for a surface with no
    // stencil bits (piece_refusal.hpp), and kept as one piece with the stencil role shadow
    // (shadow_group.hpp), so its run marks what it darkens.
    void fill_shadow(const gltfx_quad_world &shadow, gltfx_rgba tint,
                     gltfx_draw_layer layer) noexcept;
    // A silhouette (H3b-3): the alpha of the region of `paint` is the shape of a shadow. Refused
    // for what draw_texture_quad() is, the surface after the texture's reasons; on one line, it is
    // the fill_shadow() of zero area: drawn, covering no pixel.
    void draw_shadow_texture(const texture_2d_impl *texture, const gltfx_texture_paint &paint,
                             const gltfx_quad_world &shadow, gltfx_draw_layer layer) noexcept;
    // The triangle methods (S2b): an empty call is nothing; the rest is checked, and refused whole
    // or kept as one piece (triangle_list_check.hpp).
    // R2D-FILL-POLYGON P8: one call of a filled polygon (renderer_2d_impl_polygon.cpp).
    void fill_polygon(gltfx_polygon_world polygon, gltfx_fill_rule rule, gltfx_rgba color,
                      gltfx_draw_layer layer) noexcept;
    void fill_triangles(std::span<const gltfx_vertex_2d_world> vertices,
                        gltfx_draw_layer layer) noexcept;
    void fill_indexed_triangles(std::span<const gltfx_vertex_2d_world> vertices,
                                std::span<const std::uint32_t> indices,
                                gltfx_draw_layer layer) noexcept;
    // A straight line (S3): checked (stroke_line_check.hpp), turned into pixel triangles on the
    // screen of this frame (stroke_line_pixels.hpp; the rounded cap reads the surface and the curve
    // distance since S5-C2) and kept as one piece; refused whole and counted once otherwise.
    void stroke_line(const gltfx_segment_world &segment, const gltfx_line_style &style,
                     gltfx_rgba color, gltfx_draw_layer layer) noexcept;
    // A rectangle outline (S4): checked (stroke_rect_check.hpp), turned into pixel triangles by
    // the batch transform in force (stroke_rect_pixels.hpp) and kept as one piece; refused whole
    // and counted once otherwise.
    void stroke_rect(const gltfx_rect_world &rect, const gltfx_rect_outline_style &style,
                     gltfx_rgba color, gltfx_draw_layer layer) noexcept;
    // The ellipse methods (S5-C1, renderer_2d_impl_ellipses.cpp): checked (ellipse_check.hpp),
    // turned into pixel triangles by the batch transform in force, on the surface of the frame,
    // with the curve distance given to create() (ellipse_pixels.hpp), and kept as one piece;
    // refused whole and counted once otherwise.
    void fill_ellipse(const gltfx_ellipse_world &ellipse, gltfx_rgba color,
                      gltfx_draw_layer layer) noexcept;
    void stroke_ellipse(const gltfx_ellipse_world &ellipse, const gltfx_stroke &stroke,
                        gltfx_rgba color, gltfx_draw_layer layer) noexcept;
    // The textured methods (T4b-B1, renderer_2d_impl_textures.cpp): checked in the order of
    // texture_region_check.hpp, the texture last of the values (not open, another renderer's, a
    // source outside it), then the shape (degenerate_quad, the quadrilateral only), then the pixel
    // range; refused whole and counted once, or kept as one textured quad. The rectangle reads the
    // texture affinely (q = 1); the quadrilateral projectively (projective_quad.hpp).
    // The frame path (N5b-1, renderer_2d_impl_nine_patch.cpp): the checks, then emit_frame_piece().
    void draw_nine_patch(const texture_2d_impl *texture, const gltfx_nine_patch_paint &paint,
                         const gltfx_rect_world &rect, gltfx_draw_layer layer) noexcept;
    // The frame of an atlas image (N7b): the owner and the receipt, read by
    // refusal_of_atlas_reading(), then the same frame checks and emission as draw_nine_patch().
    void draw_atlas_nine_patch(const draw2d::atlas_nine_patch_call &call,
                               const gltfx_rect_world &rect, gltfx_draw_layer layer) noexcept;
    // The frame past its owner check: the checks of the call, then emit_frame_piece().
    void draw_frame_checked(const draw2d::frame_owner_call &call, const gltfx_rect_world &rect,
                            gltfx_draw_layer layer) noexcept;
    // The frame past its checks: the cut into tiles, and one frame piece in the list.
    void emit_frame_piece(const texture_2d_impl *texture, const gltfx_nine_patch_paint &paint,
                          const gltfx_rect_world &rect, gltfx_draw_layer layer) noexcept;
    // The pixel range of the rectangle, as the reason that refuses it (none when it is in range).
    [[nodiscard]] gltfx_draw_2d_refusal
    pixel_refusal_of(const gltfx_rect_world &rect) const noexcept;
    // Counts and ends a frame piece with nothing to send (no tile, or a null texture); true if it
    // did.
    [[nodiscard]] bool end_piece_early(const texture_2d_impl *texture,
                                       std::uint64_t tiles) noexcept;
    // Reserves the scratch for the tiles of one frame; true when it can take them.
    [[nodiscard]] bool
    reserve_frame_scratch(std::uint64_t tiles,
                          draw2d::pod_buffer<draw2d::frame_quad> &scratch) noexcept;
    // The tiles written from quads, kept as one frame piece in the list
    // (renderer_2d_impl_nine_patch.cpp).
    void add_frame_piece_to_list(const texture_2d_impl *texture, draw2d::frame_quad *quads,
                                 std::size_t count, gltfx_draw_layer layer) noexcept;
    void draw_texture(const texture_2d_impl *texture, const gltfx_texture_paint &paint,
                      const gltfx_rect_world &rect, gltfx_draw_layer layer) noexcept;
    void draw_texture_quad(const texture_2d_impl *texture, const gltfx_texture_paint &paint,
                           const gltfx_quad_world &corners, gltfx_draw_layer layer) noexcept;
    // The image of an atlas receipt (T6-B2): the checks of draw_texture(), with the reason of the
    // receipt between the texture's and the pixel range, and then kept as draw_texture() keeps it.
    void draw_atlas_image(const draw2d::atlas_image_call &call, const gltfx_rect_world &rect,
                          gltfx_draw_layer layer) noexcept;
    // The quadrilateral of an atlas receipt (A2): the values of draw_texture_quad(), then the owner
    // and the receipt (the same atom as draw_atlas_image()), then submit_textured(), which asks the
    // degenerate quad and the pixel range in that order.
    void draw_atlas_quad(const draw2d::atlas_quad_call &call, const gltfx_quad_world &corners,
                         gltfx_draw_layer layer) noexcept;
    // The atlas triangles (A3, renderer_2d_impl_textures.cpp): an empty call checks its receipt
    // only; any other is checked, moved into the cell and kept as a textured triangle piece.
    void draw_atlas_triangles(const draw2d::atlas_triangles_call &call,
                              gltfx_draw_layer layer) noexcept;
    // The textured triangles (T5, renderer_2d_impl_textures.cpp): an empty call is nothing; the
    // rest is checked in the order of triangle_list_check.hpp (the counts, the indices, the values
    // with the texel coordinates), then the texture (not open, another renderer's, a texel
    // coordinate outside it), then the pixel range; refused whole and counted once, or kept as one
    // textured triangle piece, which reads the texture affinely (q = 1).
    void fill_textured_triangles(const texture_2d_impl *texture,
                                 std::span<const gltfx_textured_vertex_2d> vertices,
                                 gltfx_draw_layer layer) noexcept;
    void fill_indexed_textured_triangles(const texture_2d_impl *texture,
                                         std::span<const gltfx_textured_vertex_2d> vertices,
                                         std::span<const std::uint32_t> indices,
                                         gltfx_draw_layer layer) noexcept;
    void flush() noexcept;
    [[nodiscard]] gltfx_rslt<gltfx_frame_2d_report> finish_frame() noexcept;
    [[nodiscard]] gltfx_frame_2d_report last_frame_report() const noexcept;

    // The clip stack of the open frame (R2D-CLIP-RECT C3a, internal until C3b wires the public
    // names): a push or a pop with no frame open does not touch the stack.
    void push_clip(const gltfx_rect_screen &rect) noexcept;
    // R2D-CLIP-SHAPE F4-1: a turned or rounded clip, internal until F4 wires the public name. The
    // shape is fitted and bounded here; a refused value pushes the empty clip, as push_clip does.
    void push_clip_shape(const draw2d::clip_shape &shape) noexcept;
    void pop_clip() noexcept;

    // What a texture of this renderer needs of it (texture_2d_impl.hpp): the context and the GL
    // table, read by the atoms that make GL objects in its context (texture_upload.hpp), this
    // renderer as the owner, and the door of its release queue (T3, D-W8-288).
    [[nodiscard]] draw2d::texture_gl_access texture_access() noexcept;
    // Overwrites a rectangle of `texture` with `image` (texture_update_check.hpp checks it, then
    // texture_update.hpp writes it; T3). It sends nothing: a texture is read when the batch is
    // sent.
    [[nodiscard]] gltfx_rslt<void> update_texture(texture_2d_impl *texture, std::uint32_t x,
                                                  std::uint32_t y,
                                                  const gltfx_image_view &image) noexcept;

    // Installs the image resolver of this renderer and returns the one installed before
    // (image_resolution.hpp; R2b). In this version no draw call asks it (D-W8-328).
    gltfx_image_resolver set_image_resolver(gltfx_image_resolver resolver) noexcept;

    renderer_2d_impl(const renderer_2d_impl &) = delete;
    renderer_2d_impl &operator=(const renderer_2d_impl &) = delete;

  private:
    renderer_2d_impl(const renderer_2d_host &host_in, const render::gl_function_table &gl_in,
                     const renderer_2d_options &options) noexcept;
    // Only destroy() deletes the interior: it makes the context current and deletes the GL objects
    // first. Private, as since B4 (renderer_2d_impl_test asserts it).
    ~renderer_2d_impl() = default;

    void submit(const draw2d::quad_corners_world &corners, gltfx_rgba color, gltfx_draw_layer layer,
                gltfx_draw_2d_refusal refusal) noexcept;
    // The head of every quad call (fill_rect, fill_quad, fill_shadow; H3b, the third, rule of 3):
    // with no frame open the call is counted outside the frame; with a reason, or with a corner the
    // batch transform takes out of the pixel range, it is refused and counted once. True only when
    // the quad goes on to be kept, with `pixel_corners` turned NOW by the batch transform in force.
    [[nodiscard]] bool quad_call_goes_on(const draw2d::quad_corners_world &corners,
                                         gltfx_draw_2d_refusal refusal,
                                         draw2d::quad_corners_pixel &pixel_corners) noexcept;
    // The head of every shape call (line, rectangle outline, ellipse; S5-C1, the third shape, rule
    // of 3): with no frame open the call is counted outside the frame; with a reason, it is refused
    // whole and counted once. True only when the call goes on to be built.
    [[nodiscard]] bool shape_call_goes_on(gltfx_draw_2d_refusal refusal) noexcept;
    // The tail of every shape call: a build that did not answer `built` is refused as
    // pixel_position_out_of_range; a built one is kept as one piece in its layer, or counted as
    // dropped when the piece list has no memory for it.
    void keep_shape_triangles(bool built, const draw2d::shape_triangles &shape,
                              gltfx_draw_layer layer) noexcept;
    // The screen an ellipse, or the rounded cap of a line (a half ellipse, S5-C2), is built on: the
    // batch transform in force, the surface of the frame and the curve distance given to create().
    [[nodiscard]] draw2d::ellipse_screen ellipse_screen_now() const noexcept;
    // Why a textured quadrilateral is refused, the values and then the texture's reasons (`none`
    // when it is not): draw_texture_quad() and draw_shadow_texture().
    [[nodiscard]] gltfx_draw_2d_refusal
    refusal_of_textured_quad(const texture_2d_impl *texture, const gltfx_texture_paint &paint,
                             const gltfx_quad_world &corners) const noexcept;
    // The one path of both textured methods: `refusal` is the first reason of the values and the
    // texture (none when they pass); the shape and the pixel range are asked here.
    void submit_textured(const draw2d::textured_submission &submission,
                         gltfx_draw_2d_refusal refusal, gltfx_draw_layer layer) noexcept;
    // The one path of both textured triangle methods (T5): an empty call is nothing; the rest is
    // checked, refused whole and counted once, or kept as one piece in the paint order.
    void submit_textured_triangles(const draw2d::textured_triangle_call &call,
                                   gltfx_draw_layer layer) noexcept;
    // One accepted textured triangle call kept as one piece (T5): its pixel vertices and their
    // reads (triangle_pixel_vertices) go into the piece list with the texture's GL name.
    void keep_textured_triangle_call(const draw2d::textured_triangle_call &call,
                                     gltfx_draw_layer layer) noexcept;
    // The atlas triangles kept as one textured triangle piece, moved into the cell by the
    // conversion (the origin is added there, not in a copy: triangle_pixel_vertices.hpp).
    void keep_atlas_triangle_call(const draw2d::atlas_triangles_call &call,
                                  gltfx_draw_layer layer) noexcept;
    // The one path of both triangle methods: an empty call is nothing; the rest is checked, refused
    // whole and counted once, or kept as one piece in the paint order (S2b).
    void submit_triangles(std::span<const gltfx_vertex_2d_world> vertices,
                          std::span<const std::uint32_t> indices, bool indexed,
                          gltfx_draw_layer layer) noexcept;
    // One accepted triangle call kept as one piece: its pixel vertices (triangle_pixel_vertices)
    // go into the piece list; what could not be kept is counted (S2b-fix1, I-8).
    void keep_polygon_triangles(const draw2d::pod_buffer<gltfx_vec2_world> &polygon_triangles,
                                gltfx_rgba color, gltfx_draw_layer layer) noexcept;
    void keep_triangle_call(std::span<const gltfx_vertex_2d_world> vertices,
                            std::span<const std::uint32_t> indices,
                            gltfx_draw_layer layer) noexcept;
    // Sends the pending pieces to the card, in paint order, and leaves GL as the closed list says.
    // `explicit_barrier` is true for flush(), false for the implicit one of finish_frame().
    void send_pending(bool explicit_barrier) noexcept;
    // The phases send_pending() sequences (D-B7-1): the pieces of a frame with no current context
    // are dropped and counted; the rest go into the batch in paint order (gl_frame_output), are
    // uploaded and drawn (the first error of the frame is kept), and every piece that entered is
    // counted as drawn or as dropped by the graphics side.
    void drop_pending_without_context() noexcept;
    [[nodiscard]] bool upload_and_draw_batch() noexcept;
    void settle_piece_counts(std::size_t added, bool drawn) noexcept;
    void remember_error(const gltfx_err &error) noexcept;
    [[nodiscard]] bool context_current() noexcept;
    // The door of the release queue (texture_gl_access::hold): takes the record of a texture of
    // this renderer while a frame is open (T3, D-W8-288); false otherwise.
    static bool hold_texture_release(void *renderer, texture_2d_impl *texture) noexcept;

    renderer_2d_host host;
    // What the frame writes to the card: the one GL table, the program, the stream and the batch
    // (gl_frame_output.hpp, GL-31).
    // The allocator of the options: the polygon path takes its blocks from here, never from the
    // default (R2D-FILL-POLYGON P8, Emenda 21).
    draw2d::batch_allocator allocator;
    draw2d::gl_frame_output output;
    draw2d::piece_list pieces;
    // The clip stack of the frame and the clip table of the segment (R2D-CLIP-RECT C3a). The pieces
    // stamp their index from it, and the output scissors each run with it.
    draw2d::clip_stack clips;
    draw2d::frame_tally tally;
    draw2d::pixel_affine affine;
    // The allocator of the frame's scratch (N5b-1): the same one as the piece storage, copied here
    // because piece_list keeps its own copy private.
    draw2d::batch_allocator scratch_allocator = draw2d::default_batch_allocator();
    std::uint32_t surface_width = 0;
    std::uint32_t surface_height = 0;
    // What surface_has_stencil() answered in create() (D-W8-1328): read once, the surface of a
    // context does not change.
    bool surface_stencil_present = true;
    bool frame_open = false;
    bool gl_ready = false; // the context was made current for this frame
    // APP-RUN 2b: the background armed for the step (arm_background), and whether begin_frame ran
    // since begin_background_step(). Neither allocates.
    std::optional<gltfx_rgba> armed_background;
    // The failure of the frame that painted the armed colour at arm time: settle_background()
    // returns it.
    std::optional<gltfx_err> armed_paint_error;
    bool frame_begun_this_step = false;
    std::optional<gltfx_err> frame_error;
    // The textures destroyed while a frame is open, released when it ends (T3, D-W8-288).
    draw2d::texture_release_queue held_textures;
    // The pixel areas the shapes build in (shape_pixel_storage.hpp): the triangle call, the line,
    // the rectangle outline and the ellipse, with the curve distance given to create().
    draw2d::shape_pixel_storage shapes;
    // The image resolver the consumer installed (R2b): kept here, asked by nobody in this version.
    draw2d::installed_image_resolver image_resolver;
};

} // namespace glintfx
