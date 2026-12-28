// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <span>

#include <glintfx/core/err.hpp>
#include <glintfx/core/image_view.hpp>
#include <glintfx/draw2d/texture_2d_desc.hpp>

#include "draw2d/pod_buffer.hpp"
#include "draw2d/texture_2d_impl.hpp"
#include "draw2d/texture_request_check.hpp"

// draw2d/texture_upload.hpp - R2D-TEXTURE, fatia T2a: the making of the GL texture object of one
// texture (its release is texture_release.hpp), over an already loaded gl_function_table (no
// window, no operating system), so it runs on all five systems against a fake context and a fake
// table (tests/texture_upload_test.cpp).
//
// MAKING, in this order (each refusal leaves no GL object alive and nothing bound):
//   1. the request (texture_request_check.hpp): refused before the context is touched;
//      then the sampling parameters it translates to (texture_sampling.hpp, fatia T2b): a filter
//      that table does not know is refused as invalid_argument "filter" too (it cannot happen
//      while the two agree on the list of filters; it keeps a disagreement from becoming a GL
//      default);
//   2. the context made current (the renderer's own); its error is passed on as it came;
//   3. GL errors left by the caller drained, so a stale error is never blamed on this call;
//   4. the card's limit, read with glGetIntegerv(GL_MAX_TEXTURE_SIZE): a larger width is
//      unsupported "width", a larger height unsupported "height";
//   5. the library's memory (the texels of level 0 and of the reduced levels, and the record):
//      out_of_memory "texture_create", os_error_code() 0;
//   6. the stored texels (pixel_premultiply.hpp) and the reduced levels (mipmap_reduce.hpp);
//   7. GL: no pixel-unpack buffer, unpack alignment 1, row length and skips 0, texture unit 0; one
//      new texture with GL_TEXTURE_BASE_LEVEL 0 and GL_TEXTURE_MAX_LEVEL the number of reduced
//      levels; every level uploaded with glTexImage2D as GL_SRGB8_ALPHA8 from GL_RGBA /
//      GL_UNSIGNED_BYTE; glGenerateMipmap is never called;
//      while the new texture is bound, before its first level is uploaded, the four sampling
//      parameters of texture_sampling.hpp (magnification, minification, wrap S and wrap T);
//   8. the first GL error after the upload: GL_OUT_OF_MEMORY is out_of_memory "texture_create",
//      any other is platform_failure "texture_create", os_error_code() the GL code, and the texture
//      is deleted. The texture binding of unit 0 is left at zero in every case.
// THE TEXELS OF EVERY LEVEL (fatia T3): they are made in ONE block laid out as mipmap_chain.hpp
// says. With reduced levels, the record keeps the block afterwards (texture_2d_impl::kept,
// kept_texels.hpp), so update_texture() can recompute the reduced texels a change touches; without
// them, the block is freed before this call returns.
namespace glintfx::draw2d {

[[nodiscard]] glintfx::gltfx_rslt<glintfx::texture_2d_impl *>
create_texture_object(const texture_gl_access &access, const glintfx::gltfx_image_view &image,
                      const glintfx::gltfx_texture_2d_desc &desc,
                      const batch_allocator &allocator) noexcept;

// A texture made with no image of its own: every texel of every level starts as four zero bytes
// (transparent), which is how the texture atlas of texture_atlas.hpp is made.
struct blank_texture_request {
    blank_texture_size size{};
    glintfx::gltfx_texture_2d_desc desc{};
    // Zero bytes, four per texel, read and never written; every level is written from them. The
    // caller owns the block and gives it back after the call.
    std::span<const std::byte> zeros{};
};

[[nodiscard]] glintfx::gltfx_rslt<glintfx::texture_2d_impl *>
create_blank_texture_object(const texture_gl_access &access, const blank_texture_request &request,
                            const batch_allocator &allocator) noexcept;

} // namespace glintfx::draw2d
