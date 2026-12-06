// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/gl_frame_output.hpp"

#include <glintfx/core/err_code.hpp>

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
    : gl(gl_in), batch(allocator), srgb_framebuffer(srgb_framebuffer_in) {}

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
    if (!batch.reserve(room)) {
        destroy_vertex_stream(gl, stream);
        destroy_embedded_program(gl, program);
        return gltfx_rslt<void>::err(gltfx_err(gltfx_err_code::out_of_memory));
    }
    return gltfx_rslt<void>::ok();
}

void gl_frame_output::release() noexcept {
    destroy_vertex_stream(gl, stream);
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
    if (piece.kind == piece_kind::triangles) {
        // A triangle piece carries its texture (0 for none) and one read per vertex (T5): a change
        // of texture starts another run, in paint order, as for a quad.
        return batch.add_textured_triangles(textured_triangles{pieces.triangle_vertices(piece),
                                                               pieces.triangle_reads(piece),
                                                               pieces.triangle_indices(piece)},
                                            batch_state{program.program, piece.texture, 0,
                                                        stencil_role::ordinary, piece.pixel_art});
    }
    // A quad carries its texture (0 for none) and where its corners read it (T4b-B1, D-W8-470):
    // a change of texture between two pieces starts another run, in paint order, never reordered.
    // A shadow carries its stencil role (R2D-SPRITE-SHADE H3b): it never shares a run with an
    // ordinary piece, and draw_batch() gives its run the passes of shadow_group.hpp.
    return batch.add_textured_quad(
        piece.corners, piece.texture_corners, piece.color,
        batch_state{program.program, piece.texture, 0, piece.stencil, piece.pixel_art});
}

std::size_t gl_frame_output::add_pieces_in_paint_order(piece_list &pieces,
                                                       frame_tally &tally) noexcept {
    // Paint order: (layer, submission). In place, allocates nothing, cannot fail (D-B4-2).
    pieces.sort();
    std::size_t added = 0;
    for (std::size_t i = 0; i < pieces.size(); ++i) {
        if (add_piece(pieces, pieces.painted(i))) {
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

gltfx_rslt<batch_draw_counts> gl_frame_output::upload_and_draw(std::uint32_t width,
                                                               std::uint32_t height) noexcept {
    const gltfx_rslt<void> uploaded =
        upload_batch(gl, stream, vertex_upload_technique::orphan_and_sub_data, batch);
    if (uploaded.has_error()) {
        return gltfx_rslt<batch_draw_counts>::err(uploaded.err());
    }
    set_gl_state_for_drawing(gl, draw_state_request{program.program, stream.vertex_array,
                                                    stream.vertex_buffer, stream.index_buffer,
                                                    width, height, srgb_framebuffer});
    set_draw_uniforms(width, height);
    return draw_batch(gl, batch,
                      batch_uniforms{program.textured_location, program.stencil_discard_location});
}

void gl_frame_output::leave_state(std::uint32_t width, std::uint32_t height) noexcept {
    leave_gl_state_after_drawing(gl, width, height, srgb_framebuffer);
}

} // namespace glintfx::draw2d
