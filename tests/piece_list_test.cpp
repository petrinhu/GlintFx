// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <print>
#include <vector>

#include <glintfx/core/color.hpp>

#include "draw2d/piece_list.hpp"
#include "draw2d/triangle_batch.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// piece_list_test.cpp - R2D-BATCH, fatia B4 (docs/auditoria-api-draw2d.md B0 "THE ORDER, frozen"):
// the pending pieces of a frame are painted by (layer, order of submission). PURE data, all five
// systems.
//
// WHAT IS PROVED:
//   - a lower layer is painted first, and on the same layer the submission order is kept;
//   - a piece carries its corners and color through the sort untouched (the piece at a paint
//   position is the
//     one that was submitted, not a copy of another);
//   - every piece on ONE layer (the common case) keeps the submission order;
//   - the sort works IN PLACE and allocates nothing: an allocator that refuses everything after the
//   reserve does not change the paint order (D-B4-2);
//   - clear() starts the submission counter again, which is what stops the order at a flush()
//   barrier;
//   - MEMORY: an armed allocator that fails at EVERY growth point never throws, never half-adds a
//   piece and
//     never loses one; the bound of the list is honored.
//
// The marker of each piece is its x coordinate (an integer), so the paint order can be read as
// numbers.

using glintfx::gltfx_rgba;
using glintfx::gltfx_vec2_screen;
using glintfx::draw2d::batch_allocator;
using glintfx::draw2d::colored_pixel_vertex;
using glintfx::draw2d::default_batch_allocator;
using glintfx::draw2d::piece_kind;
using glintfx::draw2d::piece_list;
using glintfx::draw2d::quad_corners_pixel;

namespace {

constexpr gltfx_rgba k_red{1.0F, 0.0F, 0.0F, 1.0F};

[[nodiscard]] quad_corners_pixel marked(float marker) {
    return quad_corners_pixel{
        gltfx_vec2_screen{marker, 0.0F}, gltfx_vec2_screen{marker + 1.0F, 0.0F},
        gltfx_vec2_screen{marker + 1.0F, 1.0F}, gltfx_vec2_screen{marker, 1.0F}};
}

[[nodiscard]] std::vector<int> paint_order(const piece_list &list) {
    std::vector<int> order;
    order.reserve(list.size());
    for (std::size_t i = 0; i < list.size(); ++i) {
        order.push_back(static_cast<int>(list.painted(i).corners[0].x));
    }
    return order;
}

struct armed_state {
    int calls = 0;
    int fail_at = 0;
    bool refuse_all = false; // refuses every call from now on (a test sets it after the reserve)
};
thread_local armed_state g_armed;

[[nodiscard]] void *armed_reallocate(void *block, std::size_t bytes) noexcept {
    ++g_armed.calls;
    if (g_armed.refuse_all || (g_armed.fail_at != 0 && g_armed.calls == g_armed.fail_at)) {
        return nullptr; // like realloc: the old block is untouched
    }
    return default_batch_allocator().reallocate(block, bytes);
}
void armed_release(void *block) noexcept { default_batch_allocator().release(block); }
[[nodiscard]] batch_allocator armed() { return batch_allocator{armed_reallocate, armed_release}; }

} // namespace

GLINTFX_TEST(piece_list_paint_order_is_layer_then_submission) {
    piece_list list;
    // markers 10..14 submitted in this order, on layers 3, 1, 3, 2, 1
    GLINTFX_CHECK(list.add(marked(10), k_red, 3));
    GLINTFX_CHECK(list.add(marked(11), k_red, 1));
    GLINTFX_CHECK(list.add(marked(12), k_red, 3));
    GLINTFX_CHECK(list.add(marked(13), k_red, 2));
    GLINTFX_CHECK(list.add(marked(14), k_red, 1));
    list.sort();
    // layer 1: 11 then 14 (submission); layer 2: 13; layer 3: 10 then 12
    GLINTFX_CHECK((paint_order(list) == std::vector<int>{11, 14, 13, 10, 12}));
}

GLINTFX_TEST(piece_list_a_negative_layer_is_below_the_default_layer_zero) {
    piece_list list;
    GLINTFX_CHECK(list.add(marked(1), k_red, 0));
    GLINTFX_CHECK(list.add(marked(2), k_red, -5));
    GLINTFX_CHECK(list.add(marked(3), k_red, 0));
    list.sort();
    GLINTFX_CHECK((paint_order(list) == std::vector<int>{2, 1, 3}));
}

GLINTFX_TEST(piece_list_the_piece_keeps_its_corners_and_color_through_the_sort) {
    piece_list list;
    GLINTFX_CHECK(list.add(marked(1), gltfx_rgba{0.1F, 0.2F, 0.3F, 0.4F}, 9));
    GLINTFX_CHECK(list.add(marked(2), gltfx_rgba{0.5F, 0.6F, 0.7F, 0.8F}, 1));
    list.sort();
    const auto &first = list.painted(0); // the layer-1 piece
    GLINTFX_CHECK(first.corners[0].x == 2.0F && first.corners[2].y == 1.0F);
    GLINTFX_CHECK(first.color.red == 0.5F && first.color.alpha == 0.8F);
    GLINTFX_CHECK_EQ(first.layer, std::int32_t{1});
    const auto &second = list.painted(1);
    GLINTFX_CHECK(second.corners[0].x == 1.0F && second.color.green == 0.2F);
}

// One layer: the submission order, no sort, and it works without ever calling sort() too.
GLINTFX_TEST(piece_list_one_layer_keeps_the_submission_order) {
    piece_list list;
    for (int i = 0; i < 50; ++i) {
        GLINTFX_CHECK(list.add(marked(static_cast<float>(i)), k_red, 7));
    }
    std::vector<int> expected(50);
    for (int i = 0; i < 50; ++i) {
        expected[static_cast<std::size_t>(i)] = i;
    }
    GLINTFX_CHECK((paint_order(list) == expected)); // before sort(): submission order
    list.sort();
    GLINTFX_CHECK((paint_order(list) == expected));
}

// The order does NOT cross clear() (the flush barrier): what is added after it starts a new order.
GLINTFX_TEST(piece_list_clear_starts_a_new_order_and_keeps_the_capacity) {
    g_armed = armed_state{};
    piece_list list(armed());
    for (int i = 0; i < 20; ++i) {
        GLINTFX_CHECK(list.add(marked(static_cast<float>(i)), k_red, 20 - i));
    }
    list.sort();
    list.clear();
    GLINTFX_CHECK_EQ(list.size(), std::size_t{0});
    const int calls_after_first_fill = g_armed.calls;
    GLINTFX_CHECK(list.add(marked(100), k_red, 5));
    GLINTFX_CHECK(list.add(marked(101), k_red, 1));
    list.sort();
    GLINTFX_CHECK((paint_order(list) == std::vector<int>{101, 100}));
    GLINTFX_CHECK_EQ(g_armed.calls,
                     calls_after_first_fill); // the capacity was kept: nothing to grow
}

// reserve(): room in one go, so the fill that follows calls the allocator no more.
GLINTFX_TEST(piece_list_reserve_takes_room_once) {
    g_armed = armed_state{};
    piece_list list(armed());
    GLINTFX_CHECK(list.reserve(64));
    const int after_reserve = g_armed.calls;
    for (int i = 0; i < 64; ++i) {
        GLINTFX_CHECK(list.add(marked(static_cast<float>(i)), k_red, i % 3));
    }
    GLINTFX_CHECK_EQ(g_armed.calls, after_reserve);
    GLINTFX_CHECK(list.reserve(0));
    GLINTFX_CHECK(!list.reserve(static_cast<std::size_t>(-1)));
}

// The bound: the 4th piece of a list of at most 3 is refused, the list unchanged.
GLINTFX_TEST(piece_list_the_bound_of_the_list_is_honored) {
    piece_list list(default_batch_allocator(), 3);
    GLINTFX_CHECK(list.add(marked(1), k_red, 0));
    GLINTFX_CHECK(list.add(marked(2), k_red, 0));
    GLINTFX_CHECK(list.add(marked(3), k_red, 0));
    GLINTFX_CHECK(!list.add(marked(4), k_red, 0));
    GLINTFX_CHECK_EQ(list.size(), std::size_t{3});
    GLINTFX_CHECK(!list.reserve(1)); // no room left under the bound
    GLINTFX_CHECK((paint_order(list) == std::vector<int>{1, 2, 3}));
}

// Memory: an allocator that fails at EACH growth point of a mixed-layer fill. add() never
// half-adds; later calls work again.
GLINTFX_TEST(piece_list_out_of_memory_at_every_point_never_loses_or_half_adds_a_piece) {
    int reference_calls = 0;
    {
        g_armed = armed_state{};
        piece_list list(armed());
        for (int i = 0; i < 40; ++i) {
            GLINTFX_CHECK(list.add(marked(static_cast<float>(i)), k_red, (i * 7) % 5));
        }
        list.sort();
        reference_calls = g_armed.calls;
    }
    GLINTFX_CHECK(reference_calls >= 3); // growth of the pieces (16, 32, 64)
    int analyzed = 0;
    for (int point = 1; point <= reference_calls; ++point) {
        g_armed = armed_state{};
        g_armed.fail_at = point;
        piece_list list(armed());
        std::size_t accepted = 0;
        for (int i = 0; i < 40; ++i) {
            if (list.add(marked(static_cast<float>(i)), k_red, (i * 7) % 5)) {
                ++accepted;
            }
        }
        GLINTFX_CHECK_EQ(list.size(), accepted); // nothing half-added, nothing lost silently
        list.sort();
        // whatever happened, every accepted piece is there exactly once
        const std::vector<int> seen = paint_order(list);
        GLINTFX_CHECK_EQ(seen.size(), accepted);
        std::array<int, 40> count{};
        for (const int marker : seen) {
            ++count[static_cast<std::size_t>(marker)];
        }
        for (const int c : count) {
            GLINTFX_CHECK(c <= 1);
        }
        // the allocator works again: a later piece goes through
        GLINTFX_CHECK(list.add(marked(99), k_red, 0));
        ++analyzed;
    }
    GLINTFX_CHECK_EQ(analyzed, reference_calls);
    std::println("piece_list_test: falta de memoria em {} pontos de crescimento", reference_calls);
}

// A piece added AFTER sort() goes to the end, and the next sort() puts the whole list in paint
// order again (the key of every piece is unique, so the order is total whatever the arrangement
// was).
GLINTFX_TEST(piece_list_a_piece_added_after_sort_is_ordered_by_the_next_sort) {
    piece_list list;
    GLINTFX_CHECK(list.add(marked(1), k_red, 2));
    GLINTFX_CHECK(list.add(marked(2), k_red, 1));
    list.sort();
    GLINTFX_CHECK((paint_order(list) == std::vector<int>{2, 1}));
    GLINTFX_CHECK(list.add(marked(3), k_red, 0));
    list.sort();
    GLINTFX_CHECK((paint_order(list) == std::vector<int>{3, 2, 1}));
    list.sort(); // sorting an ordered list changes nothing
    GLINTFX_CHECK((paint_order(list) == std::vector<int>{3, 2, 1}));
}

// D-B4-2: the paint order never depends on memory. After the reserve, an allocator that refuses
// everything cannot change the order of a frame with three layers, because the sort asks it for
// nothing.
GLINTFX_TEST(piece_list_the_paint_order_does_not_depend_on_memory_after_the_reserve) {
    g_armed = armed_state{};
    piece_list list(armed());
    GLINTFX_CHECK(list.reserve(9));
    g_armed.refuse_all = true;
    const int layers[9] = {2, 0, 1, 2, 0, 1, 1, 2, 0};
    for (int i = 0; i < 9; ++i) {
        GLINTFX_CHECK(list.add(marked(static_cast<float>(i)), k_red, layers[i]));
    }
    const int calls_before_sort = g_armed.calls;
    list.sort();
    GLINTFX_CHECK_EQ(g_armed.calls, calls_before_sort); // the sort called the allocator no more
    // layer 0: 1,4,8; layer 1: 2,5,6; layer 2: 0,3,7 - each in submission order
    GLINTFX_CHECK((paint_order(list) == std::vector<int>{1, 4, 8, 2, 5, 6, 0, 3, 7}));
}

// S2a: a TRIANGLE piece (its vertices in pixels, a color each, and local indices or none) takes
// its place in the paint order of quads: same layer, same order of submission.
namespace {

[[nodiscard]] colored_pixel_vertex vertex_at(float x, float y) {
    return colored_pixel_vertex{gltfx_vec2_screen{x, y}, k_red};
}

// Three vertices whose x is `marker`, `marker + 1`, `marker + 1`.
[[nodiscard]] std::array<colored_pixel_vertex, 3> triangle_marked(float marker) {
    return {vertex_at(marker, 0.0F), vertex_at(marker + 1.0F, 0.0F),
            vertex_at(marker + 1.0F, 1.0F)};
}

// The marker of a piece: the x of its first corner (quad) or of its first vertex (triangles).
[[nodiscard]] int marker_of(const piece_list &list, std::size_t position) {
    const auto &piece = list.painted(position);
    if (piece.kind == piece_kind::triangles) {
        return static_cast<int>(list.triangle_vertices(piece)[0].position.x);
    }
    return static_cast<int>(piece.corners[0].x);
}

[[nodiscard]] std::vector<int> paint_markers(const piece_list &list) {
    std::vector<int> order;
    order.reserve(list.size());
    for (std::size_t i = 0; i < list.size(); ++i) {
        order.push_back(marker_of(list, i));
    }
    return order;
}

} // namespace

// Q1 (layer 0), T1 (layer 0, 3 vertices), Q2 (layer 0): painted Q1, T1, Q2, submissions 0, 1, 2.
GLINTFX_TEST(piece_list_triangle_takes_its_place_in_the_quad_order) {
    piece_list list;
    const auto t1 = triangle_marked(20.0F);
    GLINTFX_CHECK(list.add(marked(10), k_red, 0));
    GLINTFX_CHECK(list.add_triangles(t1, {}, 0));
    GLINTFX_CHECK(list.add(marked(30), k_red, 0));
    list.sort();
    GLINTFX_CHECK((paint_markers(list) == std::vector<int>{10, 20, 30}));
    GLINTFX_CHECK_EQ(list.painted(0).submission, std::uint32_t{0});
    GLINTFX_CHECK_EQ(list.painted(1).submission, std::uint32_t{1});
    GLINTFX_CHECK_EQ(list.painted(2).submission, std::uint32_t{2});
}

// T1 on layer 1, submitted first; then Q1 on layer 0: painted Q1, T1.
GLINTFX_TEST(piece_list_triangle_on_a_higher_layer_is_painted_after_the_quad_below) {
    piece_list list;
    const auto t1 = triangle_marked(20.0F);
    GLINTFX_CHECK(list.add_triangles(t1, {}, 1));
    GLINTFX_CHECK(list.add(marked(10), k_red, 0));
    list.sort();
    GLINTFX_CHECK((paint_markers(list) == std::vector<int>{10, 20}));
}

// Q1 (layer 0), T1 (layer 1), Q2 (layer 0): the triangle breaks the "one layer" shortcut, so the
// sort must run: painted Q1, Q2, T1. A list that forgot the layer of a triangle keeps the
// submission order (Q1, T1, Q2) and fails here.
GLINTFX_TEST(piece_list_triangle_on_another_layer_breaks_the_one_layer_shortcut) {
    piece_list list;
    const auto t1 = triangle_marked(20.0F);
    GLINTFX_CHECK(list.add(marked(10), k_red, 0));
    GLINTFX_CHECK(list.add_triangles(t1, {}, 1));
    GLINTFX_CHECK(list.add(marked(30), k_red, 0));
    list.sort();
    GLINTFX_CHECK((paint_markers(list) == std::vector<int>{10, 30, 20}));
}

// The piece COPIES its vertices and indices: the caller overwrites its own arrays after the add,
// and the list keeps the values submitted. The expected values are the literals written here.
GLINTFX_TEST(piece_list_triangle_piece_copies_its_vertices_and_indices) {
    piece_list list;
    std::array<colored_pixel_vertex, 3> source = triangle_marked(20.0F);
    std::array<std::uint32_t, 3> source_indices{0U, 1U, 2U};
    GLINTFX_CHECK(list.add_triangles(source, source_indices, 0));
    source = triangle_marked(99.0F);
    source_indices = {2U, 1U, 0U};
    const auto &piece = list.painted(0);
    const auto stored = list.triangle_vertices(piece);
    GLINTFX_CHECK_EQ(stored.size(), std::size_t{3});
    GLINTFX_CHECK(stored[0].position.x == 20.0F && stored[0].position.y == 0.0F);
    GLINTFX_CHECK(stored[1].position.x == 21.0F && stored[2].position.y == 1.0F);
    const auto indices = list.triangle_indices(piece);
    GLINTFX_CHECK_EQ(indices.size(), std::size_t{3});
    GLINTFX_CHECK(indices[0] == 0U && indices[1] == 1U && indices[2] == 2U);
}

// R2D-TEXTURE T4b-B1 (D-W8-470): a textured quad keeps its texture's name, where each corner reads
// it and its tint (as the color) through the sort; an untextured quad carries texture 0 and the
// coordinates by role with q = 1.
// R2D-TEXTURE-FILTER-PIXELART (D-WP1-0264): the mode a textured quad is painted with reaches the
// piece through the sort, and a linear quad of the same texture does not carry it.
GLINTFX_TEST(piece_list_a_pixel_art_quad_carries_its_mode_through_the_sort) {
    const glintfx::draw2d::quad_texture_corners reads{
        {{0.0F, 0.0F, 1.0F}, {1.0F, 0.0F, 1.0F}, {1.0F, 1.0F, 1.0F}, {0.0F, 1.0F, 1.0F}}};
    piece_list list;
    glintfx::draw2d::textured_quad_paint pixel_art{7U, reads, k_red};
    pixel_art.pixel_art = true;
    GLINTFX_CHECK(list.add_textured(marked(1), pixel_art, 2));
    GLINTFX_CHECK(
        list.add_textured(marked(2), glintfx::draw2d::textured_quad_paint{7U, reads, k_red}, 1));
    list.sort();
    GLINTFX_CHECK(!list.painted(0).pixel_art);
    GLINTFX_CHECK(list.painted(1).pixel_art);
}

GLINTFX_TEST(piece_list_a_textured_quad_keeps_its_texture_and_reads_through_the_sort) {
    const glintfx::draw2d::quad_texture_corners reads{
        {{0.25F, 0.5F, 2.0F}, {0.75F, 0.5F, 0.5F}, {0.75F, 1.0F, 4.0F}, {0.25F, 1.0F, 0.25F}}};
    piece_list list;
    GLINTFX_CHECK(list.add(marked(1), k_red, 5));
    GLINTFX_CHECK(list.add_textured(
        marked(2),
        glintfx::draw2d::textured_quad_paint{42U, reads, gltfx_rgba{0.5F, 0.25F, 1.0F, 0.75F}}, 1));
    list.sort();
    const auto &textured = list.painted(0); // the layer-1 piece
    GLINTFX_CHECK(textured.corners[0].x == 2.0F);
    GLINTFX_CHECK(textured.kind == piece_kind::quad);
    GLINTFX_CHECK_EQ(textured.texture, std::uint32_t{42});
    GLINTFX_CHECK(textured.texture_corners[1].u == 0.75F && textured.texture_corners[1].q == 0.5F);
    GLINTFX_CHECK(textured.texture_corners[3].v == 1.0F && textured.texture_corners[3].q == 0.25F);
    GLINTFX_CHECK(textured.color.red == 0.5F && textured.color.alpha == 0.75F);
    GLINTFX_CHECK_EQ(textured.layer, std::int32_t{1});
    const auto &plain = list.painted(1);
    GLINTFX_CHECK_EQ(plain.texture, std::uint32_t{0});
    int role_corners = 0;
    for (std::size_t corner = 0; corner < 4; ++corner) {
        const auto &read = plain.texture_corners[corner];
        const auto &role = glintfx::draw2d::k_role_texture_corners[corner];
        role_corners += read.u == role.u && read.v == role.v && read.q == 1.0F ? 1 : 0;
    }
    GLINTFX_CHECK_EQ(role_corners, 4);
}

// add_textured() has the bound and the refusal of add(): over the bound, or with the memory
// refused, it adds nothing and says false; the next call works again.
GLINTFX_TEST(piece_list_add_textured_honors_the_bound_and_the_memory_refusal) {
    const glintfx::draw2d::textured_quad_paint paint{7U, glintfx::draw2d::k_role_texture_corners,
                                                     k_red};
    {
        piece_list list(default_batch_allocator(), 1);
        GLINTFX_CHECK(list.add_textured(marked(1), paint, 0));
        GLINTFX_CHECK(!list.add_textured(marked(2), paint, 0));
        GLINTFX_CHECK_EQ(list.size(), std::size_t{1});
    }
    {
        g_armed = armed_state{};
        g_armed.fail_at = 1;
        piece_list list(armed());
        GLINTFX_CHECK(!list.add_textured(marked(1), paint, 0));
        GLINTFX_CHECK_EQ(list.size(), std::size_t{0});
        GLINTFX_CHECK(list.add_textured(marked(2), paint, 0));
        GLINTFX_CHECK_EQ(list.size(), std::size_t{1});
        GLINTFX_CHECK_EQ(list.painted(0).texture, std::uint32_t{7});
    }
}

// R2D-TEXTURE T5 (D-W8-674): a textured triangle piece keeps its texture's name and one read per
// vertex through the sort; an untextured triangle piece has texture 0 and no reads.
GLINTFX_TEST(piece_list_a_textured_triangle_piece_keeps_its_texture_and_its_reads) {
    const std::array<colored_pixel_vertex, 3> tri = triangle_marked(30.0F);
    const std::array<glintfx::draw2d::triangle_texture_read, 3> reads{
        {{0.25F, 0.5F}, {0.75F, 0.5F}, {0.5F, 1.0F}}};
    piece_list list;
    GLINTFX_CHECK(list.add_triangles(triangle_marked(10.0F), {}, 4));
    GLINTFX_CHECK(list.add_textured_triangles(
        glintfx::draw2d::textured_triangle_piece{
            glintfx::draw2d::textured_triangles{tri, reads, {}}, 42U},
        1));
    list.sort();
    const auto &textured = list.painted(0); // the layer-1 piece
    GLINTFX_CHECK(textured.kind == piece_kind::triangles);
    GLINTFX_CHECK_EQ(textured.texture, std::uint32_t{42});
    const auto kept = list.triangle_reads(textured);
    GLINTFX_CHECK_EQ(kept.size(), std::size_t{3});
    GLINTFX_CHECK(kept.size() == 3 && kept[1].u == 0.75F && kept[2].v == 1.0F);
    GLINTFX_CHECK(list.triangle_vertices(textured)[0].position.x == 30.0F);
    const auto &plain = list.painted(1);
    GLINTFX_CHECK_EQ(plain.texture, std::uint32_t{0});
    GLINTFX_CHECK_EQ(list.triangle_reads(plain).size(), std::size_t{0});
}

// add_textured_triangles() has the refusal of add_triangles(): with the read store refused it adds
// nothing (no piece, no vertex) and says false; the next call works again (T5).
// R2D-TEXTURE-FILTER-PIXELART (D-WP1-0264): the mode of a textured TRIANGLE piece reaches the piece
// through the sort, and a linear piece of the same texture does not carry it. The hop from the
// piece to the batch (gl_frame_output.cpp) is proved only by the pixel cells
// (draw2d_texture_parity_test).
GLINTFX_TEST(piece_list_a_pixel_art_triangle_piece_carries_its_mode_through_the_sort) {
    const std::array<colored_pixel_vertex, 3> first = triangle_marked(10.0F);
    const std::array<colored_pixel_vertex, 3> second = triangle_marked(30.0F);
    const std::array<glintfx::draw2d::triangle_texture_read, 3> reads{
        {{0.0F, 0.0F}, {1.0F, 0.0F}, {0.0F, 1.0F}}};
    piece_list list;
    GLINTFX_CHECK(list.add_textured_triangles(
        glintfx::draw2d::textured_triangle_piece{
            glintfx::draw2d::textured_triangles{first, reads, {}}, 7U, true},
        2));
    GLINTFX_CHECK(list.add_textured_triangles(
        glintfx::draw2d::textured_triangle_piece{
            glintfx::draw2d::textured_triangles{second, reads, {}}, 7U, false},
        1));
    list.sort();
    GLINTFX_CHECK(list.triangle_vertices(list.painted(0))[0].position.x == 30.0F); // layer 1
    GLINTFX_CHECK(!list.painted(0).pixel_art);
    GLINTFX_CHECK(list.painted(1).pixel_art);
}

GLINTFX_TEST(piece_list_textured_triangles_refused_by_the_read_store_add_nothing) {
    const std::array<colored_pixel_vertex, 3> tri = triangle_marked(5.0F);
    const std::array<glintfx::draw2d::triangle_texture_read, 3> reads{};
    const glintfx::draw2d::textured_triangle_piece piece{
        glintfx::draw2d::textured_triangles{tri, reads, {}}, 7U};
    g_armed = armed_state{};
    g_armed.fail_at = 3; // the piece store, the vertex store, then the read store
    piece_list list(armed());
    GLINTFX_CHECK(!list.add_textured_triangles(piece, 0));
    GLINTFX_CHECK_EQ(list.size(), std::size_t{0});
    GLINTFX_CHECK(list.add_textured_triangles(piece, 0));
    GLINTFX_CHECK_EQ(list.size(), std::size_t{1});
    GLINTFX_CHECK_EQ(list.triangle_vertices(list.painted(0)).size(), std::size_t{3});
    GLINTFX_CHECK_EQ(list.triangle_reads(list.painted(0)).size(), std::size_t{3});
    // No vertex was left behind by the refusal: the accepted piece starts at the first vertex.
    GLINTFX_CHECK_EQ(list.painted(0).first_vertex, std::size_t{0});
}

// Each textured triangle piece reads its OWN reads (T5-A-fix1): the reads of the second one start
// where those of the first one end, an untextured piece between them takes none, and the link
// survives a sort that paints them out of their submission order.
GLINTFX_TEST(piece_list_each_textured_triangle_piece_reads_its_own_reads) {
    const std::array<colored_pixel_vertex, 3> tri = triangle_marked(30.0F);
    const std::array<glintfx::draw2d::triangle_texture_read, 3> first{
        {{0.0F, 0.0F}, {0.0F, 0.25F}, {0.25F, 0.0F}}};
    const std::array<glintfx::draw2d::triangle_texture_read, 3> second{
        {{0.5F, 0.5F}, {0.75F, 0.5F}, {0.5F, 1.0F}}};
    piece_list list;
    GLINTFX_CHECK(list.add_textured_triangles(
        glintfx::draw2d::textured_triangle_piece{
            glintfx::draw2d::textured_triangles{tri, first, {}}, 1U},
        1));
    GLINTFX_CHECK(list.add_triangles(triangle_marked(10.0F), {}, 0));
    GLINTFX_CHECK(list.add_textured_triangles(
        glintfx::draw2d::textured_triangle_piece{
            glintfx::draw2d::textured_triangles{tri, second, {}}, 2U},
        0));
    list.sort(); // painted: the untextured piece, the second textured one, then the first (layer 1)
    GLINTFX_CHECK_EQ(list.painted(1).texture, std::uint32_t{2});
    const auto later = list.triangle_reads(list.painted(1));
    GLINTFX_CHECK(later.size() == 3 && later[0].u == 0.5F && later[1].u == 0.75F &&
                  later[2].v == 1.0F);
    GLINTFX_CHECK_EQ(list.painted(2).texture, std::uint32_t{1});
    const auto earlier = list.triangle_reads(list.painted(2));
    GLINTFX_CHECK(earlier.size() == 3 && earlier[1].v == 0.25F && earlier[2].u == 0.25F);
}

// R2D-SPRITE-SHADE H3b: a shadow is a quad of one color with the stencil role shadow, kept through
// the sort with its corners and its tint; every other way of adding a quad is ordinary.
// R2D-SPRITE-SHADE H3b-3: a textured piece keeps the role of its paint: a silhouette is a shadow
// with a texture, and a textured piece that asked for nothing is ordinary.
GLINTFX_TEST(piece_list_a_silhouette_keeps_its_role_and_its_texture) {
    piece_list list;
    GLINTFX_CHECK(list.reserve(4));
    const quad_corners_pixel corners{};
    glintfx::draw2d::textured_quad_paint silhouette{};
    silhouette.texture = 7U;
    silhouette.stencil = glintfx::draw2d::stencil_role::shadow;
    GLINTFX_CHECK(list.add_textured(corners, glintfx::draw2d::textured_quad_paint{}, 0));
    GLINTFX_CHECK(list.add_textured(corners, silhouette, 0));
    list.sort();
    GLINTFX_CHECK(list.painted(0).stencil == glintfx::draw2d::stencil_role::ordinary);
    GLINTFX_CHECK(list.painted(1).stencil == glintfx::draw2d::stencil_role::shadow);
    GLINTFX_CHECK_EQ(list.painted(1).texture, 7U);
}

GLINTFX_TEST(piece_list_a_shadow_keeps_its_role_through_the_sort) {
    using glintfx::draw2d::stencil_role;
    piece_list list;
    GLINTFX_CHECK(list.add(marked(1), k_red, 2));
    GLINTFX_CHECK(list.add_shadow(marked(2), gltfx_rgba{0.0F, 0.0F, 0.0F, 0.5F}, 1));
    GLINTFX_CHECK(list.add_textured(
        marked(3),
        glintfx::draw2d::textured_quad_paint{7U, glintfx::draw2d::k_role_texture_corners, k_red},
        0));
    list.sort();
    GLINTFX_CHECK((paint_order(list) == std::vector<int>{3, 2, 1}));
    const auto &shadow = list.painted(1);
    GLINTFX_CHECK(shadow.stencil == stencil_role::shadow && shadow.kind == piece_kind::quad);
    GLINTFX_CHECK(shadow.color.alpha == 0.5F && shadow.color.red == 0.0F);
    GLINTFX_CHECK(shadow.texture == 0U && shadow.layer == 1);
    GLINTFX_CHECK(list.painted(0).stencil == stencil_role::ordinary);
    GLINTFX_CHECK(list.painted(2).stencil == stencil_role::ordinary);
}

// ---- N5a: a nine-patch frame is ONE piece of the list, with its tiles in the list's own store
// ----

namespace {
using glintfx::draw2d::frame_limits;
using glintfx::draw2d::frame_piece_input;
using glintfx::draw2d::frame_quad;

[[nodiscard]] frame_quad frame_tile(float x) {
    frame_quad quad;
    quad.corners = quad_corners_pixel{
        glintfx::gltfx_vec2_screen{x, 0.0F}, glintfx::gltfx_vec2_screen{x + 2.0F, 0.0F},
        glintfx::gltfx_vec2_screen{x + 2.0F, 2.0F}, glintfx::gltfx_vec2_screen{x, 2.0F}};
    quad.color = k_red;
    quad.limits = frame_limits{0.0F, 0.0F, 1.0F, 1.0F};
    return quad;
}
} // namespace

// A frame is one piece with its texture and its tiles; the tiles come back in order.
GLINTFX_TEST(piece_list_frame_is_one_piece_with_its_tiles_and_its_texture) {
    piece_list list;
    const std::array<frame_quad, 3> tiles{frame_tile(0.0F), frame_tile(3.0F), frame_tile(6.0F)};
    GLINTFX_CHECK(list.add_frame(frame_piece_input{tiles, 7U, true}, 0));
    GLINTFX_CHECK_EQ(list.size(), std::size_t{1});
    const glintfx::draw2d::pending_piece &piece = list.painted(0);
    GLINTFX_CHECK(piece.kind == glintfx::draw2d::piece_kind::frame);
    GLINTFX_CHECK_EQ(piece.texture, 7U);
    GLINTFX_CHECK(piece.pixel_art);
    const auto stored = list.frame_quads(piece);
    GLINTFX_CHECK_EQ(stored.size(), std::size_t{3});
    GLINTFX_CHECK(stored[1].corners[0].x == 3.0F);
    GLINTFX_CHECK(list.frame_quads(list.painted(0)).size() == 3);
}

// A7 (list): the piece store has room, the frame store does not: the list keeps its size and what
// it held, and add_frame answers false. After the allocator works again, the next frame is whole.
GLINTFX_TEST(piece_list_frame_out_of_memory_leaves_the_list_as_it_was) {
    g_armed = armed_state{};
    piece_list list(armed());
    GLINTFX_CHECK(list.reserve(4));
    g_armed.refuse_all = true;
    const std::array<frame_quad, 2> tiles{frame_tile(0.0F), frame_tile(3.0F)};
    GLINTFX_CHECK(!list.add_frame(frame_piece_input{tiles, 1U, false}, 0));
    GLINTFX_CHECK_EQ(list.size(), std::size_t{0});
    g_armed.refuse_all = false;
    GLINTFX_CHECK(list.add_frame(frame_piece_input{tiles, 1U, false}, 0));
    GLINTFX_CHECK_EQ(list.size(), std::size_t{1});
    GLINTFX_CHECK_EQ(list.frame_quads(list.painted(0)).size(), std::size_t{2});
}

// A frame sorts with the other pieces by layer, as any piece does.
GLINTFX_TEST(piece_list_frame_takes_its_layer_in_paint_order) {
    piece_list list;
    const std::array<frame_quad, 1> tiles{frame_tile(0.0F)};
    GLINTFX_CHECK(list.add_frame(frame_piece_input{tiles, 1U, false}, 1));
    GLINTFX_CHECK(list.add(marked(20), k_red, 0));
    list.sort();
    GLINTFX_CHECK(list.painted(0).kind == glintfx::draw2d::piece_kind::quad);
    GLINTFX_CHECK(list.painted(1).kind == glintfx::draw2d::piece_kind::frame);
}

// ---- R2D-CLIP-RECT C3a: the clip index of each piece, stamped by the list --------------------
#include <glintfx/core/rect.hpp>

#include "draw2d/clip_stack.hpp"

namespace {

using glintfx::gltfx_rect_screen;
using glintfx::draw2d::clip_box;
using glintfx::draw2d::clip_stack;

bool same_box(const clip_box &a, const clip_box &b) {
    return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h;
}

// Each of the six add calls stamps the clip index in force, so the box behind every piece is the
// pushed one. Read back through the stack (box_of), never by comparing the numbers.
void clip_is_stamped_on_every_add_kind() {
    clip_stack clips;
    clips.reset_frame(100, 60);
    piece_list list;
    list.attach_clips(&clips);
    clips.push(gltfx_rect_screen{gltfx_vec2_screen{10.0F, 5.0F}, gltfx_vec2_screen{20.0F, 7.0F}});
    const clip_box pushed{10, 5, 20, 7};
    const std::array<colored_pixel_vertex, 3> vertices{
        colored_pixel_vertex{gltfx_vec2_screen{1.0F, 1.0F}, gltfx_rgba{1.0F, 0.0F, 0.0F, 1.0F}},
        colored_pixel_vertex{gltfx_vec2_screen{2.0F, 1.0F}, gltfx_rgba{1.0F, 0.0F, 0.0F, 1.0F}},
        colored_pixel_vertex{gltfx_vec2_screen{2.0F, 2.0F}, gltfx_rgba{1.0F, 0.0F, 0.0F, 1.0F}}};
    const std::array<glintfx::draw2d::triangle_texture_read, 3> reads{};
    const std::array<glintfx::draw2d::frame_quad, 1> tiles{};
    GLINTFX_CHECK(list.add(marked(1), gltfx_rgba{1.0F, 1.0F, 1.0F, 1.0F}, 0));
    GLINTFX_CHECK(list.add_textured(marked(2), glintfx::draw2d::textured_quad_paint{7}, 0));
    GLINTFX_CHECK(list.add_shadow(marked(3), gltfx_rgba{0.0F, 0.0F, 0.0F, 0.5F}, 0));
    GLINTFX_CHECK(list.add_triangles(vertices, {}, 0));
    GLINTFX_CHECK(list.add_textured_triangles(
        glintfx::draw2d::textured_triangle_piece{
            glintfx::draw2d::textured_triangles{vertices, reads, {}}, 9},
        0));
    GLINTFX_CHECK(list.add_frame(glintfx::draw2d::frame_piece_input{tiles, 11, false}, 0));
    GLINTFX_CHECK_EQ(list.size(), std::size_t{6});
    for (std::size_t i = 0; i < list.size(); ++i) {
        GLINTFX_CHECK(same_box(clips.box_of(list.painted(i).clip), pushed));
    }
}

// No attach, or no clip in force: every piece is stamped 0, the default path, and push + pop
// with no piece between them interns nothing (the table stays empty).
void clip_is_zero_without_a_clip() {
    piece_list detached;
    GLINTFX_CHECK(detached.add(marked(1), gltfx_rgba{1.0F, 1.0F, 1.0F, 1.0F}, 0));
    GLINTFX_CHECK_EQ(detached.painted(0).clip, std::uint32_t{0});
    clip_stack clips;
    clips.reset_frame(100, 60);
    piece_list list;
    list.attach_clips(&clips);
    GLINTFX_CHECK(list.add(marked(2), gltfx_rgba{1.0F, 1.0F, 1.0F, 1.0F}, 0));
    GLINTFX_CHECK_EQ(list.painted(0).clip, std::uint32_t{0});
    clips.push(gltfx_rect_screen{gltfx_vec2_screen{0.0F, 0.0F}, gltfx_vec2_screen{5.0F, 5.0F}});
    clips.pop();
    GLINTFX_CHECK(same_box(clips.box_of(2), clip_box{})); // nothing interned: index 2 is void
}

// The stamp travels with the piece through the sort: a piece of a lower layer, submitted later
// under another clip, is painted first and keeps its own clip.
void clip_follows_the_piece_through_the_sort() {
    clip_stack clips;
    clips.reset_frame(100, 60);
    piece_list list;
    list.attach_clips(&clips);
    clips.push(gltfx_rect_screen{gltfx_vec2_screen{0.0F, 0.0F}, gltfx_vec2_screen{10.0F, 10.0F}});
    GLINTFX_CHECK(list.add(marked(1), gltfx_rgba{1.0F, 1.0F, 1.0F, 1.0F}, 1));
    clips.pop();
    clips.push(gltfx_rect_screen{gltfx_vec2_screen{50.0F, 0.0F}, gltfx_vec2_screen{10.0F, 10.0F}});
    GLINTFX_CHECK(list.add(marked(2), gltfx_rgba{1.0F, 1.0F, 1.0F, 1.0F}, 0));
    list.sort();
    GLINTFX_CHECK_EQ(list.painted(0).layer, 0);
    GLINTFX_CHECK(same_box(clips.box_of(list.painted(0).clip), clip_box{50, 0, 10, 10}));
    GLINTFX_CHECK(same_box(clips.box_of(list.painted(1).clip), clip_box{0, 0, 10, 10}));
}

} // namespace

GLINTFX_TEST(piece_list_clip_is_stamped_on_every_add_kind) { clip_is_stamped_on_every_add_kind(); }
GLINTFX_TEST(piece_list_clip_is_zero_without_a_clip) { clip_is_zero_without_a_clip(); }
GLINTFX_TEST(piece_list_clip_follows_the_piece_through_the_sort) {
    clip_follows_the_piece_through_the_sort();
}
