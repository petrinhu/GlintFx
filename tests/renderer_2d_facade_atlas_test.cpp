// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <utility>
#include <vector>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/draw2d/renderer_2d.hpp>
#include <glintfx/draw2d/texture_atlas.hpp>
#include <glintfx/platform/gl/context.hpp>
#include <glintfx/platform/gl/gfx_option.hpp>
#include <glintfx/platform/window/display.hpp>
#include <glintfx/platform/window/window.hpp>

#include "draw2d/gl_load_refusal.hpp"
#include "draw2d/renderer_2d_impl.hpp"
#include "draw2d/texture_2d_impl.hpp"
#include "draw2d/texture_release.hpp"
#include "draw2d/texture_update.hpp"
#include "gl_functions.hpp"
#include "platform/gl/gl_context_access.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// renderer_2d_facade_atlas_test.cpp - R2D-ATLAS-QUAD A2, Emenda 1 (c1): the public handle
// gltfx_renderer_2d reads the receipt of an atlas and hands the frame machine what it read, once,
// for draw_atlas_quad() and for draw_atlas_image(). Over a LINK SEAM, as
// renderer_2d_facade_refusal_test and texture_atlas_facade_test do: renderer_2d_facade.cpp,
// renderer_2d_facade_atlas.cpp, the atlas facade and the real read_atlas_receipt() are compiled
// here; renderer_2d_impl is a fake that only records the call it was given. The moved-from atlas is
// the case: its receipt is read with a null interior, so the facade must hand texture_not_open on.
//
// The counterpart on the frame machine, the same struct refused once with no vertex, is in
// renderer_2d_impl_test (c2). The two share the value: a null texture and texture_not_open.
//
// A DECLARED DOWNGRADE (GL-09 rule 6): this is the seam of the handoff, not the library end to end.
// The end to end, on a real context, is the atlas rows of draw2d_atlas_draw_parity_test (A4).

using glintfx::gltfx_atlas_paint;
using glintfx::gltfx_atlas_slot;
using glintfx::gltfx_display;
using glintfx::gltfx_draw_2d_refusal;
using glintfx::gltfx_draw_layer;
using glintfx::gltfx_gl_context;
using glintfx::gltfx_gl_context_desc;
using glintfx::gltfx_image_view;
using glintfx::gltfx_nine_patch;
using glintfx::gltfx_nine_patch_repeat;
using glintfx::gltfx_pixel_format;
using glintfx::gltfx_quad_world;
using glintfx::gltfx_rect_world;
using glintfx::gltfx_renderer_2d;
using glintfx::gltfx_renderer_2d_desc;
using glintfx::gltfx_rslt;
using glintfx::gltfx_texture_atlas;
using glintfx::gltfx_texture_atlas_desc;
using glintfx::gltfx_window;
using glintfx::gltfx_window_desc;
using glintfx::renderer_2d_impl;
using glintfx::texture_2d_impl;
using glintfx::render::GLenum;
using glintfx::render::GLint;
using glintfx::render::GLsizei;
using glintfx::render::GLuint;

namespace {

// How many handles the fake destructors below gave back (the real ones delete their impl here);
// written only, so it is marked maybe_unused.
[[maybe_unused]] int handles_given_back = 0;

// The renderer interior the fake create() hands out. It is never built, and nothing it is asked
// reads a member, so the storage alone is what the facade needs.
union never_built_interior {
    never_built_interior() noexcept {}
    ~never_built_interior() {}
    renderer_2d_impl interior;
};
never_built_interior nothing;

bool context_is_open = true;

// What the fakes of the frame machine were given, one entry per call.
struct seen_call {
    int calls = 0;
    const texture_2d_impl *texture = nullptr;
    gltfx_draw_2d_refusal receipt = gltfx_draw_2d_refusal::none;
};
seen_call quad_seen;
seen_call image_seen;

// What the fake draw_atlas_triangles() was given: the texture, the receipt, the cell, the number of
// vertices and whether the call is indexed (A3).
struct triangles_seen {
    int calls = 0;
    const texture_2d_impl *texture = nullptr;
    gltfx_draw_2d_refusal receipt = gltfx_draw_2d_refusal::none;
    glintfx::gltfx_rect_texel source{};
    std::size_t vertices = 0;
    bool indexed = false;
};
triangles_seen triangles_fake;

// What the fake draw_atlas_nine_patch() was given: the texture, the receipt, the region of the
// image that the facade read (its own region_of, through the receipt), the mirror and the frame.
struct nine_patch_seen {
    int calls = 0;
    const texture_2d_impl *texture = nullptr;
    gltfx_draw_2d_refusal receipt = gltfx_draw_2d_refusal::none;
    glintfx::gltfx_rect_texel region{};
    glintfx::gltfx_texture_mirror mirror = glintfx::gltfx_texture_mirror::none;
    glintfx::gltfx_nine_patch patch{};
};
nine_patch_seen nine_fake;

void reset() {
    nine_fake = nine_patch_seen{};
    quad_seen = seen_call{};
    image_seen = seen_call{};
    triangles_fake = triangles_seen{};
    context_is_open = true;
}

// The chain display -> window -> context, then the facade's open() on that context.
gltfx_renderer_2d opened_renderer() {
    gltfx_rslt<gltfx_display> display = gltfx_display::open();
    gltfx_rslt<gltfx_window> window = gltfx_window::open(display.value(), gltfx_window_desc{});
    gltfx_rslt<gltfx_gl_context> context =
        gltfx_gl_context::open(window.value(), gltfx_gl_context_desc{});
    gltfx_renderer_2d_desc desc{};
    desc.curve_max_error_pixels = 0.5;
    gltfx_rslt<gltfx_renderer_2d> made = gltfx_renderer_2d::open(context.value(), desc);
    return std::move(made.value());
}

// An atlas opened on `renderer` through the public handle, as an application makes one.
gltfx_texture_atlas opened_atlas(gltfx_renderer_2d &renderer) {
    const gltfx_texture_atlas_desc desc{.width = 32, .height = 32};
    gltfx_rslt<gltfx_texture_atlas> made = gltfx_texture_atlas::open(renderer, desc);
    return std::move(made.value());
}

// A quad that is valid and not degenerate: the facade does not look at its shape.
gltfx_quad_world some_quad() {
    return gltfx_quad_world{{0.0, 0.0}, {4.0, 0.0}, {3.0, 2.0}, {1.0, 2.0}};
}

// A frame whose edges repeat and whose middle is drawn: the frame the G2 case carries.
gltfx_nine_patch repeating_frame() {
    gltfx_nine_patch patch{};
    patch.slices = {4.0, 4.0, 4.0, 4.0};
    patch.border_widths = {4.0, 4.0, 4.0, 4.0};
    patch.repeat_horizontal = gltfx_nine_patch_repeat::repeat;
    patch.repeat_vertical = gltfx_nine_patch_repeat::repeat;
    patch.fill_center = true;
    return patch;
}

// An atlas of 64 x 64 texels with a margin of 2, and no mipmap level, so a cell is the image plus
// the margin on each side: the first 16 x 16 image takes the cell at the origin, the second one
// the cell at (20, 0), so its image starts at (22, 2) (texture_atlas.hpp, THE CELL; allocator
// shelves, atlas_allocator.hpp:15-22).
gltfx_texture_atlas opened_atlas_64(gltfx_renderer_2d &renderer) {
    const gltfx_texture_atlas_desc desc{
        .width = 64, .height = 64, .margin_pixels = 2, .mipmap_levels = 0};
    gltfx_rslt<gltfx_texture_atlas> made = gltfx_texture_atlas::open(renderer, desc);
    return std::move(made.value());
}

// The pixels of a 16 x 16 image: the facade does not read them, the texture update is a fake.
std::vector<std::byte> image_bytes_16() {
    return std::vector<std::byte>(static_cast<std::size_t>(16U) * 16U * 4U, std::byte{128});
}

gltfx_image_view view_of_16(const std::vector<std::byte> &bytes) {
    return gltfx_image_view{.pixels = std::span<const std::byte>(bytes),
                            .width = 16,
                            .height = 16,
                            .bytes_per_row = 64,
                            .pixel_format = gltfx_pixel_format::rgba8_srgb_straight};
}

} // namespace

// The fakes of the frame machine, and of the chain and the atlas interior that the recompiled
// facades forward to. The renderer's own methods (create, destroy, the frame) are not reached here
// except as these fakes define them.
namespace glintfx {

gltfx_rslt<gltfx_display> gltfx_display::open() noexcept {
    return gltfx_rslt<gltfx_display>::ok(gltfx_display(nullptr));
}
gltfx_display::gltfx_display(gltfx_display &&other) noexcept : m_impl(other.m_impl) {}
gltfx_display &gltfx_display::operator=(gltfx_display &&other) noexcept {
    m_impl = other.m_impl;
    return *this;
}
gltfx_display::~gltfx_display() { ++handles_given_back; }

gltfx_rslt<gltfx_window> gltfx_window::open(gltfx_display &, const gltfx_window_desc &) noexcept {
    return gltfx_rslt<gltfx_window>::ok(gltfx_window(nullptr));
}
gltfx_window::gltfx_window(gltfx_window &&other) noexcept : m_impl(other.m_impl) {}
gltfx_window &gltfx_window::operator=(gltfx_window &&other) noexcept {
    m_impl = other.m_impl;
    return *this;
}
gltfx_window::~gltfx_window() { ++handles_given_back; }

gltfx_rslt<gltfx_gl_context> gltfx_gl_context::open(gltfx_window &,
                                                    const gltfx_gl_context_desc &) noexcept {
    return gltfx_rslt<gltfx_gl_context>::ok(gltfx_gl_context(nullptr));
}
gltfx_gl_context::gltfx_gl_context(gltfx_gl_context &&other) noexcept : m_impl(other.m_impl) {}
gltfx_gl_context &gltfx_gl_context::operator=(gltfx_gl_context &&other) noexcept {
    m_impl = other.m_impl;
    return *this;
}
gltfx_gl_context::~gltfx_gl_context() { ++handles_given_back; }

bool gltfx_gl_context::is_open() const noexcept { return context_is_open; }

gltfx_rslt<std::int64_t> gltfx_gl_context::option(gltfx_gfx_option) const noexcept {
    return gltfx_rslt<std::int64_t>::ok(0);
}

gl_context_impl *gl_context_internal_access::get(gltfx_gl_context &) noexcept { return nullptr; }

gltfx_rslt<void> gl_context_interior_make_current(void *) noexcept {
    return gltfx_rslt<void>::ok();
}

std::pair<std::uint32_t, std::uint32_t> gl_context_interior_surface_size(const void *) noexcept {
    return {0U, 0U};
}

void *gl_context_interior_resolve(void *, const char *) noexcept { return nullptr; }

namespace render {

gltfx_rslt<gl_function_table> load_gl_functions(gl_context_proc_address_fn, void *) noexcept {
    return gltfx_rslt<gl_function_table>::ok(gl_function_table{});
}

} // namespace render

namespace draw2d {

gltfx_err gl_load_refusal(const gltfx_err &loader_error) noexcept { return loader_error; }

// The fake frees the record it is given, as the real release does after its GL delete: a record
// this fake never frees is a leak in every case that makes an atlas (LeakSanitizer, facade test).
void release_texture_object(texture_2d_impl *texture) noexcept {
    // The owner takes the record here: unique_ptr needs a non-const pointee, so the signature stays
    // the one the real release links against, and the deleter is the same delete expression.
    const std::unique_ptr<texture_2d_impl> owned{texture};
}

// The texture update is not reached by the atlas facade's open() or by its draw calls.
gltfx_rslt<void> update_texture_object(texture_2d_impl &, const texel_rect &,
                                       const gltfx_image_view &, const batch_allocator &) noexcept {
    return gltfx_rslt<void>::ok();
}

} // namespace draw2d

gltfx_rslt<renderer_2d_impl *> renderer_2d_impl::create(const renderer_2d_host &,
                                                        const render::gl_function_table &,
                                                        const renderer_2d_options &) noexcept {
    return gltfx_rslt<renderer_2d_impl *>::ok(&nothing.interior);
}

void renderer_2d_impl::destroy(renderer_2d_impl *) noexcept {}

// The rest of the frame machine is not reached by the atlas facade; each member the recompiled
// facade forwards to is still defined, so that nothing real of renderer_2d_impl is pulled in.
void renderer_2d_impl::begin_frame(const gltfx_frame_2d_desc &) noexcept {}
void renderer_2d_impl::begin_batch() noexcept {}
void renderer_2d_impl::begin_batch(const gltfx_transform &) noexcept {}
void renderer_2d_impl::fill_rect(const gltfx_rect_world &, gltfx_rgba, gltfx_draw_layer) noexcept {}
void renderer_2d_impl::fill_quad(const gltfx_quad_world &, gltfx_rgba, gltfx_draw_layer) noexcept {}
void renderer_2d_impl::flush() noexcept {}
gltfx_rslt<gltfx_frame_2d_report> renderer_2d_impl::finish_frame() noexcept {
    return gltfx_rslt<gltfx_frame_2d_report>::err(gltfx_err(gltfx_err_code::unsupported));
}
gltfx_frame_2d_report renderer_2d_impl::last_frame_report() const noexcept { return {}; }

namespace {
// The GL of the atlas's blank texture: the nine calls texture_atlas_test fakes, so that the REAL
// make_texture_atlas() opens an atlas over this seam (the cells and the allocator are real).
int atlas_gl_next_name = 1;
int atlas_owner_token = 0;
gltfx_rslt<void> atlas_make_current(void *) noexcept { return gltfx_rslt<void>::ok(); }
GLenum GLINTFX_GL_APIENTRY f_atlas_get_error() { return 0; }
void GLINTFX_GL_APIENTRY f_atlas_get_integer(GLenum, GLint *data) {
    if (data != nullptr) {
        *data = 8192;
    }
}
void GLINTFX_GL_APIENTRY f_atlas_two(GLenum, GLuint) {}
void GLINTFX_GL_APIENTRY f_atlas_pixel_store(GLenum, GLint) {}
void GLINTFX_GL_APIENTRY f_atlas_active_texture(GLenum) {}
void GLINTFX_GL_APIENTRY f_atlas_gen_textures(GLsizei n, GLuint *names) {
    for (GLsizei i = 0; i < n; ++i) {
        names[i] = static_cast<GLuint>(atlas_gl_next_name++);
    }
}
void GLINTFX_GL_APIENTRY f_atlas_delete_textures(GLsizei, const GLuint *) {}
void GLINTFX_GL_APIENTRY f_atlas_tex_parameter(GLenum, GLenum, GLint) {}
void GLINTFX_GL_APIENTRY f_atlas_tex_image(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum,
                                           GLenum, const void *) {}
void GLINTFX_GL_APIENTRY f_atlas_tex_sub_image(GLenum, GLint, GLint, GLint, GLsizei, GLsizei,
                                               GLenum, GLenum, const void *) {}
render::gl_function_table atlas_gl_table() {
    render::gl_function_table t;
    t.glGetError = &f_atlas_get_error;
    t.glGetIntegerv = &f_atlas_get_integer;
    t.glBindBuffer = &f_atlas_two;
    t.glPixelStorei = &f_atlas_pixel_store;
    t.glActiveTexture = &f_atlas_active_texture;
    t.glGenTextures = &f_atlas_gen_textures;
    t.glDeleteTextures = &f_atlas_delete_textures;
    t.glBindTexture = &f_atlas_two;
    t.glTexParameteri = &f_atlas_tex_parameter;
    t.glTexImage2D = &f_atlas_tex_image;
    t.glTexSubImage2D = &f_atlas_tex_sub_image;
    return t;
}
const render::gl_function_table k_atlas_table = atlas_gl_table();

} // namespace

draw2d::texture_gl_access renderer_2d_impl::texture_access() noexcept {
    return draw2d::texture_gl_access{nullptr, &atlas_make_current, &k_atlas_table,
                                     &atlas_owner_token};
}

// The frame machine: each call it is given is recorded, and nothing else happens.
void renderer_2d_impl::draw_atlas_quad(const draw2d::atlas_quad_call &call,
                                       const gltfx_quad_world &, gltfx_draw_layer) noexcept {
    ++quad_seen.calls;
    quad_seen.texture = call.texture;
    quad_seen.receipt = call.receipt;
}

void renderer_2d_impl::draw_atlas_image(const draw2d::atlas_image_call &call,
                                        const gltfx_rect_world &, gltfx_draw_layer) noexcept {
    ++image_seen.calls;
    image_seen.texture = call.texture;
    image_seen.receipt = call.receipt;
}

void renderer_2d_impl::draw_atlas_triangles(const draw2d::atlas_triangles_call &call,
                                            gltfx_draw_layer) noexcept {
    ++triangles_fake.calls;
    triangles_fake.texture = call.texture;
    triangles_fake.receipt = call.receipt;
    triangles_fake.source = call.source;
    triangles_fake.vertices = call.vertices.size();
    triangles_fake.indexed = call.indexed;
}

// The frame machine for draw_atlas_nine_patch(): the call is recorded, nothing else happens.
void renderer_2d_impl::draw_atlas_nine_patch(const draw2d::atlas_nine_patch_call &call,
                                             const gltfx_rect_world &, gltfx_draw_layer) noexcept {
    ++nine_fake.calls;
    nine_fake.texture = call.texture;
    nine_fake.receipt = call.receipt;
    nine_fake.region = call.paint.region.source;
    nine_fake.mirror = call.paint.region.mirror;
    nine_fake.patch = call.paint.patch;
}

} // namespace glintfx

// A2 Emenda 1 (c1): a moved-from atlas, drawn as a quad through the public handle, reaches the
// frame machine ONCE, with a null texture and the reason texture_not_open of its receipt.
GLINTFX_TEST(renderer_2d_facade_atlas_a_moved_atlas_quad_is_handed_on_once_as_texture_not_open) {
    reset();
    gltfx_renderer_2d renderer = opened_renderer();
    gltfx_texture_atlas source = opened_atlas(renderer);
    gltfx_texture_atlas target = std::move(source);
    // The moved-from handle is read on purpose: its state is the promise under test.
    // NOLINTBEGIN(bugprone-use-after-move,clang-analyzer-cplusplus.Move) reason: see above
    // cppcheck-suppress accessMoved ; reason: see above
    renderer.draw_atlas_quad(source, gltfx_atlas_paint{}, some_quad(), gltfx_draw_layer{});
    // NOLINTEND(bugprone-use-after-move,clang-analyzer-cplusplus.Move) reason: closes the block
    GLINTFX_CHECK_EQ(quad_seen.calls, 1);
    GLINTFX_CHECK(quad_seen.texture == nullptr);
    GLINTFX_CHECK(quad_seen.receipt == gltfx_draw_2d_refusal::texture_not_open);
    static_cast<void>(target);
}

// A2 Emenda 1 (c1), for draw_atlas_image(): the same facade, the same reason, once.
GLINTFX_TEST(renderer_2d_facade_atlas_a_moved_atlas_image_is_handed_on_once_as_texture_not_open) {
    reset();
    gltfx_renderer_2d renderer = opened_renderer();
    gltfx_texture_atlas source = opened_atlas(renderer);
    gltfx_texture_atlas target = std::move(source);
    // NOLINTBEGIN(bugprone-use-after-move,clang-analyzer-cplusplus.Move) reason: see above
    // cppcheck-suppress accessMoved ; reason: see above
    renderer.draw_atlas_image(source, gltfx_atlas_paint{}, gltfx_rect_world{{0.0, 0.0}, {1.0, 1.0}},
                              gltfx_draw_layer{});
    // NOLINTEND(bugprone-use-after-move,clang-analyzer-cplusplus.Move) reason: closes the block
    GLINTFX_CHECK_EQ(image_seen.calls, 1);
    GLINTFX_CHECK(image_seen.texture == nullptr);
    GLINTFX_CHECK(image_seen.receipt == gltfx_draw_2d_refusal::texture_not_open);
    static_cast<void>(target);
}

// A3, the facade: a moved-from atlas hands on the plain and the indexed call once each, as
// texture_not_open, with no texture.
GLINTFX_TEST(
    renderer_2d_facade_atlas_a_moved_atlas_triangles_are_handed_on_once_as_texture_not_open) {
    reset();
    gltfx_renderer_2d renderer = opened_renderer();
    gltfx_texture_atlas source = opened_atlas(renderer);
    gltfx_texture_atlas target = std::move(source);
    // NOLINTBEGIN(bugprone-use-after-move,clang-analyzer-cplusplus.Move) reason: see above
    // cppcheck-suppress accessMoved ; reason: see above
    renderer.fill_atlas_triangles(source, glintfx::gltfx_atlas_triangles{}, gltfx_draw_layer{});
    // NOLINTEND(bugprone-use-after-move,clang-analyzer-cplusplus.Move) reason: closes the block
    GLINTFX_CHECK_EQ(triangles_fake.calls, 1);
    GLINTFX_CHECK(triangles_fake.texture == nullptr);
    GLINTFX_CHECK(triangles_fake.receipt == gltfx_draw_2d_refusal::texture_not_open);
    GLINTFX_CHECK(!triangles_fake.indexed);
    static_cast<void>(target);
}

// G2 and DEVE 4 (renderer_2d_facade_atlas_test, the seam): draw_atlas_nine_patch() hands the frame
// machine the region that region_of(slot) gives for the slot, the one that starts at (22, 2) in a
// cell that is not at the origin, with the mirror the caller chose, for each of the four mirrors,
// and the frame and the texture of the atlas. The region is read through the receipt at the call.
GLINTFX_TEST(renderer_2d_facade_atlas_nine_patch_takes_the_region_of_its_slot_and_its_mirror) {
    reset();
    gltfx_renderer_2d renderer = opened_renderer();
    gltfx_texture_atlas atlas = opened_atlas_64(renderer);
    const std::vector<std::byte> bytes = image_bytes_16();
    const gltfx_image_view view = view_of_16(bytes);
    static_cast<void>(atlas.add_image(view));
    gltfx_rslt<gltfx_atlas_slot> second_made = atlas.add_image(view);
    GLINTFX_CHECK(second_made.has_value());
    const gltfx_atlas_slot second = second_made.value();
    gltfx_rslt<glintfx::gltfx_rect_texel> where = atlas.region_of(second);
    GLINTFX_CHECK(where.has_value());
    GLINTFX_CHECK(where.value().corner.x == 22.0);
    GLINTFX_CHECK(where.value().corner.y == 2.0);
    GLINTFX_CHECK(where.value().size.x == 16.0);
    GLINTFX_CHECK(where.value().size.y == 16.0);
    const glintfx::gltfx_nine_patch patch = repeating_frame();
    const glintfx::gltfx_texture_mirror mirrors[] = {
        glintfx::gltfx_texture_mirror::none, glintfx::gltfx_texture_mirror::flip_left_right,
        glintfx::gltfx_texture_mirror::flip_top_bottom,
        glintfx::gltfx_texture_mirror::flip_left_right_and_top_bottom};
    int expected_calls = 0;
    for (const glintfx::gltfx_texture_mirror mirror : mirrors) {
        ++expected_calls;
        glintfx::gltfx_atlas_nine_patch_paint paint{};
        paint.slot = second;
        paint.mirror = mirror;
        paint.patch = patch;
        renderer.draw_atlas_nine_patch(atlas, paint, gltfx_rect_world{{100.0, 200.0}, {64.0, 48.0}},
                                       gltfx_draw_layer{});
        GLINTFX_CHECK_EQ(nine_fake.calls, expected_calls);
        GLINTFX_CHECK(nine_fake.texture != nullptr);
        GLINTFX_CHECK(nine_fake.receipt == gltfx_draw_2d_refusal::none);
        GLINTFX_CHECK(nine_fake.region.corner.x == where.value().corner.x);
        GLINTFX_CHECK(nine_fake.region.corner.y == where.value().corner.y);
        GLINTFX_CHECK(nine_fake.region.size.x == where.value().size.x);
        GLINTFX_CHECK(nine_fake.region.size.y == where.value().size.y);
        GLINTFX_CHECK(nine_fake.mirror == mirror);
        GLINTFX_CHECK(nine_fake.patch.repeat_horizontal ==
                      glintfx::gltfx_nine_patch_repeat::repeat);
        GLINTFX_CHECK(nine_fake.patch.repeat_vertical == glintfx::gltfx_nine_patch_repeat::repeat);
        GLINTFX_CHECK(nine_fake.patch.fill_center);
    }
}
