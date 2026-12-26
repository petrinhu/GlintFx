// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/renderer_2d_impl.hpp"

#include <new>

#include <glintfx/core/err_code.hpp>

#include "draw2d/piece_refusal.hpp"
#include "draw2d/stroke_line_check.hpp"
#include "draw2d/stroke_rect_check.hpp"
#include "draw2d/surface_stencil.hpp"
#include "draw2d/texture_update.hpp"
#include "draw2d/texture_update_check.hpp"
#include "draw2d/triangle_list_check.hpp"

namespace glintfx {

namespace {

// The room `reserve_pieces = 0` ("let the renderer choose") takes: a thousand pieces is 128 KiB of
// vertices, enough that an ordinary frame never grows storage, small enough to cost nothing to a
// program that draws little.
constexpr std::size_t k_default_reserve_pieces = 1024;

// The token of the step that failed to make the context current is the context's own error (passed
// on).

[[nodiscard]] draw2d::quad_corners_world corners_of(const gltfx_rect_world &rect) noexcept {
    const double left = rect.corner.x;
    const double top = rect.corner.y;
    const double right = rect.corner.x + rect.size.x;
    const double bottom = rect.corner.y + rect.size.y;
    return draw2d::quad_corners_world{gltfx_vec2_world{left, top}, gltfx_vec2_world{right, top},
                                      gltfx_vec2_world{right, bottom},
                                      gltfx_vec2_world{left, bottom}};
}

[[nodiscard]] draw2d::quad_corners_world corners_of(const gltfx_quad_world &quad) noexcept {
    return draw2d::quad_corners_world{quad.top_left, quad.top_right, quad.bottom_right,
                                      quad.bottom_left};
}

} // namespace

renderer_2d_impl::renderer_2d_impl(const renderer_2d_host &host_in,
                                   const render::gl_function_table &gl_in,
                                   const renderer_2d_options &options) noexcept
    : host(host_in), allocator(options.allocator),
      output(gl_in, options.allocator, options.srgb_framebuffer), pieces(options.allocator),
      clips(options.allocator), scratch_allocator(options.allocator),
      shapes(options.allocator, options.curve_max_error_pixels) {
    pieces.attach_clips(&clips); // every piece is stamped from this frame's clip stack
}

gltfx_rslt<renderer_2d_impl *>
renderer_2d_impl::create(const renderer_2d_host &host, const render::gl_function_table &gl,
                         const renderer_2d_options &options) noexcept {
    auto *impl = new (std::nothrow) renderer_2d_impl(host, gl, options);
    if (impl == nullptr) {
        return gltfx_rslt<renderer_2d_impl *>::err(gltfx_err(gltfx_err_code::out_of_memory));
    }
    const std::size_t room =
        options.reserve_pieces == 0 ? k_default_reserve_pieces : options.reserve_pieces;
    const gltfx_rslt<void> built = impl->output.build(room);
    if (built.has_error()) {
        delete impl;
        return gltfx_rslt<renderer_2d_impl *>::err(built.err());
    }
    impl->surface_stencil_present = draw2d::surface_has_stencil(impl->output.table());
    if (!impl->pieces.reserve(room)) {
        impl->output.release();
        delete impl;
        return gltfx_rslt<renderer_2d_impl *>::err(gltfx_err(gltfx_err_code::out_of_memory));
    }
    return gltfx_rslt<renderer_2d_impl *>::ok(impl);
}

void renderer_2d_impl::destroy(renderer_2d_impl *impl) noexcept {
    if (impl == nullptr) {
        return;
    }
    impl->held_textures.release_held(); // D-W8-288: before the renderer goes
    // "Releases the renderer's GPU objects in ITS context": make it current first; if that fails
    // there is nothing more to do about it (never refused), the objects go with the context.
    if (impl->host.make_current(impl->host.context).has_value()) {
        impl->output.release();
    }
    delete impl;
}

draw2d::texture_gl_access renderer_2d_impl::texture_access() noexcept {
    return draw2d::texture_gl_access{host.context,
                                     host.make_current,
                                     &output.table(),
                                     this,
                                     &renderer_2d_impl::hold_texture_release,
                                     this};
}

bool renderer_2d_impl::hold_texture_release(void *renderer, texture_2d_impl *texture) noexcept {
    auto *self = static_cast<renderer_2d_impl *>(renderer);
    if (!self->frame_open) {
        return false;
    }
    self->held_textures.hold(texture);
    return true;
}

gltfx_rslt<void> renderer_2d_impl::update_texture(texture_2d_impl *texture, std::uint32_t x,
                                                  std::uint32_t y,
                                                  const gltfx_image_view &image) noexcept {
    const gltfx_rslt<std::optional<draw2d::texel_rect>> rect =
        draw2d::check_texture_update(draw2d::texture_update_request{texture, this, x, y, image});
    if (rect.has_error()) {
        return gltfx_rslt<void>::err(rect.err());
    }
    if (!rect.value().has_value()) {
        return gltfx_rslt<void>::ok(); // T3: an update with no width or no height writes nothing
    }
    return draw2d::update_texture_object(*texture, *rect.value(), image, allocator);
}

bool renderer_2d_impl::context_current() noexcept {
    const gltfx_rslt<void> current = host.make_current(host.context);
    if (current.has_error()) {
        remember_error(current.err());
        return false;
    }
    return true;
}

void renderer_2d_impl::remember_error(const gltfx_err &error) noexcept {
    // The FIRST error of the frame is the one finish_frame() returns.
    if (!frame_error.has_value()) {
        frame_error = error;
    }
}

void renderer_2d_impl::begin_frame(const gltfx_frame_2d_desc &desc) noexcept {
    held_textures.release_held(); // D-W8-288: the textures of an abandoned frame
    // A frame already open is thrown away, undrawn (frame_tally counts it as abandoned).
    output.clear_batch();
    pieces.clear();
    frame_error.reset();
    // The stack of an abandoned frame is gone; the surface is read again below, when there is one.
    clips.reset_frame(static_cast<std::int32_t>(surface_width),
                      static_cast<std::int32_t>(surface_height));
    tally.begin_frame();
    frame_open = true;
    frame_begun_this_step = true;
    affine = draw2d::pixel_affine{}; // the pixel-direct batch every frame starts with

    // The colour this frame clears to: its own, or else the armed background (APP-RUN 2b, 4c). A
    // clear colour of its own discards the armed one, and so does a frame refused for its context.
    const std::optional<gltfx_rgba> clear =
        desc.clear_color.has_value() ? desc.clear_color : armed_background;
    if (desc.clear_color.has_value()) {
        armed_background.reset();
    }
    gl_ready = context_current();
    if (!gl_ready) {
        armed_background.reset();
        return;
    }
    const auto size = host.surface_size(host.context);
    surface_width = size.first;
    surface_height = size.second;
    clips.reset_frame(static_cast<std::int32_t>(surface_width),
                      static_cast<std::int32_t>(surface_height));
    if (clear.has_value()) {
        output.clear_surface(surface_width, surface_height, *clear);
    }
}

void renderer_2d_impl::begin_background_step() noexcept { frame_begun_this_step = false; }

void renderer_2d_impl::arm_background(gltfx_rgba color) noexcept {
    armed_background = color;
    // Painted now, before on_render, so the back buffer holds the background when the game looks
    // (criterion 4c, CTO decision of 15/12/2026). Not while a frame of the step is open: beginning
    // one would discard it. Not while the context is not current: nothing is painted, and the frame
    // stays as it is today.
    if (frame_open || !context_current()) {
        return;
    }
    begin_frame(
        gltfx_frame_2d_desc{std::optional<gltfx_rgba>{color}}); // clears with its own colour
    const gltfx_rslt<gltfx_frame_2d_report> painted = finish_frame();
    if (painted.has_error()) {
        armed_paint_error = painted.err();
    }
}

gltfx_rslt<void> renderer_2d_impl::settle_background() noexcept {
    const std::optional<gltfx_rgba> background = armed_background;
    armed_background.reset();
    if (armed_paint_error.has_value()) {
        const gltfx_err failure = *armed_paint_error;
        armed_paint_error.reset();
        return gltfx_rslt<void>::err(failure);
    }
    if (!background.has_value() || frame_begun_this_step) {
        return gltfx_rslt<void>::ok();
    }
    // No frame of the step was begun: the background is the frame, drawn and finished here.
    begin_frame(gltfx_frame_2d_desc{background});
    const gltfx_rslt<gltfx_frame_2d_report> finished = finish_frame();
    if (finished.has_error()) {
        return gltfx_rslt<void>::err(finished.err());
    }
    return gltfx_rslt<void>::ok();
}

void renderer_2d_impl::begin_batch() noexcept {
    affine = draw2d::pixel_affine{};
    tally.batch_began();
}

void renderer_2d_impl::begin_batch(const gltfx_transform &world_to_pixel) noexcept {
    affine = draw2d::pixel_affine_from_transform(world_to_pixel);
    tally.batch_began();
}

bool renderer_2d_impl::quad_call_goes_on(const draw2d::quad_corners_world &corners,
                                         gltfx_draw_2d_refusal refusal,
                                         draw2d::quad_corners_pixel &pixel_corners) noexcept {
    if (!frame_open) {
        tally.piece_outside_frame();
        return false;
    }
    if (refusal != gltfx_draw_2d_refusal::none) {
        tally.piece_refused(refusal);
        return false;
    }
    if (!draw2d::quad_in_pixel_range(corners, affine)) {
        tally.piece_refused(gltfx_draw_2d_refusal::pixel_position_out_of_range); // S2b-fix1, I-7
        return false;
    }
    // Turned NOW, by the batch transform in force, in double precision: changing batch later never
    // moves a piece already submitted, and it costs no draw call.
    pixel_corners = draw2d::quad_vertices(corners, affine);
    return true;
}

void renderer_2d_impl::submit(const draw2d::quad_corners_world &corners, gltfx_rgba color,
                              gltfx_draw_layer layer, gltfx_draw_2d_refusal refusal) noexcept {
    draw2d::quad_corners_pixel pixel_corners{};
    if (!quad_call_goes_on(corners, refusal, pixel_corners)) {
        return;
    }
    if (!pieces.add(pixel_corners, color, layer.value)) {
        tally.piece_dropped_out_of_memory();
    }
}

void renderer_2d_impl::fill_rect(const gltfx_rect_world &rect, gltfx_rgba color,
                                 gltfx_draw_layer layer) noexcept {
    submit(corners_of(rect), color, layer, draw2d::refusal_of_rect(rect, color));
}

void renderer_2d_impl::fill_quad(const gltfx_quad_world &corners, gltfx_rgba color,
                                 gltfx_draw_layer layer) noexcept {
    const draw2d::quad_corners_world world = corners_of(corners);
    submit(world, color, layer, draw2d::refusal_of_quad(world, color));
}

void renderer_2d_impl::fill_triangles(std::span<const gltfx_vertex_2d_world> vertices,
                                      gltfx_draw_layer layer) noexcept {
    submit_triangles(vertices, {}, false, layer);
}

void renderer_2d_impl::fill_indexed_triangles(std::span<const gltfx_vertex_2d_world> vertices,
                                              std::span<const std::uint32_t> indices,
                                              gltfx_draw_layer layer) noexcept {
    submit_triangles(vertices, indices, true, layer);
}

void renderer_2d_impl::stroke_line(const gltfx_segment_world &segment,
                                   const gltfx_line_style &style, gltfx_rgba color,
                                   gltfx_draw_layer layer) noexcept {
    if (!shape_call_goes_on(draw2d::refusal_of_stroke_line(segment, style, color))) {
        return; // the whole line, once
    }
    const bool built = shapes.line_area().build(segment, style, color, ellipse_screen_now()) ==
                       draw2d::stroke_pixels_outcome::built;
    keep_shape_triangles(
        built, draw2d::shape_triangles{shapes.line_area().vertices(), shapes.line_area().indices()},
        layer);
}

void renderer_2d_impl::stroke_rect(const gltfx_rect_world &rect,
                                   const gltfx_rect_outline_style &style, gltfx_rgba color,
                                   gltfx_draw_layer layer) noexcept {
    if (!shape_call_goes_on(draw2d::refusal_of_stroke_rect(rect, style, color))) {
        return; // the whole outline, once
    }
    const bool built = shapes.outline_area().build(rect, style, color, affine) ==
                       draw2d::stroke_rect_pixels_outcome::built;
    keep_shape_triangles(
        built,
        draw2d::shape_triangles{shapes.outline_area().vertices(), shapes.outline_area().indices()},
        layer);
}

bool renderer_2d_impl::shape_call_goes_on(gltfx_draw_2d_refusal refusal) noexcept {
    if (!frame_open) {
        tally.piece_outside_frame();
        return false;
    }
    if (refusal != gltfx_draw_2d_refusal::none) {
        tally.piece_refused(refusal);
        return false;
    }
    return true;
}

void renderer_2d_impl::keep_shape_triangles(bool built, const draw2d::shape_triangles &shape,
                                            gltfx_draw_layer layer) noexcept {
    if (!built) {
        tally.piece_refused(gltfx_draw_2d_refusal::pixel_position_out_of_range); // the outline
        return;
    }
    if (!pieces.add_triangles(shape.vertices, shape.indices, layer.value)) {
        tally.piece_dropped_out_of_memory();
    }
}

void renderer_2d_impl::submit_triangles(std::span<const gltfx_vertex_2d_world> vertices,
                                        std::span<const std::uint32_t> indices, bool indexed,
                                        gltfx_draw_layer layer) noexcept {
    const draw2d::triangle_call_counts counts{vertices.size(),
                                              indexed ? indices.size() : std::size_t{0}, indexed};
    if (draw2d::is_empty_triangle_call(counts)) {
        return; // nothing to draw, and not a piece: it is counted nowhere (D-W8-287)
    }
    if (!frame_open) {
        tally.piece_outside_frame();
        return;
    }
    const gltfx_draw_2d_refusal refusal =
        draw2d::refusal_of_triangle_call(vertices, indices, indexed);
    if (refusal != gltfx_draw_2d_refusal::none) {
        tally.piece_refused(refusal); // the whole call, once
        return;
    }
    keep_triangle_call(vertices, indexed ? indices : std::span<const std::uint32_t>{}, layer);
}

void renderer_2d_impl::keep_triangle_call(std::span<const gltfx_vertex_2d_world> vertices,
                                          std::span<const std::uint32_t> indices,
                                          gltfx_draw_layer layer) noexcept {
    // Turned NOW, by the batch transform in force, like a quad (submit()).
    switch (shapes.triangle_call_area().convert(vertices, affine)) {
    case draw2d::triangle_pixels_outcome::pixel_position_out_of_range:
        tally.piece_refused(gltfx_draw_2d_refusal::pixel_position_out_of_range); // S2b-fix1, I-7
        return;
    case draw2d::triangle_pixels_outcome::out_of_memory:
        tally.piece_dropped_out_of_memory();
        return;
    case draw2d::triangle_pixels_outcome::converted:
        break;
    }
    if (!pieces.add_triangles(shapes.triangle_call_area().converted(), indices, layer.value)) {
        tally.piece_dropped_out_of_memory();
    }
}

// The phases of a flush, each with a name of its own (D-B7-1, Extract Function): send_pending()
// below only sequences them.

void renderer_2d_impl::drop_pending_without_context() noexcept {
    for (std::size_t i = 0; i < pieces.size(); ++i) {
        tally.piece_dropped_graphics_failure();
    }
    output.clear_batch();
    pieces.clear();
    clips.begin_segment(); // the table of this segment is void once its pieces are gone
}

bool renderer_2d_impl::upload_and_draw_batch() noexcept {
    const gltfx_rslt<draw2d::segment_draw> drawn =
        output.upload_and_draw({clips, surface_width, surface_height});
    if (drawn.has_error()) {
        remember_error(drawn.err());
        return false;
    }
    const draw2d::batch_draw_counts &counts = drawn.value().counts;
    tally.draw_calls_issued(counts.calls);
    tally.texture_switched(counts.texture_switches);
    tally.shadow_segments_closed(counts.shadow_segments);
    // The segment was drawn: a clip send that failed is said, and no piece counts as lost by it.
    if (drawn.value().clip_sent.has_error()) {
        remember_error(drawn.value().clip_sent.err());
    }
    return true;
}

void renderer_2d_impl::settle_piece_counts(std::size_t added, bool drawn) noexcept {
    for (std::size_t i = 0; i < added; ++i) {
        if (drawn) {
            tally.piece_drawn();
        } else {
            tally.piece_dropped_graphics_failure();
        }
    }
}

void renderer_2d_impl::send_pending(bool explicit_barrier) noexcept {
    if (explicit_barrier) {
        tally.flushed();
    }
    if (!gl_ready) {
        drop_pending_without_context();
        return;
    }
    const std::size_t added =
        output.add_pieces_in_paint_order(pieces, tally, {clips, surface_width, surface_height});
    const bool drawn = added > 0 && upload_and_draw_batch();
    settle_piece_counts(added, drawn);
    // The closed list of what is left, after every flush and at the end of the frame, even an empty
    // one.
    output.leave_state(surface_width, surface_height);
    output.clear_batch();
    pieces.clear();
    clips.begin_segment(); // after the draw, which read the table: the next segment starts afresh
}

void renderer_2d_impl::flush() noexcept {
    if (!frame_open) {
        return;
    }
    gl_ready = context_current() && gl_ready;
    send_pending(true);
}

gltfx_rslt<gltfx_frame_2d_report> renderer_2d_impl::finish_frame() noexcept {
    if (!frame_open) {
        return gltfx_rslt<gltfx_frame_2d_report>::err(
            gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("frame"));
    }
    gl_ready = context_current() && gl_ready;
    send_pending(false);
    held_textures.release_held(); // D-W8-288: after the last draw of the frame
    // R2D-CLIP-RECT C3b: the clip calls of this frame, read after its last draw, before the report
    // closes.
    tally.clip_frame_closed(clips.refusals_in_frame(), clips.first_refusal());
    const draw2d::finish_status status = tally.finish();
    frame_open = false;
    const gltfx_frame_2d_report report = tally.last_report();
    // Precedence: the context's or the card's own error first, then the pieces dropped for lack of
    // memory.
    if (frame_error.has_value()) {
        return gltfx_rslt<gltfx_frame_2d_report>::err(*frame_error);
    }
    if (status == draw2d::finish_status::out_of_memory) {
        return gltfx_rslt<gltfx_frame_2d_report>::err(gltfx_err(gltfx_err_code::out_of_memory));
    }
    return gltfx_rslt<gltfx_frame_2d_report>::ok(report);
}

gltfx_frame_2d_report renderer_2d_impl::last_frame_report() const noexcept {
    return tally.last_report();
}

} // namespace glintfx
