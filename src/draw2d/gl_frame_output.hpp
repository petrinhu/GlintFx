// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>

#include <glintfx/core/color.hpp>
#include <glintfx/core/err.hpp>

#include "draw2d/clip_chain_segment.hpp"
#include "draw2d/clip_stack.hpp"
#include "draw2d/embedded_program.hpp"
#include "draw2d/frame_report_tally.hpp"
#include "draw2d/piece_list.hpp"
#include "draw2d/pod_buffer.hpp"
#include "draw2d/triangle_batch.hpp"
#include "draw2d/vertex_stream.hpp"
#include "gl_functions.hpp"

// draw2d/gl_frame_output.hpp - the subject: what the frame writes to the graphics card (GODS_LAWS
// GL-31). It owns the one GL function table of the renderer, the embedded program, the vertex
// stream and the triangle batch. The frame machine (renderer_2d_impl) keeps the state of the frame
// and the pieces; it asks this object to clear, to fill the batch in paint order, to upload and to
// draw, and to leave GL as the closed list says. Its one reading of the pieces is their paint
// order: it sorts them by (layer, submission) and adds each to the batch. A piece the batch cannot
// take, because of out of memory, is counted as dropped in the frame's tally; that is the only
// report it writes, and it never reads the tally back.
//
// It takes the table and the allocator as values given to the constructor, never a context, so it
// compiles and runs on all five systems against a fake table (tests/renderer_2d_impl_test.cpp).
namespace glintfx::draw2d {

// The segment being drawn: its clip table and the size of the surface it goes to.
struct clip_segment {
    const clip_stack &clips;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
};

// What one drawn segment gives back: the counts of the draw, and apart from them the failure of
// the clip block send, which does not stop the draw.
struct segment_draw {
    batch_draw_counts counts{};
};

class gl_frame_output {
  public:
    gl_frame_output(const render::gl_function_table &gl_in, batch_allocator allocator,
                    bool srgb_framebuffer_in) noexcept;
    gl_frame_output(const gl_frame_output &) = delete;
    gl_frame_output &operator=(const gl_frame_output &) = delete;
    ~gl_frame_output() = default;

    // Builds the program and the vertex stream and reserves `room` in the batch. A failed build
    // leaves no GL object alive. The context must be current.
    [[nodiscard]] gltfx_rslt<void> build(std::size_t room) noexcept;
    // Deletes the GL objects that build() made. The context must be current.
    void release() noexcept;

    // The table every GL call of the renderer goes through: the one copy, read by the texture
    // atoms and by the stencil query.
    [[nodiscard]] const render::gl_function_table &table() const noexcept;

    void clear_batch() noexcept;
    // Writes `linear_color` over the surface of the given size (encoded first when the surface is
    // not sRGB), then leaves GL as the closed list says.
    void clear_surface(std::uint32_t width, std::uint32_t height, gltfx_rgba linear_color) noexcept;
    // Sorts `pieces` into paint order and adds each to the batch; a piece the batch cannot take is
    // counted as dropped in `tally`. Returns how many entered the batch.
    [[nodiscard]] std::size_t add_pieces_in_paint_order(piece_list &pieces, frame_tally &tally,
                                                        const clip_segment &segment) noexcept;
    // Uploads the batch and draws it on a surface of the given size. The counts of the draw, or
    // the first error of the upload or of the draw.
    // `segment.clips` is the clip table of the segment being drawn: every run is scissored to its
    // box, and the chains of its shapes are sent once, before the draw. A failed send draws nothing
    // of the segment and comes back as the error: no draw call of it counts (CTO decision 26/12).
    [[nodiscard]] gltfx_rslt<segment_draw> upload_and_draw(const clip_segment &segment) noexcept;
    // The closed list of what is left in GL after a draw, on a surface of the given size.
    void leave_state(std::uint32_t width, std::uint32_t height) noexcept;

  private:
    // The two steps of build() that undo themselves (GL-17).
    void release_base() noexcept;
    [[nodiscard]] gltfx_rslt<void> build_clip_programs() noexcept;
    [[nodiscard]] bool add_piece(const piece_list &pieces, const pending_piece &piece) noexcept;
    void set_draw_uniforms(std::uint32_t width, std::uint32_t height) noexcept;
    // The frame program's uniforms, set only when a frame is in the batch (N5a): a batch with no
    // frame sets nothing more than before.
    void set_frame_uniforms(std::uint32_t width, std::uint32_t height) noexcept;
    // Sets the uniforms of `variant` and leaves it in use.
    void set_program_uniforms(const embedded_program &variant, std::uint32_t width,
                              std::uint32_t height) noexcept;
    // Packs the chain of a clip index, if it has one. False only for lack of memory: the piece
    // must not be drawn. A chain the block refuses is true: it draws under the empty clip.
    [[nodiscard]] bool pack_chain_of(std::uint32_t index, const clip_stack &clips) noexcept;
    // Sends the packed chains and sets the clip programs' uniforms. On failure the chains are
    // forgotten, so their runs draw under the empty clip.
    [[nodiscard]] gltfx_rslt<void> send_clip_chains(std::uint32_t width,
                                                    std::uint32_t height) noexcept;
    [[nodiscard]] batch_uniforms uniforms_of_draw(const clip_stack &clips,
                                                  std::uint32_t height) const noexcept;

    render::gl_function_table gl;
    embedded_program program;
    embedded_program frame_program;
    // The clip variants (R2D-CLIP-SHAPE F3): clip_program owns the one clip_block buffer of the
    // renderer; clip_frame_program binds the same block and owns nothing.
    embedded_program clip_program;
    embedded_program clip_frame_program;
    vertex_stream stream;
    triangle_batch batch;
    // The chains of the segment being drawn (R2D-CLIP-SHAPE F3); its memory is kept between
    // segments. The second member is the size GL holds for the clip buffer (0: unknown).
    clip_chain_segment chains;
    std::size_t clip_buffer_capacity = 0;
    bool srgb_framebuffer = false;
};

} // namespace glintfx::draw2d
