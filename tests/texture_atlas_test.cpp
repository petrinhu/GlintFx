// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

#include <glintfx/core/atlas_allocator.hpp>
#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/core/image_view.hpp>
#include <glintfx/draw2d/frame_2d_report.hpp>
#include <glintfx/draw2d/texture_2d_desc.hpp>
#include <glintfx/draw2d/texture_atlas.hpp>

#include "core/atlas_memory.hpp"
#include "draw2d/pod_buffer.hpp"
#include "draw2d/texture_2d_impl.hpp"
#include "draw2d/texture_atlas_impl.hpp"
#include "draw2d/texture_upload.hpp"

#include "harness/check.hpp"
#include "harness/compiler_noinline.hpp"
#include "harness/test_registry.hpp"

// texture_atlas_test.cpp - R2D-TEXTURE, fatia T6-B1 (draw2d/texture_atlas_impl.hpp; GODS_LAWS.md
// GL-17, GL-20, GL-22). The texture atlas against a FAKE context and a table of FAKE GL functions
// that keep what the code asked of the card (the shape of texture_update_test): the block of zeros
// the texture is written from, and every glTexSubImage2D with its rectangle and its bytes. The
// interior, the allocator's interior and the making and writing of a texture are compiled a second
// time into this test (tests/CMakeLists.txt). Every place and every texel expected is a literal
// worked out by hand from texture_atlas.hpp and core/atlas_allocator.hpp (HOW A RECTANGLE IS
// PLACED), never read back from the program. Opaque straight-sRGB texels are stored as they come
// (alpha 1 multiplies nothing), so the bytes the card receives are the image's bytes, extruded.
//
// A DECLARED DOWNGRADE (GODS_LAWS.md GL-09): no window, no driver; the atlas on a real context is
// the cells of draw2d_texture_parity_test.

using glintfx::gltfx_atlas_slot;
using glintfx::gltfx_draw_2d_refusal;
using glintfx::gltfx_err_code;
using glintfx::gltfx_image_view;
using glintfx::gltfx_pixel_format;
using glintfx::gltfx_rect_texel;
using glintfx::gltfx_rslt;
using glintfx::gltfx_texture_atlas_desc;
using glintfx::gltfx_texture_filter;
using glintfx::texture_2d_impl;
using glintfx::texture_atlas_impl;
using glintfx::draw2d::add_image_to_atlas;
using glintfx::draw2d::atlas_receipt_read;
using glintfx::draw2d::batch_allocator;
using glintfx::draw2d::destroy_texture_atlas;
using glintfx::draw2d::make_texture_atlas;
using glintfx::draw2d::read_atlas_receipt;
using glintfx::draw2d::region_in_atlas;
using glintfx::draw2d::release_from_texture_atlas;
using glintfx::draw2d::texture_atlas_made;
using glintfx::draw2d::texture_gl_access;
using glintfx::render::gl_function_table;
using glintfx::render::GLenum;
using glintfx::render::GLint;
using glintfx::render::GLsizei;
using glintfx::render::GLuint;

namespace {

// gl.xml
constexpr GLenum k_texture_2d = 0x0DE1;
constexpr GLenum k_max_texture_size = 0x0D33;
constexpr GLenum k_out_of_memory = 0x0505;

// One glTexSubImage2D of level 0 as the card received it (the atlas below has no reduced level
// where the bytes are read).
struct sub_upload {
    GLint level = -1;
    GLint x = -1;
    GLint y = -1;
    GLsizei width = 0;
    GLsizei height = 0;
    std::vector<unsigned char> bytes;
};

// One level as the fake card received it: the glTexImage2D that made it, and what the rectangles of
// glTexSubImage2D wrote into it, texel by texel.
struct level_record {
    GLint level = -1;
    GLsizei width = 0;
    GLsizei height = 0;
    bool blank = false;    // made with no pixels
    std::vector<int> hits; // per texel: how many rectangles covered it
    int bad_rects = 0;     // rectangles that leave the level, or carry no bytes
    int nonzero_bytes = 0; // bytes written that are not zero
};

struct fake_card {
    int gl_calls = 0;
    std::vector<GLenum> error_queue;
    GLenum error_after_sub_upload = 0;
    GLuint next_name = 40;
    std::vector<sub_upload> sub_uploads;
    std::vector<unsigned char> uploaded; // the bytes of every glTexImage2D with pixels
    std::vector<level_record> levels;    // by level number
    int unplaced_rects = 0;              // rectangles written to a level the card does not have
};
// T6B-OPNEW-PONTO-CEGO: what open() asks of operator new, counted by this file's operator new below
// (note_measured). The fake card asks for memory of its own (its vectors of rectangles and bytes),
// so each fake GL function pauses the count for its own length: the count is the code's and not the
// fake's.
std::atomic<int> g_fake_pauses{0};
std::atomic<bool> g_measuring{false};
std::atomic<std::size_t> g_measured_news{0};
std::atomic<std::size_t> g_measured_largest{0};

void note_measured(std::size_t size) noexcept {
    if (!g_measuring.load() || g_fake_pauses.load() != 0) {
        return;
    }
    ++g_measured_news;
    std::size_t largest = g_measured_largest.load();
    while (size > largest && !g_measured_largest.compare_exchange_weak(largest, size)) {
    }
}

struct fake_gl_pause {
    fake_gl_pause() noexcept { ++g_fake_pauses; }
    ~fake_gl_pause() { --g_fake_pauses; }
};

fake_card card;

struct fake_context {
    bool fail = false;
    int current_calls = 0;
};
fake_context context;

int owner_token = 0;

void reset() {
    card = fake_card{};
    context = fake_context{};
}

glintfx::gltfx_rslt<void> fake_make_current(void *) noexcept {
    const fake_gl_pause pause_card;
    ++context.current_calls;
    if (context.fail) {
        return gltfx_rslt<void>::err(
            glintfx::gltfx_err(gltfx_err_code::platform_failure).with_rejected_value("context"));
    }
    return gltfx_rslt<void>::ok();
}

GLenum GLINTFX_GL_APIENTRY f_get_error() {
    const fake_gl_pause pause_card;
    ++card.gl_calls;
    if (card.error_queue.empty()) {
        return 0;
    }
    const GLenum first = card.error_queue.front();
    card.error_queue.erase(card.error_queue.begin());
    return first;
}
void GLINTFX_GL_APIENTRY f_get_integer(GLenum pname, GLint *data) {
    const fake_gl_pause pause_card;
    ++card.gl_calls;
    *data = pname == k_max_texture_size ? 4096 : 0;
}
void GLINTFX_GL_APIENTRY f_any_two(GLenum, GLuint) {
    const fake_gl_pause pause_card;
    ++card.gl_calls;
}
void GLINTFX_GL_APIENTRY f_pixel_store(GLenum, GLint) {
    const fake_gl_pause pause_card;
    ++card.gl_calls;
}
void GLINTFX_GL_APIENTRY f_active_texture(GLenum) {
    const fake_gl_pause pause_card;
    ++card.gl_calls;
}
void GLINTFX_GL_APIENTRY f_gen_textures(GLsizei n, GLuint *names) {
    const fake_gl_pause pause_card;
    ++card.gl_calls;
    for (GLsizei i = 0; i < n; ++i) {
        names[i] = card.next_name++;
    }
}
void GLINTFX_GL_APIENTRY f_delete_textures(GLsizei, const GLuint *) {
    const fake_gl_pause pause_card;
    ++card.gl_calls;
}
void GLINTFX_GL_APIENTRY f_tex_parameter(GLenum, GLenum, GLint) {
    const fake_gl_pause pause_card;
    ++card.gl_calls;
}
void GLINTFX_GL_APIENTRY f_tex_image(GLenum, GLint level, GLint, GLsizei width, GLsizei height,
                                     GLint, GLenum, GLenum, const void *pixels) {
    const fake_gl_pause pause_card;
    ++card.gl_calls;
    if (level >= 0) {
        const auto index = static_cast<std::size_t>(level);
        if (card.levels.size() <= index) {
            card.levels.resize(index + 1);
        }
        card.levels[index] = level_record{
            .level = level,
            .width = width,
            .height = height,
            .blank = pixels == nullptr,
            .hits = std::vector<int>(static_cast<std::size_t>(width) * height, 0),
        };
    }
    if (pixels != nullptr) {
        const auto *first = static_cast<const unsigned char *>(pixels);
        card.uploaded.insert(card.uploaded.end(), first,
                             first + static_cast<std::size_t>(width) * height * 4);
    }
}

// Marks the texels of one rectangle in its level; a rectangle that leaves the level, or has no
// bytes, is counted as bad, and the bytes that are not zero are counted.
void mark_rect(level_record &level, const GLint x, const GLint y, const GLsizei width,
               const GLsizei height, const void *pixels) {
    if (x < 0 || y < 0 || x + width > level.width || y + height > level.height ||
        pixels == nullptr) {
        ++level.bad_rects;
        return;
    }
    const auto *bytes = static_cast<const unsigned char *>(pixels);
    for (GLsizei row = 0; row < height; ++row) {
        for (GLsizei column = 0; column < width; ++column) {
            const auto texel = static_cast<std::size_t>(y + row) * level.width + (x + column);
            ++level.hits[texel];
            const std::size_t first_byte = (static_cast<std::size_t>(row) * width + column) * 4;
            for (std::size_t byte = 0; byte < 4; ++byte) {
                level.nonzero_bytes += bytes[first_byte + byte] != 0 ? 1 : 0;
            }
        }
    }
}

void GLINTFX_GL_APIENTRY f_tex_sub_image(GLenum target, GLint level, GLint x, GLint y,
                                         GLsizei width, GLsizei height, GLenum, GLenum,
                                         const void *pixels) {
    const fake_gl_pause pause_card;
    ++card.gl_calls;
    if (target != k_texture_2d) {
        return;
    }
    sub_upload sent{level, x, y, width, height, {}};
    if (pixels != nullptr) {
        const auto *first = static_cast<const unsigned char *>(pixels);
        sent.bytes.assign(first, first + static_cast<std::size_t>(width) * height * 4);
    }
    card.sub_uploads.push_back(std::move(sent));
    if (level < 0 || static_cast<std::size_t>(level) >= card.levels.size()) {
        ++card.unplaced_rects;
    } else {
        mark_rect(card.levels[static_cast<std::size_t>(level)], x, y, width, height, pixels);
    }
    if (card.error_after_sub_upload != 0) {
        card.error_queue.push_back(card.error_after_sub_upload);
    }
}

[[nodiscard]] gl_function_table fake_table() {
    gl_function_table t;
    t.glGetError = &f_get_error;
    t.glGetIntegerv = &f_get_integer;
    t.glBindBuffer = &f_any_two;
    t.glPixelStorei = &f_pixel_store;
    t.glActiveTexture = &f_active_texture;
    t.glGenTextures = &f_gen_textures;
    t.glDeleteTextures = &f_delete_textures;
    t.glBindTexture = &f_any_two;
    t.glTexParameteri = &f_tex_parameter;
    t.glTexImage2D = &f_tex_image;
    t.glTexSubImage2D = &f_tex_sub_image;
    return t;
}
const gl_function_table k_table = fake_table();

[[nodiscard]] texture_gl_access access() {
    return texture_gl_access{&context, &fake_make_current, &k_table, &owner_token};
}

// A memory that answers like realloc until it is told to refuse its n-th request from now, and
// counts what it hands out and takes back.
struct armed_state {
    int requests = 0;
    int refuse_at = 0; // 0: never
    int blocks = 0;    // handed out and not taken back
    // The bytes of each request since arm(), which is how THE COST of texture_atlas.hpp is read.
    std::array<std::size_t, 64> asked{};
};
armed_state armed;

void *armed_reallocate(void *block, std::size_t bytes) noexcept {
    if (static_cast<std::size_t>(armed.requests) < armed.asked.size()) {
        armed.asked[static_cast<std::size_t>(armed.requests)] = bytes;
    }
    ++armed.requests;
    if (armed.refuse_at != 0 && armed.requests == armed.refuse_at) {
        return nullptr;
    }
    void *grown = std::realloc(block, bytes);
    armed.blocks += (block == nullptr && grown != nullptr) ? 1 : 0;
    return grown;
}
void armed_release(void *block) noexcept {
    armed.blocks -= block != nullptr ? 1 : 0;
    std::free(block);
}
constexpr batch_allocator k_armed{&armed_reallocate, &armed_release};

void arm(int refuse_at) {
    armed.requests = 0;
    armed.refuse_at = refuse_at;
    armed.asked.fill(0U);
}

[[nodiscard]] gltfx_texture_atlas_desc desc_of(std::uint32_t side, std::uint32_t margin,
                                               std::uint32_t levels) {
    return gltfx_texture_atlas_desc{.width = side,
                                    .height = side,
                                    .margin_pixels = margin,
                                    .filter = gltfx_texture_filter::nearest,
                                    .mipmap_levels = levels};
}

// An atlas made on the fake card, and given back with its texture at the end of the case.
struct open_atlas {
    texture_atlas_impl *atlas = nullptr;
    texture_2d_impl *texture = nullptr;
    open_atlas(const open_atlas &) = delete;
    open_atlas &operator=(const open_atlas &) = delete;
    explicit open_atlas(const gltfx_texture_atlas_desc &desc) {
        gltfx_rslt<texture_atlas_made> made = make_texture_atlas(access(), desc, k_armed);
        if (made.has_value()) {
            atlas = made.value().atlas;
            texture = made.value().texture;
        }
        // The zero fill of open() is recorded in card.levels; the cases below count only the
        // rectangles of the add_image() they make, so the fill is taken out of their count here.
        card.sub_uploads.clear();
    }
    ~open_atlas() {
        destroy_texture_atlas(atlas);
        delete texture;
    }
};

// An image of opaque texels, texel (x, y) the bytes 10 * x + 1, 10 * y + 2, seed, 255.
struct owned_image {
    std::vector<std::byte> bytes;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
};

[[nodiscard]] owned_image image_of(std::uint32_t width, std::uint32_t height, std::uint8_t seed) {
    std::vector<std::byte> bytes;
    for (std::uint32_t i = 0; i < width * height; ++i) {
        bytes.push_back(static_cast<std::byte>(10U * (i % width) + 1U));
        bytes.push_back(static_cast<std::byte>(10U * (i / width) + 2U));
        bytes.push_back(static_cast<std::byte>(seed));
        bytes.push_back(std::byte{255});
    }
    return owned_image{std::move(bytes), width, height};
}

[[nodiscard]] gltfx_image_view view_of(const owned_image &image) {
    return gltfx_image_view{.pixels = std::span<const std::byte>(image.bytes),
                            .width = image.width,
                            .height = image.height,
                            .bytes_per_row = static_cast<std::size_t>(image.width) * 4,
                            .pixel_format = gltfx_pixel_format::rgba8_srgb_straight};
}

// NOLINTNEXTLINE(misc-const-correctness) reason: it changes the atlas that `a` owns
[[nodiscard]] gltfx_rslt<gltfx_atlas_slot> add(open_atlas &a, const owned_image &image) {
    return add_image_to_atlas(a.atlas, a.texture, view_of(image));
}

template <typename T>
[[nodiscard]] bool refused_as(const gltfx_rslt<T> &got, gltfx_err_code code,
                              std::string_view name) {
    return got.has_error() && got.err().code() == code && got.err().rejected_value() == name;
}

[[nodiscard]] bool rect_is(const gltfx_atlas_slot &slot, const glintfx::gltfx_atlas_rect &want) {
    return slot.rect.x == want.x && slot.rect.y == want.y && slot.rect.width == want.width &&
           slot.rect.height == want.height;
}

[[nodiscard]] bool region_is(const gltfx_rslt<gltfx_rect_texel> &got,
                             const gltfx_rect_texel &want) {
    return got.has_value() && got.value().corner.x == want.corner.x &&
           got.value().corner.y == want.corner.y && got.value().size.x == want.size.x &&
           got.value().size.y == want.size.y;
}

// How many requests for memory one add makes on a fresh atlas; 0 when the add fails.
[[nodiscard]] int requests_of_an_add() {
    open_atlas a(desc_of(32, 1, 0));
    arm(0);
    return add(a, image_of(2, 2, 1)).has_value() ? armed.requests : 0;
}

// One add on a fresh atlas with the memory refusing its n-th request: true when the add is refused
// as out_of_memory and the next add, the memory answering again, takes the place at (0, 0).
[[nodiscard]] bool refused_with_no_cell_taken(int n) {
    open_atlas a(desc_of(32, 1, 0));
    arm(n);
    const gltfx_rslt<gltfx_atlas_slot> failed = add(a, image_of(2, 2, 1));
    arm(0);
    const gltfx_rslt<gltfx_atlas_slot> next = add(a, image_of(2, 2, 1));
    return failed.has_error() && failed.err().code() == gltfx_err_code::out_of_memory &&
           next.has_value() && rect_is(next.value(), {0, 0, 4, 4});
}

// The four bytes of image texel (x, y), as image_of() wrote them.
[[nodiscard]] std::vector<unsigned char> texel(std::uint32_t x, std::uint32_t y,
                                               std::uint8_t seed) {
    return {static_cast<unsigned char>(10U * x + 1U), static_cast<unsigned char>(10U * y + 2U),
            seed, 255};
}

} // namespace

// R2D-TEXTURE T6-B2: this translation unit replaces the global operator new, every form, only to
// COUNT, because "reading a receipt asks for no memory" (renderer_2d.hpp) is a promise about EVERY
// memory, not only the atlas's armed one: a refusal built as a gltfx_err would ask for its context
// here. The same technique, the same forms and the same reason for an atomic counter as
// err_no_alloc_test. TWO DECLARED LIMITS: in a Windows shared build a gltfx_err inside the DLL asks
// the DLL's own operator new, which this count does not see; and under AddressSanitizer the
// override may lose to the sanitizer's own, so the control below is not asserted there (the armed
// allocator and the plain legs still are).
namespace {
std::atomic<std::size_t> g_global_news{0};
#if defined(__SANITIZE_ADDRESS__)
constexpr bool k_global_news_are_counted = false;
#else
constexpr bool k_global_news_are_counted = true;
#endif
} // namespace

// NOLINTBEGIN(misc-new-delete-overloads,cppcoreguidelines-no-malloc) reason: see above
// None of these is inlined: seen through, an operator new is a malloc() next to an operator delete,
// or an operator delete is a free() next to an operator new, and GCC's -Wmismatched-new-delete
// reproves that pair, measured in the Release and in the sanitizer builds.
GLINTFX_TEST_NOINLINE void *operator new(std::size_t size) {
    ++g_global_news;
    note_measured(size);
    void *block = std::malloc(size == 0 ? 1 : size);
    if (block == nullptr) {
        throw std::bad_alloc{};
    }
    return block;
}
GLINTFX_TEST_NOINLINE void *operator new[](std::size_t size) { return ::operator new(size); }
GLINTFX_TEST_NOINLINE void *operator new(std::size_t size, const std::nothrow_t &) noexcept {
    ++g_global_news;
    note_measured(size);
    return std::malloc(size == 0 ? 1 : size);
}
GLINTFX_TEST_NOINLINE void *operator new[](std::size_t size, const std::nothrow_t &tag) noexcept {
    return ::operator new(size, tag);
}
GLINTFX_TEST_NOINLINE void operator delete(void *block) noexcept { std::free(block); }
GLINTFX_TEST_NOINLINE void operator delete(void *block, std::size_t) noexcept { std::free(block); }
GLINTFX_TEST_NOINLINE void operator delete(void *block, const std::nothrow_t &) noexcept {
    std::free(block);
}
GLINTFX_TEST_NOINLINE void operator delete[](void *block) noexcept { std::free(block); }
GLINTFX_TEST_NOINLINE void operator delete[](void *block, std::size_t) noexcept {
    std::free(block);
}
GLINTFX_TEST_NOINLINE void operator delete[](void *block, const std::nothrow_t &) noexcept {
    std::free(block);
}
// NOLINTEND(misc-new-delete-overloads,cppcoreguidelines-no-malloc) reason: see above

namespace {

[[nodiscard]] bool read_is(const atlas_receipt_read &got, gltfx_draw_2d_refusal refusal,
                           const gltfx_rect_texel &region) {
    return got.refusal == refusal && got.region.corner.x == region.corner.x &&
           got.region.corner.y == region.corner.y && got.region.size.x == region.size.x &&
           got.region.size.y == region.size.y;
}

constexpr gltfx_rect_texel k_no_region{};

// An owner number this test never sees handed out: owners are handed out from 1 up, one per
// allocator opened. 4294967295 is handed out only to the 4294967295th allocator opened in the
// process (core/atlas_allocator.hpp, A SLOT IS A RECEIPT); this test opens a few, so it never
// reaches it.
constexpr std::uint32_t k_owner_never_handed_out = 0xFFFFFFFFU;

} // namespace

// T6-B2: a current receipt reads the region of its image, the place worked out by hand: margin 2,
// so the second image of a row of cells of 7 x 7 starts 2 texels into a cell at x = 7, and the same
// value region_of() gives.
GLINTFX_TEST(texture_atlas_a_current_receipt_reads_the_region_of_its_image) {
    reset();
    arm(0);
    open_atlas a(desc_of(64, 2, 0));
    const gltfx_rslt<gltfx_atlas_slot> first = add(a, image_of(3, 3, 1));
    const gltfx_rslt<gltfx_atlas_slot> second = add(a, image_of(3, 2, 2));
    GLINTFX_CHECK(first.has_value() && second.has_value());
    if (!first.has_value() || !second.has_value()) {
        return;
    }
    const gltfx_rect_texel want{{9.0, 2.0}, {3.0, 2.0}};
    GLINTFX_CHECK(
        read_is(read_atlas_receipt(a.atlas, second.value()), gltfx_draw_2d_refusal::none, want));
    GLINTFX_CHECK(region_is(glintfx::draw2d::region_in_atlas(a.atlas, second.value()), want));
    GLINTFX_CHECK(read_is(read_atlas_receipt(a.atlas, first.value()), gltfx_draw_2d_refusal::none,
                          gltfx_rect_texel{{2.0, 2.0}, {3.0, 3.0}}));
}

// T6-B2: each receipt that is not current reads its reason and an empty region, in the order of
// region_of(): an owner of 0 is stale (never handed out); another atlas's owner is another
// atlas's; with this atlas's owner, the slot table says, field by field.
GLINTFX_TEST(texture_atlas_a_receipt_not_current_reads_its_reason_and_no_region) {
    reset();
    arm(0);
    open_atlas a(desc_of(64, 1, 0));
    open_atlas other(desc_of(64, 1, 0));
    const gltfx_rslt<gltfx_atlas_slot> taken = add(a, image_of(4, 4, 1));
    const gltfx_rslt<gltfx_atlas_slot> foreign = add(other, image_of(4, 4, 2));
    GLINTFX_CHECK(taken.has_value() && foreign.has_value());
    if (!taken.has_value() || !foreign.has_value()) {
        return;
    }
    using enum gltfx_draw_2d_refusal;
    const auto reads = [&](const gltfx_atlas_slot &slot, gltfx_draw_2d_refusal why) {
        return read_is(read_atlas_receipt(a.atlas, slot), why, k_no_region);
    };
    GLINTFX_CHECK(reads(foreign.value(), region_other_atlas));
    GLINTFX_CHECK(reads(gltfx_atlas_slot{}, stale_region));
    gltfx_atlas_slot changed = taken.value();
    changed.rect.width += 1U;
    GLINTFX_CHECK(reads(changed, stale_region));
    changed = taken.value();
    changed.generation += 1U;
    GLINTFX_CHECK(reads(changed, stale_region));
    changed = taken.value();
    changed.id += 1U;
    GLINTFX_CHECK(reads(changed, stale_region));
    changed = taken.value();
    changed.owner = 0U;
    GLINTFX_CHECK(reads(changed, stale_region));
    GLINTFX_CHECK(
        read_is(read_atlas_receipt(nullptr, taken.value()), texture_not_open, k_no_region));
    GLINTFX_CHECK(glintfx::draw2d::release_from_texture_atlas(a.atlas, taken.value()).has_value());
    GLINTFX_CHECK(reads(taken.value(), stale_region));
}

// T6-B2: reading a receipt, the owner is read first (texture_atlas.hpp, THE RECEIPT). An owner of
// 0 is stale. An owner other than 0 that is not this atlas's reads as another atlas's, whatever the
// other fields say; with this atlas's owner, the slot table decides. The receipt of `other` is the
// one of `a` with only its owner changed (the same cell, number and generation): only the owner
// tells the two apart.
GLINTFX_TEST(texture_atlas_reading_a_receipt_reads_its_owner_first) {
    reset();
    arm(0);
    open_atlas a(desc_of(64, 1, 0));
    open_atlas other(desc_of(64, 1, 0));
    const gltfx_rslt<gltfx_atlas_slot> taken = add(a, image_of(4, 4, 1));
    const gltfx_rslt<gltfx_atlas_slot> foreign = add(other, image_of(4, 4, 2));
    GLINTFX_CHECK(taken.has_value() && foreign.has_value());
    if (!taken.has_value() || !foreign.has_value()) {
        return;
    }
    using enum gltfx_draw_2d_refusal;
    GLINTFX_CHECK(rect_is(foreign.value(), taken.value().rect) &&
                  foreign.value().id == taken.value().id &&
                  foreign.value().generation == taken.value().generation);
    gltfx_atlas_slot changed = taken.value();
    changed.owner = foreign.value().owner;
    GLINTFX_CHECK(read_is(read_atlas_receipt(a.atlas, changed), region_other_atlas, k_no_region));
    changed.owner = k_owner_never_handed_out;
    GLINTFX_CHECK(read_is(read_atlas_receipt(a.atlas, changed), region_other_atlas, k_no_region));
    // A receipt of `other` with its rect changed is still `other`'s: the owner comes first.
    changed = foreign.value();
    changed.rect.width += 1U;
    GLINTFX_CHECK(read_is(read_atlas_receipt(a.atlas, changed), region_other_atlas, k_no_region));
    GLINTFX_CHECK(refused_as(glintfx::draw2d::region_in_atlas(a.atlas, changed),
                             gltfx_err_code::invalid_argument, "slot_other_allocator"));
    // With this atlas's owner, the four fields of a current receipt are that receipt: margin 1, so
    // the image of 4 x 4 starts 1 texel into the cell at the origin.
    changed = foreign.value();
    changed.owner = taken.value().owner;
    GLINTFX_CHECK(read_is(read_atlas_receipt(a.atlas, changed), none,
                          gltfx_rect_texel{{1.0, 1.0}, {4.0, 4.0}}));
}

// T6-B2: when the number of a released receipt is handed out again, the new receipt reads the new
// image, and the old one stays stale.
GLINTFX_TEST(texture_atlas_a_number_handed_out_again_leaves_the_old_receipt_stale) {
    reset();
    arm(0);
    open_atlas a(desc_of(64, 1, 0));
    const gltfx_rslt<gltfx_atlas_slot> taken = add(a, image_of(4, 4, 1));
    GLINTFX_CHECK(taken.has_value());
    if (!taken.has_value()) {
        return;
    }
    GLINTFX_CHECK(glintfx::draw2d::release_from_texture_atlas(a.atlas, taken.value()).has_value());
    const gltfx_rslt<gltfx_atlas_slot> again = add(a, image_of(2, 2, 3));
    GLINTFX_CHECK(again.has_value());
    if (!again.has_value()) {
        return;
    }
    GLINTFX_CHECK_EQ(again.value().id, taken.value().id); // the number handed out again
    GLINTFX_CHECK(read_is(read_atlas_receipt(a.atlas, taken.value()),
                          gltfx_draw_2d_refusal::stale_region, k_no_region));
    GLINTFX_CHECK(read_is(read_atlas_receipt(a.atlas, again.value()), gltfx_draw_2d_refusal::none,
                          gltfx_rect_texel{{1.0, 1.0}, {2.0, 2.0}}));
}

// T6-B2: reading a receipt asks for no memory, of any kind, whatever it answers: neither the
// atlas's own (armed) nor the global operator new (see above).
GLINTFX_TEST(texture_atlas_reading_a_receipt_asks_for_no_memory) {
    reset();
    arm(0);
    open_atlas a(desc_of(64, 1, 0));
    open_atlas other(desc_of(64, 1, 0));
    const gltfx_rslt<gltfx_atlas_slot> taken = add(a, image_of(4, 4, 1));
    const gltfx_rslt<gltfx_atlas_slot> foreign = add(other, image_of(4, 4, 2));
    GLINTFX_CHECK(taken.has_value() && foreign.has_value());
    if (!taken.has_value() || !foreign.has_value()) {
        return;
    }
    gltfx_atlas_slot changed = taken.value();
    changed.generation += 1U;
    arm(0);
    const std::size_t before = g_global_news.load();
    const std::array<atlas_receipt_read, 5> reads{
        read_atlas_receipt(a.atlas, taken.value()),
        read_atlas_receipt(a.atlas, foreign.value()),
        read_atlas_receipt(a.atlas, gltfx_atlas_slot{}),
        read_atlas_receipt(a.atlas, changed),
        read_atlas_receipt(nullptr, taken.value()),
    };
    const std::size_t after = g_global_news.load();
    GLINTFX_CHECK_EQ(after - before, std::size_t{0});
    GLINTFX_CHECK_EQ(armed.requests, 0);
    GLINTFX_CHECK(reads[0].refusal == gltfx_draw_2d_refusal::none);
    GLINTFX_CHECK(reads[1].refusal == gltfx_draw_2d_refusal::region_other_atlas);
    // The counter does count (the control of this case): a block asked here shows in it. A direct
    // call kept in a volatile, because a compiler may drop a new and a delete it can pair.
    void *volatile asked = ::operator new(16);
    ::operator delete(asked);
    GLINTFX_CHECK(!k_global_news_are_counted || g_global_news.load() > after);
}

GLINTFX_TEST(texture_atlas_open_makes_one_updatable_texture_with_its_levels) {
    reset();
    const open_atlas a(desc_of(16, 4, 2));
    GLINTFX_CHECK(a.atlas != nullptr && a.texture != nullptr);
    GLINTFX_CHECK(a.texture->width == 16U && a.texture->height == 16U);
    GLINTFX_CHECK(a.texture->reduced_levels == 2U && a.texture->updatable);
    GLINTFX_CHECK(a.texture->filter == gltfx_texture_filter::nearest);
    // Levels 0, 1 and 2: 16 x 16, 8 x 8 and 4 x 4 texels, each made with no pixels at all.
    GLINTFX_CHECK(card.levels.size() == 3U);
    GLINTFX_CHECK(card.levels[0].width == 16 && card.levels[0].height == 16 &&
                  card.levels[0].blank);
    GLINTFX_CHECK(card.levels[1].width == 8 && card.levels[1].height == 8 && card.levels[1].blank);
    GLINTFX_CHECK(card.levels[2].width == 4 && card.levels[2].height == 4 && card.levels[2].blank);
    GLINTFX_CHECK(card.uploaded.empty());
}

// The atlas of 256 x 128 texels with two reduced levels: its levels are 256 x 128, 128 x 64 and
// 64 x 32, and its kept copy is (32768 + 8192 + 2048) texels, 43008 texels, 172032 bytes.
[[nodiscard]] static gltfx_texture_atlas_desc desc_256_by_128_two_levels() {
    return gltfx_texture_atlas_desc{.width = 256,
                                    .height = 128,
                                    .margin_pixels = 4,
                                    .filter = gltfx_texture_filter::nearest,
                                    .mipmap_levels = 2};
}

namespace {

// The bytes alive at once, over BOTH allocators of open(): the batch one (the interior, the block
// of zeros, the kept copy) and the cell one (the cell tables, default_atlas_memory()'s place). A
// fixed table of the blocks alive, by address, so that counting asks for nothing; the peak is the
// largest sum of the blocks alive together.
struct live_block {
    bool used = false;
    std::uintptr_t address = 0;
    std::size_t bytes = 0;
};
struct live_bytes_probe {
    std::array<live_block, 16> blocks{};
    std::size_t now = 0;
    std::size_t peak = 0;
};
live_bytes_probe probe;

// Takes the block at `address` off the table; the bytes it held, or 0 when it is not there.
std::size_t probe_untrack(std::uintptr_t address) noexcept {
    for (live_block &entry : probe.blocks) {
        if (entry.used && entry.address == address) {
            probe.now -= entry.bytes;
            const std::size_t bytes = entry.bytes;
            entry = live_block{};
            return bytes;
        }
    }
    return 0;
}

void probe_track(std::uintptr_t address, std::size_t bytes) noexcept {
    for (live_block &entry : probe.blocks) {
        if (!entry.used) {
            entry = live_block{true, address, bytes};
            probe.now += bytes;
            probe.peak = probe.now > probe.peak ? probe.now : probe.peak;
            return;
        }
    }
}

// The addresses are copied out before the call: a block that realloc may have moved is never read
// again through the old pointer, only compared and put back in the table when the call fails.
void *probe_reallocate(void *block, std::size_t bytes) noexcept {
    const auto before = reinterpret_cast<std::uintptr_t>(block);
    const std::size_t old_bytes = probe_untrack(before);
    void *grown = std::realloc(block, bytes);
    if (grown == nullptr) {
        probe_track(before, old_bytes);
        return nullptr;
    }
    probe_track(reinterpret_cast<std::uintptr_t>(grown), bytes);
    return grown;
}

void probe_release(void *block) noexcept {
    probe_untrack(reinterpret_cast<std::uintptr_t>(block));
    std::free(block);
}

constexpr batch_allocator k_probe_batch{&probe_reallocate, &probe_release};
constexpr glintfx::atlas_memory k_probe_cells{&probe_reallocate, &probe_release};

// What open() takes, measured: the peak of bytes alive at once over both allocators, and what was
// still alive after the atlas was given back (0 when nothing leaks). operator new is not in this
// peak: it is counted apart, by record_open_requests, with the fake card paused, so that the fake's
// own requests are not measured as the code's.
struct open_peak {
    std::size_t peak = 0;
    std::size_t left_alive = 0;
    bool made = false;
};

[[nodiscard]] open_peak measure_open(const gltfx_texture_atlas_desc &desc) {
    reset();
    probe = live_bytes_probe{};
    gltfx_rslt<texture_atlas_made> made = glintfx::draw2d::make_texture_atlas_with_cells(
        access(), desc, k_probe_batch, k_probe_cells);
    open_peak result;
    result.peak = probe.peak;
    result.made = made.has_value();
    if (made.has_value()) {
        destroy_texture_atlas(made.value().atlas);
        delete made.value().texture;
    }
    result.left_alive = probe.now;
    return result;
}

// What open() asks of operator new, over the make call only: the count of requests, the largest
// one, and whether the atlas was made. The fake card is paused (fake_gl_pause); access() is built
// before the count.
struct open_requests {
    std::size_t news = 0;
    std::size_t largest = 0;
    bool made = false;
};

[[nodiscard]] open_requests record_open_requests(const gltfx_texture_atlas_desc &desc) {
    reset();
    const texture_gl_access gl = access();
    g_measured_news = 0;
    g_measured_largest = 0;
    g_measuring = true;
    gltfx_rslt<texture_atlas_made> made =
        glintfx::draw2d::make_texture_atlas_with_cells(gl, desc, k_probe_batch, k_probe_cells);
    g_measuring = false;
    open_requests result{g_measured_news.load(), g_measured_largest.load(), made.has_value()};
    if (made.has_value()) {
        destroy_texture_atlas(made.value().atlas);
        delete made.value().texture;
    }
    return result;
}

} // namespace

// The peak of open() without levels: the block of zeros, 65536 bytes, and the interior and the cell
// tables, which are small; the bound is the block plus 4096 bytes for them.
GLINTFX_TEST(texture_atlas_open_peak_without_levels_is_the_block_and_the_tables) {
    const open_peak got = measure_open(desc_of(1024, 1, 0));
    GLINTFX_CHECK(got.made && got.left_alive == 0U);
    GLINTFX_CHECK(got.peak >= 65536U && got.peak <= 65536U + 4096U);
    const open_requests asked = record_open_requests(desc_of(1024, 1, 0));
    GLINTFX_CHECK(asked.made);
    // The floor: the product asks for its texture object (new_record, nothrow), so a zero count
    // means the count does not count. The ceiling: no request of open() is larger than the block of
    // zeros.
    GLINTFX_CHECK(!k_global_news_are_counted || asked.news >= 1U);
    GLINTFX_CHECK(!k_global_news_are_counted || asked.largest <= 65536U);
}

// The peak of open() with levels: the block of zeros and the kept copy (172032 bytes) are alive
// together while the copy is made; the interior and the cell tables add under 4096 bytes.
GLINTFX_TEST(texture_atlas_open_peak_with_levels_is_the_block_and_the_kept_copy) {
    const open_peak got = measure_open(desc_256_by_128_two_levels());
    GLINTFX_CHECK(got.made && got.left_alive == 0U);
    GLINTFX_CHECK(got.peak >= 65536U + 172032U && got.peak <= 65536U + 172032U + 4096U);
    const open_requests asked = record_open_requests(desc_256_by_128_two_levels());
    GLINTFX_CHECK(asked.made);
    GLINTFX_CHECK(!k_global_news_are_counted || asked.news >= 1U);
    GLINTFX_CHECK(!k_global_news_are_counted || asked.largest <= 65536U);
}

GLINTFX_TEST(texture_atlas_open_asks_no_block_larger_than_65536_bytes_without_levels) {
    reset();
    const int blocks_before = armed.blocks;
    arm(0);
    const open_atlas a(desc_of(256, 1, 0));
    GLINTFX_CHECK(a.atlas != nullptr && a.texture != nullptr);
    // The interior, then one block of zeros: 65536 bytes, not the 262144 of an image of the atlas.
    GLINTFX_CHECK(armed.requests == 2);
    GLINTFX_CHECK(armed.asked[1] == 65536U);
    bool all_within = true;
    for (int i = 0; i < armed.requests; ++i) {
        all_within = all_within && armed.asked[static_cast<std::size_t>(i)] <= 65536U;
    }
    GLINTFX_CHECK(all_within);
    // The block was given back before open() returned: only the interior is still held.
    GLINTFX_CHECK(armed.blocks == blocks_before + 1);
}

GLINTFX_TEST(texture_atlas_open_keeps_the_same_levels_and_asks_no_other_large_block) {
    reset();
    const int blocks_before = armed.blocks;
    arm(0);
    const open_atlas a(desc_256_by_128_two_levels());
    GLINTFX_CHECK(a.atlas != nullptr && a.texture != nullptr);
    GLINTFX_CHECK(a.texture->reduced_levels == 2U);
    int large = 0;
    std::size_t large_bytes = 0;
    for (int i = 0; i < armed.requests; ++i) {
        const std::size_t bytes = armed.asked[static_cast<std::size_t>(i)];
        if (bytes > 65536U) {
            ++large;
            large_bytes = bytes;
        }
    }
    GLINTFX_CHECK(large == 1 && large_bytes == 172032U);
    // The kept copy of the three levels is all zero texels, as the card's levels are.
    const std::span<glintfx::gltfx_rgba8> kept = a.texture->kept.texels();
    GLINTFX_CHECK(kept.size() == 43008U);
    bool all_zero = true;
    for (const glintfx::gltfx_rgba8 texel : kept) {
        all_zero =
            all_zero && texel.red == 0 && texel.green == 0 && texel.blue == 0 && texel.alpha == 0;
    }
    GLINTFX_CHECK(all_zero);
    // Interior and kept copy are held; the block of zeros is not among them.
    GLINTFX_CHECK(armed.blocks == blocks_before + 2);
}

GLINTFX_TEST(texture_atlas_open_writes_every_texel_of_every_level_once_as_zero) {
    reset();
    const open_atlas a(desc_256_by_128_two_levels());
    GLINTFX_CHECK(a.atlas != nullptr && a.texture != nullptr);
    GLINTFX_CHECK(card.levels.size() == 3U);
    GLINTFX_CHECK(card.unplaced_rects == 0);
    const std::array<GLsizei, 3> want_width{256, 128, 64};
    const std::array<GLsizei, 3> want_height{128, 64, 32};
    for (std::size_t level = 0; level < 3; ++level) {
        const level_record &got = card.levels[level];
        GLINTFX_CHECK(got.blank && got.width == want_width[level] &&
                      got.height == want_height[level]);
        GLINTFX_CHECK(got.bad_rects == 0 && got.nonzero_bytes == 0);
        bool once = !got.hits.empty();
        for (const int hit : got.hits) {
            once = once && hit == 1;
        }
        GLINTFX_CHECK(once);
    }
    GLINTFX_CHECK(card.uploaded.empty());
}

// The block of zeros is a precondition of the internal seam: an empty block would leave the texture
// unwritten, so the seam refuses it by name before any GL call. The public open() never reaches it,
// because its block is at least one texel (texture_atlas_impl.cpp, zero_block_bytes()).
GLINTFX_TEST(texture_atlas_blank_request_refuses_an_empty_block_by_name_before_any_gl_call) {
    reset();
    arm(0);
    const glintfx::draw2d::blank_texture_request request{
        .size = {.width = 16, .height = 16},
        .desc = {.filter = gltfx_texture_filter::nearest, .mipmap_levels = 0, .updatable = true},
        .zeros = {},
    };
    GLINTFX_CHECK(
        refused_as(glintfx::draw2d::create_blank_texture_object(access(), request, k_armed),
                   gltfx_err_code::invalid_argument, "zeros"));
    GLINTFX_CHECK(card.gl_calls == 0 && context.current_calls == 0 && armed.requests == 0);
}

// A blank texture request refuses a zero side, an unknown filter and too many levels by name, and
// before any GL call and any make-current.
GLINTFX_TEST(texture_atlas_blank_request_refuses_by_name_before_any_gl_call) {
    reset();
    arm(0);
    const std::array<std::byte, 64> zeros{};
    glintfx::draw2d::blank_texture_request request{
        .size = {.width = 0, .height = 4},
        .desc = {.filter = gltfx_texture_filter::nearest, .mipmap_levels = 0, .updatable = true},
        .zeros = std::span<const std::byte>(zeros),
    };
    GLINTFX_CHECK(
        refused_as(glintfx::draw2d::create_blank_texture_object(access(), request, k_armed),
                   gltfx_err_code::invalid_argument, "width"));
    request.size = {.width = 16, .height = 16};
    // A value read at run time, so the compiler cannot prove the cast out of the enum's range.
    const std::array<int, 1> raw_filter{99};
    request.desc.filter = static_cast<gltfx_texture_filter>(raw_filter[0]);
    GLINTFX_CHECK(
        refused_as(glintfx::draw2d::create_blank_texture_object(access(), request, k_armed),
                   gltfx_err_code::invalid_argument, "filter"));
    request.desc.filter = gltfx_texture_filter::nearest;
    request.desc.mipmap_levels = 5; // a 16 x 16 texture has four reduced levels
    GLINTFX_CHECK(
        refused_as(glintfx::draw2d::create_blank_texture_object(access(), request, k_armed),
                   gltfx_err_code::invalid_argument, "mipmap_levels"));
    GLINTFX_CHECK(card.gl_calls == 0 && context.current_calls == 0 && armed.requests == 0);
}

GLINTFX_TEST(texture_atlas_open_refused_leaves_nothing_behind) {
    reset();
    arm(0);
    const int blocks_before = armed.blocks;
    const gltfx_rslt<texture_atlas_made> bad_margin =
        make_texture_atlas(access(), desc_of(16, 3, 2), k_armed);
    GLINTFX_CHECK(refused_as(bad_margin, gltfx_err_code::invalid_argument, "margin_pixels"));
    GLINTFX_CHECK(card.gl_calls == 0 && context.current_calls == 0 && armed.requests == 0);
    context.fail = true;
    const gltfx_rslt<texture_atlas_made> no_context =
        make_texture_atlas(access(), desc_of(16, 4, 2), k_armed);
    GLINTFX_CHECK(refused_as(no_context, gltfx_err_code::platform_failure, "context"));
    GLINTFX_CHECK(armed.blocks == blocks_before);
    context.fail = false;
    arm(1); // the interior's own block
    const gltfx_rslt<texture_atlas_made> no_memory =
        make_texture_atlas(access(), desc_of(16, 4, 2), k_armed);
    GLINTFX_CHECK(refused_as(no_memory, gltfx_err_code::out_of_memory, "atlas_open"));
    GLINTFX_CHECK(armed.blocks == blocks_before && card.gl_calls == 0);
    // The block of zeros is the second request: the memory refusing it is the atlas's own
    // "atlas_open", and the interior taken before it is given back.
    arm(2);
    const gltfx_rslt<texture_atlas_made> no_zeros =
        make_texture_atlas(access(), desc_of(16, 4, 2), k_armed);
    GLINTFX_CHECK(refused_as(no_zeros, gltfx_err_code::out_of_memory, "atlas_open"));
    GLINTFX_CHECK(armed.blocks == blocks_before && card.gl_calls == 0 && armed.requests == 2);
}

GLINTFX_TEST(texture_atlas_add_image_writes_the_extruded_cell_at_the_receipts_place) {
    reset();
    open_atlas a(desc_of(32, 1, 0));
    const gltfx_rslt<gltfx_atlas_slot> first = add(a, image_of(2, 2, 7));
    GLINTFX_CHECK(first.has_value() && rect_is(first.value(), {0, 0, 4, 4}));
    GLINTFX_CHECK(card.sub_uploads.size() == 1U);
    const sub_upload &sent = card.sub_uploads[0];
    GLINTFX_CHECK(sent.level == 0 && sent.x == 0 && sent.y == 0 && sent.width == 4 &&
                  sent.height == 4);
    // Row 0 of the cell is the image's row 0, extruded: (0,0) (0,0) (1,0) (1,0); row 3 is row 1.
    std::vector<unsigned char> row0;
    for (const std::uint32_t x : {0U, 0U, 1U, 1U}) {
        const std::vector<unsigned char> t = texel(x, 0, 7);
        row0.insert(row0.end(), t.begin(), t.end());
    }
    GLINTFX_CHECK(std::vector<unsigned char>(sent.bytes.begin(), sent.bytes.begin() + 16) == row0);
    const std::vector<unsigned char> corner = texel(1, 1, 7);
    GLINTFX_CHECK(std::vector<unsigned char>(sent.bytes.end() - 4, sent.bytes.end()) == corner);
    // A 3 x 1 image: cell 5 x 3, on the shelf of height 4 (at least 3, at most 1.5 x 3), at x 4.
    const gltfx_rslt<gltfx_atlas_slot> second = add(a, image_of(3, 1, 8));
    GLINTFX_CHECK(second.has_value() && rect_is(second.value(), {4, 0, 5, 3}));
    GLINTFX_CHECK(region_is(region_in_atlas(a.atlas, first.value()), {{1.0, 1.0}, {2.0, 2.0}}));
    GLINTFX_CHECK(region_is(region_in_atlas(a.atlas, second.value()), {{5.0, 1.0}, {3.0, 1.0}}));
}

GLINTFX_TEST(texture_atlas_add_image_refusals_by_name_in_order_and_nothing_taken) {
    reset();
    open_atlas a(desc_of(32, 1, 0));
    const owned_image short_rows = image_of(2, 2, 1);
    gltfx_image_view bad_rows = view_of(short_rows);
    bad_rows.bytes_per_row = 4;
    GLINTFX_CHECK(refused_as(add_image_to_atlas(nullptr, a.texture, view_of(short_rows)),
                             gltfx_err_code::invalid_argument, "atlas"));
    GLINTFX_CHECK(refused_as(add(a, image_of(0, 2, 1)), gltfx_err_code::invalid_argument, "width"));
    GLINTFX_CHECK(
        refused_as(add(a, image_of(2, 0, 1)), gltfx_err_code::invalid_argument, "height"));
    GLINTFX_CHECK(refused_as(add_image_to_atlas(a.atlas, a.texture, bad_rows),
                             gltfx_err_code::invalid_argument, "bytes_per_row"));
    // 31 + 2 margins = 33, wider than 32; then 1 x 31, taller.
    GLINTFX_CHECK(
        refused_as(add(a, image_of(31, 1, 1)), gltfx_err_code::invalid_argument, "width"));
    GLINTFX_CHECK(
        refused_as(add(a, image_of(1, 31, 1)), gltfx_err_code::invalid_argument, "height"));
    GLINTFX_CHECK(card.sub_uploads.empty());
    const gltfx_rslt<gltfx_atlas_slot> after = add(a, image_of(2, 2, 1));
    GLINTFX_CHECK(after.has_value() && rect_is(after.value(), {0, 0, 4, 4}));
    GLINTFX_CHECK(after.value().id == 0U && after.value().generation == 1U);
}

GLINTFX_TEST(texture_atlas_full_now_is_the_allocators_no_free_space) {
    reset();
    open_atlas a(desc_of(8, 1, 0));
    GLINTFX_CHECK(add(a, image_of(6, 6, 1)).has_value()); // the whole 8 x 8
    GLINTFX_CHECK(
        refused_as(add(a, image_of(1, 1, 1)), gltfx_err_code::no_free_space, "atlas_full"));
    GLINTFX_CHECK(card.sub_uploads.size() == 1U);
}

GLINTFX_TEST(texture_atlas_the_librarys_memory_failing_at_each_request_takes_no_cell) {
    reset();
    const int blocks_before = armed.blocks;
    const int requests_of_one_add = requests_of_an_add();
    int refused = 0;
    for (int n = 1; n <= requests_of_one_add; ++n) {
        refused += refused_with_no_cell_taken(n) ? 1 : 0;
    }
    std::printf(
        "texture_atlas_test: %d pedido(s) de memoria num add, %d recusa(s) sem celula tomada\n",
        requests_of_one_add, refused);
    GLINTFX_CHECK(requests_of_one_add >= 3);
    GLINTFX_CHECK(refused == requests_of_one_add);
    GLINTFX_CHECK(armed.blocks == blocks_before);
}

// THE COST of texture_atlas.hpp, the block of a cell and the table of image sizes, in bytes. Every
// number is worked out by hand from the header: a cell of an image w x h with margin 1 is
// (w + 2) x (h + 2) texels of 4 bytes. An add asks for its table and its block before anything
// else, so they are the first requests of the add; a later one may be update_texture()'s, which
// can ask for the same number of bytes, and THE COST puts that one apart.
GLINTFX_TEST(texture_atlas_the_block_of_a_cell_costs_what_the_header_says) {
    reset();
    open_atlas a(desc_of(64, 1, 0));
    arm(0);
    GLINTFX_CHECK(add(a, image_of(1, 1, 1)).has_value());
    GLINTFX_CHECK(armed.asked[1] == 36U); // 3 x 3: exactly its 36 bytes, after the table
    arm(0);
    GLINTFX_CHECK(add(a, image_of(4, 4, 1)).has_value());
    GLINTFX_CHECK(armed.asked[0] == 144U); // 6 x 6: 144, more than twice 36, so exactly that
    arm(0);
    GLINTFX_CHECK(add(a, image_of(5, 5, 1)).has_value());
    GLINTFX_CHECK(armed.asked[0] == 288U); // 7 x 7: 196, so 144 doubled, and 288 < 392
    arm(0);
    GLINTFX_CHECK(add(a, image_of(2, 2, 1)).has_value());
    GLINTFX_CHECK(armed.asked[0] != 576U); // 4 x 4: 64 fits, so the block stays
}

GLINTFX_TEST(texture_atlas_the_block_grows_for_a_cell_the_allocator_refuses) {
    reset();
    open_atlas a(desc_of(16, 1, 0));
    GLINTFX_CHECK(add(a, image_of(14, 1, 1)).has_value()); // 16 x 3, 192 bytes, the largest written
    const std::size_t uploads = card.sub_uploads.size();
    arm(0);
    // 16 x 16 fits the atlas, so it reaches the allocator, which has no such place now.
    GLINTFX_CHECK(
        refused_as(add(a, image_of(14, 14, 1)), gltfx_err_code::no_free_space, "atlas_full"));
    GLINTFX_CHECK(armed.asked[0] == 1024U); // 16 x 16 x 4: no such cell was ever written
    GLINTFX_CHECK(card.sub_uploads.size() == uploads);
    // A refusal before the allocator asks for nothing.
    arm(0);
    GLINTFX_CHECK(
        refused_as(add(a, image_of(15, 1, 1)), gltfx_err_code::invalid_argument, "width"));
    GLINTFX_CHECK(armed.requests == 0);
}

namespace {

// `count` adds of a 1 x 1 image: how many asked for 256 bytes first, or failed.
[[nodiscard]] int adds_with_a_larger_table(open_atlas &a, int count) {
    int larger = 0;
    for (int n = 0; n < count; ++n) {
        arm(0);
        const bool added = add(a, image_of(1, 1, 1)).has_value();
        larger += (!added || armed.asked[0] == 256U) ? 1 : 0;
    }
    return larger;
}

} // namespace

GLINTFX_TEST(texture_atlas_the_table_of_image_sizes_costs_what_the_header_says) {
    reset();
    open_atlas a(desc_of(64, 1, 0));
    arm(0);
    GLINTFX_CHECK(add(a, image_of(1, 1, 1)).has_value());
    GLINTFX_CHECK(armed.asked[0] == 128U); // one number now, and 128 bytes: never less
    GLINTFX_CHECK(adds_with_a_larger_table(a, 15) == 0); // up to 16 numbers: the same 128 bytes
    arm(0);
    GLINTFX_CHECK(add(a, image_of(1, 1, 1)).has_value());
    GLINTFX_CHECK(armed.asked[0] == 256U); // the 17th number: 136 needed, 256 < 272
}

GLINTFX_TEST(texture_atlas_a_write_the_card_refuses_gives_the_cell_back) {
    reset();
    open_atlas a(desc_of(32, 1, 0));
    card.error_after_sub_upload = k_out_of_memory;
    const gltfx_rslt<gltfx_atlas_slot> refused = add(a, image_of(2, 2, 1));
    GLINTFX_CHECK(refused_as(refused, gltfx_err_code::out_of_memory, "texture_update"));
    card.error_after_sub_upload = 0;
    const gltfx_rslt<gltfx_atlas_slot> next = add(a, image_of(2, 2, 1));
    // The same place; the number the refused call drew comes back one generation later.
    GLINTFX_CHECK(next.has_value() && rect_is(next.value(), {0, 0, 4, 4}));
    GLINTFX_CHECK(next.value().id == 0U && next.value().generation == 2U);
}

GLINTFX_TEST(texture_atlas_a_smaller_image_in_a_released_place_reads_only_itself) {
    reset();
    open_atlas a(desc_of(32, 1, 0));
    const gltfx_rslt<gltfx_atlas_slot> big = add(a, image_of(4, 4, 1));  // cell 6 x 6 at x 0
    const gltfx_rslt<gltfx_atlas_slot> kept = add(a, image_of(2, 2, 2)); // cell 4 x 4 at x 6
    GLINTFX_CHECK(big.has_value() && kept.has_value() && rect_is(kept.value(), {6, 0, 4, 4}));
    GLINTFX_CHECK(release_from_texture_atlas(a.atlas, big.value()).has_value());
    GLINTFX_CHECK(refused_as(region_in_atlas(a.atlas, big.value()),
                             gltfx_err_code::invalid_argument, "stale_slot"));
    GLINTFX_CHECK(refused_as(release_from_texture_atlas(a.atlas, big.value()),
                             gltfx_err_code::invalid_argument, "stale_slot"));
    // Step 1 of the placement: the shelf of 6 rows holds the kept cell, 6 <= 1.5 x 4, free at x 0.
    const gltfx_rslt<gltfx_atlas_slot> small = add(a, image_of(2, 2, 3));
    GLINTFX_CHECK(small.has_value() && rect_is(small.value(), {0, 0, 4, 4}));
    GLINTFX_CHECK(region_is(region_in_atlas(a.atlas, small.value()), {{1.0, 1.0}, {2.0, 2.0}}));
    GLINTFX_CHECK(region_is(region_in_atlas(a.atlas, kept.value()), {{7.0, 1.0}, {2.0, 2.0}}));
}

GLINTFX_TEST(texture_atlas_a_receipt_of_another_atlas_or_a_changed_one_is_refused_by_name) {
    reset();
    open_atlas first(desc_of(32, 1, 0));
    const open_atlas second(desc_of(32, 1, 0));
    const gltfx_rslt<gltfx_atlas_slot> slot = add(first, image_of(2, 2, 1));
    GLINTFX_CHECK(slot.has_value());
    GLINTFX_CHECK(refused_as(region_in_atlas(second.atlas, slot.value()),
                             gltfx_err_code::invalid_argument, "slot_other_allocator"));
    GLINTFX_CHECK(refused_as(release_from_texture_atlas(second.atlas, slot.value()),
                             gltfx_err_code::invalid_argument, "slot_other_allocator"));
    GLINTFX_CHECK(refused_as(region_in_atlas(first.atlas, gltfx_atlas_slot{}),
                             gltfx_err_code::invalid_argument, "stale_slot"));
    gltfx_atlas_slot changed = slot.value();
    changed.rect.width += 1U;
    GLINTFX_CHECK(refused_as(region_in_atlas(first.atlas, changed),
                             gltfx_err_code::invalid_argument, "stale_slot"));
    // The owner is read first: an owner no allocator handed out is not this atlas's, so the receipt
    // is another atlas's; an owner of 0 is a receipt never handed out.
    changed = slot.value();
    changed.owner = k_owner_never_handed_out;
    GLINTFX_CHECK(refused_as(region_in_atlas(first.atlas, changed),
                             gltfx_err_code::invalid_argument, "slot_other_allocator"));
    changed.owner = 0U;
    GLINTFX_CHECK(refused_as(region_in_atlas(first.atlas, changed),
                             gltfx_err_code::invalid_argument, "stale_slot"));
    GLINTFX_CHECK(refused_as(region_in_atlas(nullptr, slot.value()),
                             gltfx_err_code::invalid_argument, "atlas"));
    GLINTFX_CHECK(refused_as(release_from_texture_atlas(nullptr, slot.value()),
                             gltfx_err_code::invalid_argument, "atlas"));
}

GLINTFX_TEST(texture_atlas_every_cell_of_a_long_sequence_starts_on_a_multiple_of_two_to_the_k) {
    // The property the atlas leans on (texture_atlas_impl.hpp, THE ALIGNMENT IS THE ALLOCATOR'S
    // PLACEMENT): 400 adds of sides 1 to 13 and 1 to 11, every third call releasing the oldest kept
    // cell, on an atlas with two reduced levels; every receipt must start and end on a multiple
    // of 4.
    reset();
    open_atlas a(desc_of(256, 4, 2));
    std::vector<gltfx_atlas_slot> kept;
    int added = 0;
    int misaligned = 0;
    for (std::uint32_t i = 0; i < 400U; ++i) {
        const gltfx_rslt<gltfx_atlas_slot> slot =
            add(a, image_of(1U + i * 7U % 13U, 1U + i * 5U % 11U, 1));
        if (slot.has_value()) {
            const glintfx::gltfx_atlas_rect r = slot.value().rect;
            misaligned += (r.x % 4U | r.y % 4U | r.width % 4U | r.height % 4U) != 0U ? 1 : 0;
            ++added;
            kept.push_back(slot.value());
        }
        if (i % 3U == 2U && !kept.empty()) {
            misaligned += release_from_texture_atlas(a.atlas, kept.front()).has_value() ? 0 : 1000;
            kept.erase(kept.begin());
        }
    }
    std::printf("texture_atlas_test: %d celula(s) postas, %d fora de multiplo de 4\n", added,
                misaligned);
    GLINTFX_CHECK(added >= 200);
    GLINTFX_CHECK(misaligned == 0);
}

// API-CONV-BORROWED-SPAN (docs/api-conventions.md R11): the pixels lent to add_image() are read
// only during the call. The image is overwritten right after the call, and another image is added
// after it; the cell of the first image, as the card received it, is still the image as it was
// lent, at the place and with the extruded bytes of the case
// texture_atlas_add_image_writes_the_extruded_cell_at_the_receipts_place. A library that kept the
// pointer and wrote the cell later would send the overwritten bytes. Overwritten, never freed:
// reading freed memory is undefined behaviour and can pass by chance.
GLINTFX_TEST(texture_atlas_add_image_reads_its_image_only_during_the_call) {
    reset();
    open_atlas a(desc_of(32, 1, 0));
    owned_image lent = image_of(2, 2, 7);
    const gltfx_rslt<gltfx_atlas_slot> first = add(a, lent);
    for (std::byte &byte : lent.bytes) {
        byte = std::byte{0x5A};
    }
    const gltfx_rslt<gltfx_atlas_slot> second = add(a, image_of(3, 1, 8));
    GLINTFX_CHECK(first.has_value() && rect_is(first.value(), {0, 0, 4, 4}));
    GLINTFX_CHECK(second.has_value() && rect_is(second.value(), {4, 0, 5, 3}));
    GLINTFX_CHECK(card.sub_uploads.size() == 2U);
    const sub_upload &sent = card.sub_uploads[0];
    GLINTFX_CHECK(sent.x == 0 && sent.y == 0 && sent.width == 4 && sent.height == 4);
    // Row 0 of the cell is the image's row 0, extruded: (0,0) (0,0) (1,0) (1,0); row 3 is row 1.
    std::vector<unsigned char> row0;
    for (const std::uint32_t x : {0U, 0U, 1U, 1U}) {
        const std::vector<unsigned char> t = texel(x, 0, 7);
        row0.insert(row0.end(), t.begin(), t.end());
    }
    GLINTFX_CHECK(std::vector<unsigned char>(sent.bytes.begin(), sent.bytes.begin() + 16) == row0);
    const std::vector<unsigned char> corner = texel(1, 1, 7);
    GLINTFX_CHECK(std::vector<unsigned char>(sent.bytes.end() - 4, sent.bytes.end()) == corner);
}
