// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/gl_frame_output.hpp"

#include <glintfx/core/err_code.hpp>

#include "draw2d/clip_chain_binding.hpp"
#include "draw2d/clip_chain_upload.hpp"
#include "draw2d/gl_state_contract.hpp"
#include "draw2d/srgb_encoding.hpp"

// draw2d/gl_frame_output.cpp - the GL side of the frame machine (see gl_frame_output.hpp). The
// bodies are the ones renderer_2d_impl.cpp held, moved here as they were: the order of the GL calls
// and of the cleanups is the one the tests of renderer_2d_impl_test have seen.
namespace glintfx::draw2d {

namespace {

using render::GLenum;

constexpr GLenum k_gl_color_buffer_bit = 0x00004000;

} // namespace

gl_frame_output::gl_frame_output(const render::gl_function_table &gl_in, batch_allocator allocator,
                                 bool srgb_framebuffer_in) noexcept
    : gl(gl_in), batch(allocator), chains(allocator, 0, 0.0, 0.0),
      srgb_framebuffer(srgb_framebuffer_in) {}

gltfx_rslt<void> gl_frame_output::build(std::size_t room) noexcept {
    auto made_program = create_embedded_program(gl);
    if (made_program.has_error()) {
        return gltfx_rslt<void>::err(made_program.err());
    }
    program = made_program.value();
    auto made_stream = create_vertex_stream(gl);
    if (made_stream.has_error()) {
        destroy_embedded_program(gl, program);
        return gltfx_rslt<void>::err(made_stream.err());
    }
    stream = made_stream.value();
    // The frame program and the frame array (N5a): a refusal of either leaves no object alive.
    auto made_frame_program = create_frame_program(gl);
    if (made_frame_program.has_error()) {
        destroy_vertex_stream(gl, stream);
        destroy_embedded_program(gl, program);
        return gltfx_rslt<void>::err(made_frame_program.err());
    }
    frame_program = made_frame_program.value();
    const gltfx_rslt<void> made_frame_array = create_frame_array(gl, stream);
    if (made_frame_array.has_error()) {
        destroy_embedded_program(gl, frame_program);
        destroy_vertex_stream(gl, stream);
        destroy_embedded_program(gl, program);
        return gltfx_rslt<void>::err(made_frame_array.err());
    }
    if (!batch.reserve(room)) {
        destroy_embedded_program(gl, frame_program);
        destroy_vertex_stream(gl, stream);
        destroy_embedded_program(gl, program);
        return gltfx_rslt<void>::err(gltfx_err(gltfx_err_code::out_of_memory));
    }
    // The clip variants (R2D-CLIP-SHAPE F3): the first one makes the renderer's clip_block buffer,
    // the second one binds the same block and makes nothing. A refusal of either leaves no object.
    auto made_clip = create_clip_program(gl);
    if (made_clip.has_error()) {
        destroy_embedded_program(gl, frame_program);
        destroy_vertex_stream(gl, stream);
        destroy_embedded_program(gl, program);
        return gltfx_rslt<void>::err(made_clip.err());
    }
    clip_program = made_clip.value();
    auto made_clip_frame = create_clip_frame_program(gl, clip_program.clip_block);
    if (made_clip_frame.has_error()) {
        destroy_embedded_program(gl, clip_program);
        destroy_embedded_program(gl, frame_program);
        destroy_vertex_stream(gl, stream);
        destroy_embedded_program(gl, program);
        return gltfx_rslt<void>::err(made_clip_frame.err());
    }
    clip_frame_program = made_clip_frame.value();
    return gltfx_rslt<void>::ok();
}

void gl_frame_output::release() noexcept {
    // The frame clip variant goes first: it shares the buffer that clip_program deletes.
    destroy_embedded_program(gl, clip_frame_program);
    destroy_embedded_program(gl, clip_program);
    destroy_vertex_stream(gl, stream);
    destroy_embedded_program(gl, frame_program);
    destroy_embedded_program(gl, program);
}

const render::gl_function_table &gl_frame_output::table() const noexcept { return gl; }

void gl_frame_output::clear_batch() noexcept { batch.clear(); }

void gl_frame_output::clear_surface(std::uint32_t width, std::uint32_t height,
                                    gltfx_rgba linear_color) noexcept {
    set_gl_state_for_drawing(gl, draw_state_request{program.program, stream.vertex_array,
                                                    stream.vertex_buffer, stream.index_buffer,
                                                    width, height, srgb_framebuffer});
    // With the surface encoding for us the clear color is written as it is (linear); with the
    // option off the surface holds ENCODED values and the color is encoded here, as the program
    // does for pieces.
    const gltfx_rgba color = srgb_framebuffer ? linear_color : srgb_encode(linear_color);
    gl.glClearColor(color.red, color.green, color.blue, color.alpha);
    gl.glClear(k_gl_color_buffer_bit);
    leave_gl_state_after_drawing(gl, width, height, srgb_framebuffer);
}

bool gl_frame_output::add_piece(const piece_list &pieces, const pending_piece &piece) noexcept {
    if (piece.kind == piece_kind::frame) {
        // A nine-patch frame (N5a): its tiles go to the frame buffer, under the frame program, and
        // the frame is added whole or not at all (add_frame_quads counts a refusal once).
        return batch.add_frame_quads(pieces.frame_quads(piece),
                                     batch_state{frame_program.program, piece.texture, 0,
                                                 stencil_role::ordinary, piece.pixel_art,
                                                 piece.clip});
    }
    if (piece.kind == piece_kind::triangles) {
        // A triangle piece carries its texture (0 for none) and one read per vertex (T5): a change
        // of texture starts another run, in paint order, as for a quad.
        return batch.add_textured_triangles(
            textured_triangles{pieces.triangle_vertices(piece), pieces.triangle_reads(piece),
                               pieces.triangle_indices(piece)},
            batch_state{program.program, piece.texture, 0, stencil_role::ordinary, piece.pixel_art,
                        piece.clip});
    }
    // A quad carries its texture (0 for none) and where its corners read it (T4b-B1, D-W8-470):
    // a change of texture between two pieces starts another run, in paint order, never reordered.
    // A shadow carries its stencil role (R2D-SPRITE-SHADE H3b): it never shares a run with an
    // ordinary piece, and draw_batch() gives its run the passes of shadow_group.hpp.
    return batch.add_textured_quad(
        piece.corners, piece.texture_corners, piece.color,
        batch_state{program.program, piece.texture, 0, piece.stencil, piece.pixel_art, piece.clip});
}

std::size_t gl_frame_output::add_pieces_in_paint_order(piece_list &pieces, frame_tally &tally,
                                                       const clip_segment &segment) noexcept {
    chains.retarget(clip_program.clip_block.offset_alignment, segment.width, segment.height);
    chains.begin_segment();
    // Paint order: (layer, submission). In place, allocates nothing, cannot fail (D-B4-2).
    pieces.sort();
    std::size_t added = 0;
    for (std::size_t i = 0; i < pieces.size(); ++i) {
        const pending_piece &piece = pieces.painted(i);
        if (pack_chain_of(piece.clip, segment.clips) && add_piece(pieces, piece)) {
            ++added;
        } else {
            tally.piece_dropped_out_of_memory();
        }
    }
    return added;
}

void gl_frame_output::set_draw_uniforms(std::uint32_t width, std::uint32_t height) noexcept {
    gl.glUniform2f(program.viewport_location, static_cast<float>(width),
                   static_cast<float>(height));
    gl.glUniform1i(program.encode_srgb_location, srgb_framebuffer ? 0 : 1);
    // What draw_batch() starts from (T4b-B1, D-W8-473): the sampler reads unit 0, and no run is
    // textured until one binds its texture; a uniform keeps its value in the program between
    // flushes, so it is set every time.
    gl.glUniform1i(program.texture_location, 0);
    gl.glUniform1i(program.textured_location, 0);
    // R2D-SPRITE-SHADE H3b: no fragment is discarded until a stencil pass asks; a flush that ended
    // in a pass that discards left the uniform at 1 or 2 in the program.
    gl.glUniform1i(program.stencil_discard_location, 0);
}

void gl_frame_output::set_program_uniforms(const embedded_program &variant, std::uint32_t width,
                                           std::uint32_t height) noexcept {
    // The same values as the common program (set_draw_uniforms), set on `variant` while it is
    // bound.
    gl.glUseProgram(variant.program);
    gl.glUniform2f(variant.viewport_location, static_cast<float>(width),
                   static_cast<float>(height));
    gl.glUniform1i(variant.encode_srgb_location, srgb_framebuffer ? 0 : 1);
    gl.glUniform1i(variant.texture_location, 0);
    gl.glUniform1i(variant.textured_location, 0);
    gl.glUniform1i(variant.stencil_discard_location, 0);
}

void gl_frame_output::set_frame_uniforms(std::uint32_t width, std::uint32_t height) noexcept {
    // The common program is bound again afterwards, as the batch expects.
    set_program_uniforms(frame_program, width, height);
    gl.glUseProgram(program.program);
}

bool gl_frame_output::pack_chain_of(std::uint32_t index, const clip_stack &clips) noexcept {
    const auto chain = clips.chain_of(index);
    return chain.empty() ||
           chains.add_chain(index, chain).status != chain_status::allocator_refused;
}

gltfx_rslt<void> gl_frame_output::send_clip_chains(std::uint32_t width,
                                                   std::uint32_t height) noexcept {
    clip_upload_target target{clip_program.clip_block.buffer, clip_buffer_capacity};
    const gltfx_rslt<void> sent = upload_clip_payload(
        gl, target, vertex_upload_technique::orphan_and_sub_data, chains.payload());
    clip_buffer_capacity = target.capacity;
    if (sent.has_error()) {
        chains.begin_segment();
        return sent;
    }
    set_program_uniforms(clip_program, width, height);
    if (!batch.frame_vertices().empty()) {
        set_program_uniforms(clip_frame_program, width, height);
    }
    gl.glUseProgram(program.program);
    return sent;
}

batch_uniforms gl_frame_output::uniforms_of_draw(const clip_stack &clips,
                                                 std::uint32_t height) const noexcept {
    batch_uniforms uniforms;
    uniforms.textured_location = program.textured_location;
    uniforms.stencil_discard_location = program.stencil_discard_location;
    uniforms.frame_textured_location = frame_program.textured_location;
    uniforms.frame_stencil_discard_location = frame_program.stencil_discard_location;
    uniforms.common_program = program.program;
    uniforms.frame_program = frame_program.program;
    uniforms.common_vertex_array = stream.vertex_array;
    uniforms.frame_vertex_array = stream.frame_vertex_array;
    // The clip table of this segment is read here, before the caller begins the next one.
    uniforms.clips = &clips;
    uniforms.surface_height = static_cast<std::int32_t>(height);
    uniforms.shapes.chains = &chains;
    uniforms.shapes.buffer = clip_program.clip_block.buffer;
    uniforms.shapes.common = run_program{clip_program.program, clip_program.textured_location,
                                         clip_program.stencil_discard_location};
    uniforms.shapes.frame =
        run_program{clip_frame_program.program, clip_frame_program.textured_location,
                    clip_frame_program.stencil_discard_location};
    return uniforms;
}

gltfx_rslt<segment_draw> gl_frame_output::upload_and_draw(const clip_segment &segment) noexcept {
    const std::uint32_t width = segment.width;
    const std::uint32_t height = segment.height;
    const clip_stack &clips = segment.clips;
    const gltfx_rslt<void> uploaded =
        upload_batch(gl, stream, vertex_upload_technique::orphan_and_sub_data, batch);
    if (uploaded.has_error()) {
        return gltfx_rslt<segment_draw>::err(uploaded.err());
    }
    set_gl_state_for_drawing(gl, draw_state_request{program.program, stream.vertex_array,
                                                    stream.vertex_buffer, stream.index_buffer,
                                                    width, height, srgb_framebuffer});
    set_draw_uniforms(width, height);
    if (!batch.frame_vertices().empty()) {
        set_frame_uniforms(width, height);
    }
    // A segment with no shape packs nothing and makes no GL call for the clip block.
    const bool shaped = !chains.payload().empty();
    const gltfx_rslt<void> clip_sent =
        shaped ? send_clip_chains(width, height) : gltfx_rslt<void>::ok();
    if (clip_sent.has_error()) {
        // The card refused the shape data: the whole segment is not drawn, so no draw call and no
        // texture switch counts for it (the flush is atomic, CTO decision of 26/12, section 2a).
        clip_chain_cursor point_zero; // the line of the closed list for uniform point 0
        release_clip_chain(gl, point_zero);
        return gltfx_rslt<segment_draw>::err(clip_sent.err());
    }
    const gltfx_rslt<batch_draw_counts> drawn =
        draw_batch(gl, batch, uniforms_of_draw(clips, height));
    if (shaped) {
        clip_chain_cursor point_zero; // the line of the closed list for uniform point 0
        release_clip_chain(gl, point_zero);
    }
    if (drawn.has_error()) {
        return gltfx_rslt<segment_draw>::err(drawn.err());
    }
    return gltfx_rslt<segment_draw>::ok(segment_draw{drawn.value()});
}

void gl_frame_output::leave_state(std::uint32_t width, std::uint32_t height) noexcept {
    leave_gl_state_after_drawing(gl, width, height, srgb_framebuffer);
}

} // namespace glintfx::draw2d
