// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/clip_chain_binding.hpp"

// RED STUB (R2D-CLIP-SHAPE F3b5, GL-20): declared, not implemented yet. The binding tests must fail
// on assertions, not on compilation.
namespace glintfx::draw2d {

bool bind_clip_chain(const render::gl_function_table &gl, clip_chain_cursor &cursor,
                     render::GLuint buffer, std::uint32_t offset) noexcept {
    (void)gl;
    (void)cursor;
    (void)buffer;
    (void)offset;
    return false;
}

void release_clip_chain(const render::gl_function_table &gl, clip_chain_cursor &cursor) noexcept {
    (void)gl;
    (void)cursor;
}

} // namespace glintfx::draw2d
