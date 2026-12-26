// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/clip_block_binding.hpp"

// RED STUB (R2D-CLIP-SHAPE F3b1, GL-20): declared, not implemented yet. The binding tests must fail
// on assertions, not on compilation.
namespace glintfx::draw2d {

std::uint64_t aligned_offset(std::uint64_t offset, std::int32_t alignment) noexcept {
    (void)offset;
    (void)alignment;
    return 0;
}

clip_block_binding bind_clip_block(const render::gl_function_table &gl,
                                   std::uint32_t program) noexcept {
    (void)gl;
    (void)program;
    return clip_block_binding{};
}

void destroy_clip_block_binding(const render::gl_function_table &gl,
                                clip_block_binding &binding) noexcept {
    (void)gl;
    binding = clip_block_binding{};
}

} // namespace glintfx::draw2d
