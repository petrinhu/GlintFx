// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>

#include <glintfx/export.hpp>

// draw2d/texture_2d.hpp. A texture on the
// graphics card: a move-only handle, opaque (PIMPL), in the same shape as
// gltfx_renderer_2d. Created by gltfx_renderer_2d::create_texture()
// (renderer_2d.hpp), the way SDL_CreateTexture takes its renderer: the
// texture belongs to ONE renderer and to that renderer's context.
//
// LIFETIME. The destructor and the move operations are exported, so the texture
// is made and destroyed inside the library, never on the consumer's side, and
// a failure while destroying it never throws:
//   - The texture does NOT outlive its renderer. Destroying the renderer
//     while a texture is alive is a precondition violation (the same
//     rule as the window and the context).
//   - Destroying the texture takes the graphics object out of the consumer's
//     hands at once. The renderer keeps the GL name in a list and releases it
//     at finish_frame(), when its context is already current. If a frame is
//     abandoned, the release happens at the next begin_frame(), or when the
//     renderer is destroyed. Destroying the texture OUTSIDE an open frame
//     releases it at once, after making the renderer's context current on the
//     calling thread (the rule begin_frame() follows).
//   - If the release fails, the graphics object leaks, the destructor does not
//     throw and does not return an error, and the event
//     `texture_release_failed` says so (identifier plus typed fields, the same
//     shape as `draw2d_program_rejected`).
//   - A piece already queued that uses the texture still draws with it, and
//     the order of layers does not change. Destruction is NOT a barrier: it
//     does not send the batch (see renderer_2d.hpp, update_texture).
//
// Proved by: renderer_2d_impl_test (destruction with a piece in the queue
// draws the piece and keeps layer order; the release happens at
// finish_frame(); a release outside a frame makes the context current first
// and emits the event on a failing release; pure, with a fake GL table).

namespace glintfx {

class gltfx_renderer_2d;
class gltfx_texture_atlas;
struct texture_2d_impl;

class gltfx_texture_2d {
  public:
    gltfx_texture_2d(const gltfx_texture_2d &) = delete;
    gltfx_texture_2d &operator=(const gltfx_texture_2d &) = delete;
    GLINTFX_API gltfx_texture_2d(gltfx_texture_2d &&other) noexcept;
    GLINTFX_API gltfx_texture_2d &operator=(gltfx_texture_2d &&other) noexcept;
    GLINTFX_API ~gltfx_texture_2d();

    [[nodiscard]] GLINTFX_API bool is_open() const noexcept;
    // Size in texels, fixed at creation.
    [[nodiscard]] GLINTFX_API std::uint32_t width() const noexcept;
    [[nodiscard]] GLINTFX_API std::uint32_t height() const noexcept;
    // The bytes of texels this texture keeps in the library's memory, on the CPU, besides
    // whatever the graphics driver holds. A texture made with gltfx_texture_2d_desc::updatable
    // and with k reduced levels, k at least 1, keeps exactly 4 bytes for each texel of levels 0
    // to k, level i having max(1, width >> i) x max(1, height >> i) texels: the count that the
    // comment on gltfx_texture_2d_desc::updatable writes out, with examples
    // (texture_2d_desc.hpp). A texture made without updatable keeps nothing, whatever its
    // reduced levels, and so does an updatable texture without reduced levels: both give 0.
    //
    // The count is fixed when the texture is made: update_texture() does not change it, whether
    // the update succeeds or is refused. A handle that is not open (moved from, or the texture()
    // of a moved-from atlas) gives 0, as width() does. By construction, the count reads only the
    // size of this texture's own block of kept texels: it leaves out the memory around that
    // block (the block can be a little larger than its texels), the small record the library
    // keeps for every texture and, for the texture of an atlas, the atlas's own blocks
    // (texture_atlas.hpp, THE COST); and reading it allocates nothing, makes no context current
    // and makes no GL call. It never throws.
    // Proved by: texture_update_test (each count against a sum written in the test: 2044 bytes
    // for 256 x 1 with 8 levels, 5592404 for 1024 x 1024 with 10, 49148 for 4096 x 2 with 12,
    // 72 for 3 x 5 with 2, 21760 for 64 x 64 with 3; 0 for a texture made without updatable at
    // 1 x 1, at 3 x 5 with 2 levels and at 64 x 64 with none and with 6; 0 for an updatable
    // 1 x 1, which has no reduced levels; the same count before and after an update the library
    // accepts and one it refuses).
    // Proved by: kept_texels_test (a block of n texels counts 4n bytes; no block counts 0).
    // Proved by: texture_atlas_facade_test (through the public handle: an updatable texture
    // gives its count, a moved-from handle gives 0).
    // Proved by: noexcept_alloc_test (that it never throws: every noexcept function of the
    // library is swept for an allocation that could throw).
    [[nodiscard]] GLINTFX_API std::size_t kept_bytes() const noexcept;

  private:
    friend class gltfx_renderer_2d;
    // The texture atlas makes and holds the texture its images go into (texture_atlas.hpp).
    friend class gltfx_texture_atlas;
    explicit gltfx_texture_2d(texture_2d_impl *interior) noexcept : impl(interior) {}
    texture_2d_impl *impl = nullptr;
};

} // namespace glintfx
