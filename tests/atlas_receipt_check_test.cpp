// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>
#include <print>

#include <glintfx/draw2d/frame_2d_report.hpp>

#include "draw2d/texture_2d_impl.hpp"
#include "draw2d/texture_reader_check.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// atlas_receipt_check_test.cpp - the reasons draw_atlas_image() and its siblings give about who
// reads an atlas texture, in the order the call asks them (draw2d/texture_reader_check.hpp). One
// case per reason, then the pairs where the owner must win over the receipt, then the all-valid
// case. Pure: no GL, no window, no renderer; the renderer is only an address the check compares.

using glintfx::gltfx_draw_2d_refusal;
using glintfx::texture_2d_impl;
using glintfx::draw2d::refusal_of_atlas_reading;

namespace {

constexpr gltfx_draw_2d_refusal k_none = gltfx_draw_2d_refusal::none;
constexpr gltfx_draw_2d_refusal k_not_open = gltfx_draw_2d_refusal::texture_not_open;
constexpr gltfx_draw_2d_refusal k_other_renderer = gltfx_draw_2d_refusal::texture_other_renderer;
constexpr gltfx_draw_2d_refusal k_stale = gltfx_draw_2d_refusal::stale_region;
constexpr gltfx_draw_2d_refusal k_other_atlas = gltfx_draw_2d_refusal::region_other_atlas;

// Two renderers, by address only: the check compares the pointers and reads nothing through them.
const int k_mine = 1;
const int k_theirs = 2;

// A texture record whose owner is `owner`. The record is filled in place by each case, because
// texture_2d_impl owns kept texels and is not copied.
void set_owner(texture_2d_impl &texture, const void *owner) noexcept {
    texture.access.owner = owner;
}

} // namespace

// 1. A null texture, with a valid receipt: texture_not_open.
GLINTFX_TEST(atlas_receipt_check_texture_not_open_when_the_texture_is_null) {
    GLINTFX_CHECK(refusal_of_atlas_reading(nullptr, &k_mine, k_none) == k_not_open);
    std::println("atlas_receipt_check_test: texture_not_open conferido");
}

// 2. A texture of another renderer, with a valid receipt: texture_other_renderer.
GLINTFX_TEST(atlas_receipt_check_texture_other_renderer_when_the_owner_is_another) {
    texture_2d_impl texture;
    set_owner(texture, &k_theirs);
    GLINTFX_CHECK(refusal_of_atlas_reading(&texture, &k_mine, k_none) == k_other_renderer);
    std::println("atlas_receipt_check_test: texture_other_renderer conferido");
}

// 3. Our texture, with a stale receipt: stale_region.
GLINTFX_TEST(atlas_receipt_check_stale_region_when_our_texture_has_a_stale_receipt) {
    texture_2d_impl texture;
    set_owner(texture, &k_mine);
    GLINTFX_CHECK(refusal_of_atlas_reading(&texture, &k_mine, k_stale) == k_stale);
    std::println("atlas_receipt_check_test: stale_region conferido");
}

// 4. Our texture, with the receipt of another atlas: region_other_atlas.
GLINTFX_TEST(atlas_receipt_check_region_other_atlas_when_the_receipt_is_of_another_atlas) {
    texture_2d_impl texture;
    set_owner(texture, &k_mine);
    GLINTFX_CHECK(refusal_of_atlas_reading(&texture, &k_mine, k_other_atlas) == k_other_atlas);
    std::println("atlas_receipt_check_test: region_other_atlas conferido");
}

// 5. Our texture, with the receipt of a moved-from atlas: texture_not_open, from the receipt.
GLINTFX_TEST(atlas_receipt_check_texture_not_open_from_the_receipt_of_a_moved_atlas) {
    texture_2d_impl texture;
    set_owner(texture, &k_mine);
    GLINTFX_CHECK(refusal_of_atlas_reading(&texture, &k_mine, k_not_open) == k_not_open);
    std::println("atlas_receipt_check_test: texture_not_open do recibo conferido");
}

// 6. The owner wins over the receipt, for each pair of neighbours. Both pairs are printed before
// the checks, so a red shows what each pair gave, not only the first one that failed.
GLINTFX_TEST(atlas_receipt_check_the_owner_wins_over_the_receipt) {
    texture_2d_impl theirs;
    set_owner(theirs, &k_theirs);
    const gltfx_draw_2d_refusal pair_a = refusal_of_atlas_reading(&theirs, &k_mine, k_stale);
    const gltfx_draw_2d_refusal pair_b = refusal_of_atlas_reading(nullptr, &k_mine, k_other_atlas);
    std::println(
        "atlas_receipt_check_test: par 1 (outro desenhador, recibo velho) deu {} (quer {})",
        glintfx::gltfx_draw_2d_refusal_name(pair_a),
        glintfx::gltfx_draw_2d_refusal_name(k_other_renderer));
    std::println("atlas_receipt_check_test: par 2 (textura nula, outro atlas) deu {} (quer {})",
                 glintfx::gltfx_draw_2d_refusal_name(pair_b),
                 glintfx::gltfx_draw_2d_refusal_name(k_not_open));
    GLINTFX_CHECK(pair_a == k_other_renderer);
    GLINTFX_CHECK(pair_b == k_not_open);
}

// 7. Everything valid: none. A current receipt and our own texture give no reason.
GLINTFX_TEST(atlas_receipt_check_everything_valid_gives_none) {
    texture_2d_impl texture;
    set_owner(texture, &k_mine);
    GLINTFX_CHECK(refusal_of_atlas_reading(&texture, &k_mine, k_none) == k_none);
    std::println("atlas_receipt_check_test: tudo valido conferido");
}

// GL-40: this file prints how many of its own cases it checked, from the registry, so a count of
// zero (a sweep that saw nothing) is a red and not a quiet pass.
GLINTFX_TEST(atlas_receipt_check_prints_how_many_of_its_cases_it_checked) {
    std::size_t mine = 0;
    for (const auto &entry : glintfx::test::all_cases()) {
        if (entry.name.starts_with("atlas_receipt_check_")) {
            ++mine;
        }
    }
    std::println("atlas_receipt_check_test: {} casos conferidos deste arquivo", mine);
    GLINTFX_CHECK(mine >= std::size_t{7});
}
