// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>
#include <span>

#include <glintfx/core/atlas_allocator.hpp>
#include <glintfx/core/color.hpp>
#include <glintfx/core/err.hpp>
#include <glintfx/core/image_view.hpp>
#include <glintfx/draw2d/nine_patch.hpp>
#include <glintfx/draw2d/texture_2d.hpp>
#include <glintfx/draw2d/texture_2d_desc.hpp>
#include <glintfx/draw2d/texture_region.hpp>
#include <glintfx/export.hpp>

// draw2d/texture_atlas.hpp. Many images in ONE texture: a texture of the renderer
// the allocator of core/atlas_allocator.hpp that decides where each image goes, and the writing of
// each image into its place. The caller hands an image and gets back the receipt of the cell that
// holds it, and draws the image by that receipt, which the drawing call checks:
//     renderer.draw_atlas_image(atlas, {slot, mirror, tint}, rect);
// region_of() says where the image is in texture(), for the other textured calls of renderer_2d.hpp
// (a part of the image, triangles), draw_atlas_quad() draws it into a free quadrilateral, and
// fill_atlas_triangles() draws triangles whose texels are in the image, for example
//     renderer.draw_texture(atlas.texture(), {{atlas.region_of(slot).value(), mirror}, tint},
//     rect);
//
// THE CELL. An image of w x h texels takes a cell of (w + 2 * margin_pixels) x
// (h + 2 * margin_pixels) texels, each side rounded UP to a multiple of 2^k, k being
// mipmap_levels. The image sits margin_pixels in from the cell's left and top edges, and every
// other texel of the cell is a copy of the image texel nearest to it (the edge extruded): a sample
// that reaches past the image's edge reads the image's own colour, never a neighbour's and never a
// transparent border. Every cell side is a multiple of 2^k, and the allocator places each
// rectangle at a sum of sides it was asked for, so every cell starts on a multiple of 2^k.
//
// MARGIN AND REDUCED LEVELS. A texel of level j covers 2^j x 2^j texels of level 0 and is their
// average (texture_2d_desc.hpp), and the linear filter reads, on each axis, the two texels of a
// level nearest the sample. Because a cell starts on a multiple of 2^k, and the atlas width and
// height are multiples of 2^k, every level up to k is made of whole texels of one cell. With
//     margin_pixels >= 2^k
// every sample of the image, at every level up to k, reads only texels of its own cell, with half a
// texel of level k to spare. The spare is for what OpenGL leaves to the driver: how a texel
// coordinate is rounded, and the precision the filter weighs the two texels with. With
// 2^k - 1 the spare is less than half a texel of level k, and open() refuses it: the rule is 2^k,
// not the least margin that fits on paper. With no reduced levels the rule reads
// margin_pixels >= 1.
//
// THE RECEIPT. add_image() returns the gltfx_atlas_slot the allocator handed out for the CELL: its
// rect is the whole cell, margin and rounding included. region_of(slot) gives the rectangle of the
// IMAGE in texels of texture(), which is what a drawing call reads. A receipt is current from
// add_image() until release_slot(); region_of() and release_slot() refuse any other, with the
// allocator's names (core/atlas_allocator.hpp, A SLOT IS A RECEIPT), reading the owner first: an
// owner of 0 is a receipt never handed out (the default gltfx_atlas_slot among them), "stale_slot";
// an owner that is not this atlas's is "slot_other_allocator", whatever the other fields say; with
// this atlas's owner, a receipt whose rect, id and generation are not those of a cell in use now
// (the cell was released, or one of them was changed) is "stale_slot". A receipt is its four
// fields: one equal, field by field, to a current receipt of this atlas is that receipt.
// A region is a value: one taken from region_of() before release_slot() still names the place, and
// a drawing call reads whatever is there then. A receipt is checked: draw_atlas_image() and
// draw_atlas_quad() refuse one that stopped being current, and count it in the frame report
// (renderer_2d.hpp).
//
// NOT A BARRIER. add_image() writes into texture() as update_texture() writes (renderer_2d.hpp): it
// does not send the batch, and the texture is read when the batch is sent. An image added into a
// cell released earlier in the same frame changes what the pieces not yet sent show; call flush()
// before add_image() to keep them as they were.
//
// THE COST. texture() is made updatable (gltfx_texture_2d_desc::updatable): with no reduced
// levels, the library keeps none of its texels; with k reduced levels, it keeps the texels of every
// level, the count gltfx_texture_2d_desc::updatable gives (at least width x height x 4 bytes, less
// than twice that). Every texel of every level starts as four zero bytes, transparent: open()
// writes them from one temporary block of zeros of at most 65536 bytes, whatever the size of the
// atlas, and gives the block back before it returns. The kept texels above are not that block:
// with reduced levels they are the whole copy of the levels, all zero texels, that open() keeps.
// add_image() keeps, between calls, a block for the texels of a cell (at least 4 bytes per texel
// of the largest cell that has reached the allocator so far, one it refused included, grown by
// doubling, so less than twice that) and a table of the image sizes (8 bytes per receipt number
// the allocator has handed out, plus one, and never less than 128 bytes; past 128 bytes it is
// grown by doubling, so less than twice that), besides what update_texture() asks for the cell and
// what the allocator keeps (core/atlas_allocator.hpp, COST).
//
// THE REFUSALS, each a gltfx_err, in the order in which they are checked:
//   - open(renderer, desc): invalid_argument, rejected_value() "width" or "height" when it is zero;
//     "filter" when it is not a value of gltfx_texture_filter; "mipmap_levels" when it is more than
//     floor(log2(max(width, height))) (gltfx_all_mipmap_levels among them: an atlas asks for an
//     exact count); "margin_pixels" when it is less than 2^k, or when 2 * margin_pixels + 1 is
//     more than the width or the height (no image would fit); "width" or "height" when it is not a
//     multiple of 2^k; then out_of_memory, rejected_value() "atlas_open", when the library ran out
//     of memory (os_error_code() zero); then what create_texture() returns for an image of this
//     size, as it came (the context's error, unsupported "width" or "height", out_of_memory or
//     platform_failure "texture_create"). Nothing is left behind by a refused open().
//   - add_image(image): invalid_argument "atlas" for a moved-from atlas; "width" or "height" when
//     the image has none; "pixel_format", "bytes_per_row" or "pixels" as create_texture() refuses
//     them; "width" or "height" when the cell is wider or taller than the atlas, which no release
//     can make fit; out_of_memory "atlas_add_image" when the library ran out of memory; then the
//     allocator's: no_free_space "atlas_full" when no free place of the cell's size is left now
//     (releasing cells, or a second atlas, can make room), out_of_memory "atlas_allocate"; then
//     what update_texture() returns for the cell, as it came. A refused call takes no cell. A
//     refusal before out_of_memory "atlas_add_image" changes nothing; from there on the block and
//     the table of THE COST may stay grown; after a refused write the cell is given back, what the
//     card holds in it is unspecified (as update_texture() says), and the receipt number the call
//     drew may later be handed out again with a larger generation.
//   - region_of(slot) and release_slot(slot): invalid_argument "atlas" for a moved-from atlas;
//     then the allocator's refusals of a receipt, in its order ("stale_slot" for an owner of 0,
//     "slot_other_allocator", "stale_slot"). release_slot() gives the cell back to the allocator;
//     its texels stay in the texture until a later cell is written over them.
//
// LIFETIME. The atlas belongs to the renderer it was opened on and does not outlive it, as a
// texture does not (texture_2d.hpp, whose release rules texture() follows). A moved-from atlas
// holds nothing: is_open() is false, texture() is a handle that is not open, and add_image(),
// region_of() and release_slot() are refused as above; a reference taken from texture() before the
// move reads that handle, not open, and the one to draw from is the atlas moved into's. An atlas
// that receives another by move assignment gives its own cells and texture back first. A receipt
// follows its cell through a move: the atlas moved into reads it and draws it. One atlas must not
// be used from two threads at the same time.
//
// Proved by: atlas_cell_test (each refusal of open() by name and in this order; the margin at its
// border, 2^k accepted and 2^k - 1 refused, for every k from 0 to 12; the multiple of 2^k at its
// border; the side of a cell and the place of its image; and, on the bilinear rule of each level,
// enumerated: every sample of an image keeps half a texel of level k from the neighbour's texels
// with 2^k, less with 2^k - 1, and a cell that did not start on a multiple of 2^k reaches the
// neighbour).
// Proved by: atlas_extrude_test (every texel of a cell is the image texel nearest to it, the bytes
// copied as they are, for every image side from 1 to 3, margin 1, 2 and 4 and rounding 1, 2 and 4).
// Proved by: texture_atlas_test (over a fake GL: the texture made updatable with its levels, made
// with no pixels and every texel of every level written once from zero bytes, no request for
// memory larger than 65536 bytes but the kept texels, the block of zeros given back before open()
// returns, and all zero texels of the kept copy, of the same count; the peak of bytes alive at
// once, without and with levels, over both allocators (the block and the kept copy, and under
// 4096 bytes more for the interior and the cell tables); each cell written at its receipt's place
// with the extruded texels; region_of();
// each refusal of add_image() by name, and nothing taken after one, the library's memory failing
// at each request and a write the card refuses included; release, and a smaller image reusing the
// place reading only itself; a receipt of another atlas; every cell of a long sequence on a
// multiple of 2^k; the block and the table of THE COST, in bytes, at each growth, a cell the
// allocator refuses included).
//
// Proved by: texture_zero_fill_test (the rectangles written from the block of zeros cover every
// texel of a level exactly once, for a block smaller than one row, of one row and of several rows).
// Proved by: texture_atlas_facade_test (over a link seam, no window: a moved-from atlas holds
// nothing and passes nothing on; move assignment gives the receiver's own interior and texture back
// first, once each; nothing is given back twice; the layout of the descriptor and of the handle).
// Proved by: draw2d_texture_parity_test (on a real context, in both values of srgb_framebuffer: a
// cell magnified 1.5 times at a fractional position reads only its own colour, edge pixels
// included; a cell minified 0.5 times with one reduced level and 0.25 times with two, next to a
// cell of another colour, reads only its own; a cell released and taken by a smaller image reads
// only the new image; a moved-from atlas is not open, nor is its texture(), and each call is
// refused as above; an atlas that received another refuses the receipt it had; and
// draw_atlas_image(), as renderer_2d.hpp says, the atlas moved into drawing a receipt).

namespace glintfx {

class gltfx_renderer_2d;
struct texture_atlas_impl;

struct gltfx_texture_atlas_desc {
    // Size of the atlas texture in texels; zero refused (see above).
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    // Texels of extruded edge on every side of each image (see MARGIN AND REDUCED LEVELS).
    std::uint32_t margin_pixels = 1;
    // How texture() is sampled, as gltfx_texture_2d_desc::filter.
    gltfx_texture_filter filter = gltfx_texture_filter::linear;
    // The number of reduced levels of texture(), exactly; zero: none (see above).
    std::uint32_t mipmap_levels = 0;
};

// What draw_atlas_image() and draw_atlas_quad() (renderer_2d.hpp) paint with, grouped, as
// gltfx_texture_paint is: the receipt of the image, the mirroring, and the tint. The tint you
// do not choose is
// opaque white, which leaves the image as it is, so {slot} draws the image as added.
// Trivial value, 48 bytes; its layout is tested (texture_atlas_facade_test).
struct gltfx_atlas_paint {
    gltfx_atlas_slot slot{};
    gltfx_texture_mirror mirror = gltfx_texture_mirror::none;
    gltfx_rgba tint{1.0F, 1.0F, 1.0F, 1.0F};
};

// What draw_atlas_nine_patch() (renderer_2d.hpp) paints with: the receipt of the image, the
// mirroring, the nine-patch frame (the same gltfx_nine_patch that draw_nine_patch() takes) and the
// tint. The region is not here: it is read from the receipt at the call. Trivial value, 120 bytes;
// its layout is tested (texture_atlas_facade_test).
struct gltfx_atlas_nine_patch_paint {
    gltfx_atlas_slot slot{};
    gltfx_texture_mirror mirror = gltfx_texture_mirror::none;
    gltfx_nine_patch patch{};
    gltfx_rgba tint{1.0F, 1.0F, 1.0F, 1.0F};
};

// What fill_atlas_triangles() and fill_indexed_atlas_triangles() (renderer_2d.hpp) draw: the
// receipt of one image of the atlas, and the vertices of the triangles, whose texel coordinates
// are in texels of THAT image (renderer_2d.hpp says how they are read). The vertices are read
// only during the call that receives this value, and never kept: once that call returns, the
// memory is yours again to overwrite, reuse or free.
struct gltfx_atlas_triangles {
    gltfx_atlas_slot slot{};
    std::span<const gltfx_textured_vertex_2d> vertices{};
};

class gltfx_texture_atlas {
  public:
    // An atlas on `renderer`, all free. Refusals: see above.
    [[nodiscard]] GLINTFX_API static gltfx_rslt<gltfx_texture_atlas>
    open(gltfx_renderer_2d &renderer, const gltfx_texture_atlas_desc &desc) noexcept;

    gltfx_texture_atlas(const gltfx_texture_atlas &) = delete;
    gltfx_texture_atlas &operator=(const gltfx_texture_atlas &) = delete;
    GLINTFX_API gltfx_texture_atlas(gltfx_texture_atlas &&other) noexcept;
    GLINTFX_API gltfx_texture_atlas &operator=(gltfx_texture_atlas &&other) noexcept;
    GLINTFX_API ~gltfx_texture_atlas();

    // False only for a moved-from atlas.
    [[nodiscard]] GLINTFX_API bool is_open() const noexcept;

    // The texture every image of this atlas is in (see above).
    [[nodiscard]] GLINTFX_API const gltfx_texture_2d &texture() const noexcept;

    // Writes `image` into a cell of its own and returns the receipt of the cell. The pixels are
    // read only during this call and never kept: the library copies them into the cell, so the
    // memory is yours again as soon as the call returns. Refusals: see above.
    [[nodiscard]] GLINTFX_API gltfx_rslt<gltfx_atlas_slot>
    add_image(gltfx_image_view image) noexcept;

    // Where the image of `slot` is in texture(), in texels. Refusals: see above.
    [[nodiscard]] GLINTFX_API gltfx_rslt<gltfx_rect_texel>
    region_of(gltfx_atlas_slot slot) const noexcept;

    // Gives the cell of `slot` back. Refusals: see above.
    [[nodiscard]] GLINTFX_API gltfx_rslt<void> release_slot(gltfx_atlas_slot slot) noexcept;

  private:
    // draw_atlas_image() and draw_atlas_quad() read a receipt in the interior, as draw_texture()
    // reads a texture.
    friend class gltfx_renderer_2d;
    gltfx_texture_atlas(texture_atlas_impl *interior, texture_2d_impl *made) noexcept
        : impl(interior), atlas_texture(made) {}
    texture_atlas_impl *impl = nullptr;
    gltfx_texture_2d atlas_texture;
};

} // namespace glintfx
