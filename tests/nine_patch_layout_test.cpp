// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <type_traits>
#include <utility>

#include <glintfx/draw2d/nine_patch.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// nine_patch_layout_test.cpp - N1 of the nine-patch frame (R2D-NINEPATCH, docs/auditoria-api-
// nine-patch.md, section 11; GODS_LAWS.md GL-20, GL-26). The four public value types and the
// repeat enumeration of draw2d/nine_patch.hpp are a frozen layout: a field added, removed, retyped
// or reordered, a width that changes, or a mode whose number moves stops this file from compiling
// or from passing. Every expected size and offset is written from the primitive types (double,
// float, std::uint8_t), never from sizeof() of a nested type, so the same facts hold on every
// target (GL-04: Linux and Windows, 64-bit).
//
// The field counts come from the aggregate itself: a brace-initialization with N copies of
// any_field is accepted when N does not exceed the number of members, and rejected when it does.
// A member added at the end of a type can fit in its alignment padding, so size and offsets
// alone would not see it; the count does.

namespace {

constexpr std::size_t round_up(std::size_t value, std::size_t alignment) {
    return (value + alignment - 1) / alignment * alignment;
}

using slices_t = glintfx::gltfx_nine_patch_slices;
using widths_t = glintfx::gltfx_nine_patch_border_widths;
using patch_t = glintfx::gltfx_nine_patch;
using paint_t = glintfx::gltfx_nine_patch_paint;
using repeat_t = glintfx::gltfx_nine_patch_repeat;
using region_t = glintfx::gltfx_texture_region;

// Sizes, from the primitive types only.
constexpr std::size_t k_four_doubles = 4 * sizeof(double);
constexpr std::size_t k_slices_size = k_four_doubles;
constexpr std::size_t k_widths_size = k_four_doubles;
constexpr std::size_t k_patch_size =
    round_up(k_slices_size + k_widths_size + 3 * sizeof(std::uint8_t), alignof(double));
constexpr std::size_t k_rect_size = 4 * sizeof(double);
constexpr std::size_t k_region_size = round_up(k_rect_size + sizeof(std::uint8_t), alignof(double));
constexpr std::size_t k_rgba_size = 4 * sizeof(float);
constexpr std::size_t k_paint_patch_offset = k_region_size;
constexpr std::size_t k_paint_tint_offset = k_paint_patch_offset + k_patch_size;
constexpr std::size_t k_paint_size = round_up(k_paint_tint_offset + k_rgba_size, alignof(double));

// Field counting by brace-initialization. any_field converts to whatever member it initializes,
// so T{any_field, ...} with N arguments is well-formed exactly when N <= number of members.
struct any_field {
    // The probe must convert implicitly into each member type, or the brace initialization that
    // counts the members would never be accepted.
    // NOLINTNEXTLINE(misc-explicit-constructor) reason: an explicit conversion would stop the count
    template <class U> operator U() const;
};

template <class T, std::size_t... I>
constexpr bool brace_accepts(std::index_sequence<I...> /*unused*/) {
    return requires { T{(static_cast<void>(I), any_field{})...}; };
}

template <class T, std::size_t N = 0> constexpr std::size_t count_fields() {
    if constexpr (N < 8 && brace_accepts<T>(std::make_index_sequence<N + 1>{})) {
        return count_fields<T, N + 1>();
    } else {
        return N;
    }
}

// The sizes of the four frozen types, written from the primitives above.
static_assert(sizeof(slices_t) == k_slices_size,
              "gltfx_nine_patch_slices must stay four doubles (32 bytes)");
static_assert(sizeof(widths_t) == k_widths_size,
              "gltfx_nine_patch_border_widths must stay four doubles (32 bytes)");
static_assert(sizeof(patch_t) == k_patch_size,
              "gltfx_nine_patch must stay 72 bytes: a field added breaks the frozen layout");
static_assert(sizeof(paint_t) == k_paint_size,
              "gltfx_nine_patch_paint must stay 128 bytes: a field added breaks the frozen layout");

// C4: plain aggregates, trivially copyable, standard layout.
static_assert(std::is_aggregate_v<slices_t> && std::is_trivially_copyable_v<slices_t> &&
                  std::is_standard_layout_v<slices_t>,
              "gltfx_nine_patch_slices must stay a plain aggregate");
static_assert(std::is_aggregate_v<widths_t> && std::is_trivially_copyable_v<widths_t> &&
                  std::is_standard_layout_v<widths_t>,
              "gltfx_nine_patch_border_widths must stay a plain aggregate");
static_assert(std::is_aggregate_v<patch_t> && std::is_trivially_copyable_v<patch_t> &&
                  std::is_standard_layout_v<patch_t>,
              "gltfx_nine_patch must stay a plain aggregate");
static_assert(std::is_aggregate_v<paint_t> && std::is_trivially_copyable_v<paint_t> &&
                  std::is_standard_layout_v<paint_t>,
              "gltfx_nine_patch_paint must stay a plain aggregate");

// C13: each aggregate has exactly the number of members of the document (4, 4, 5 and 3).
static_assert(count_fields<slices_t>() == 4,
              "gltfx_nine_patch_slices must have exactly 4 members (top, right, bottom, left)");
static_assert(count_fields<widths_t>() == 4,
              "gltfx_nine_patch_border_widths must have exactly 4 members");
static_assert(count_fields<patch_t>() == 5,
              "gltfx_nine_patch must have exactly 5 members: a sixth breaks the frozen layout");
static_assert(count_fields<paint_t>() == 3,
              "gltfx_nine_patch_paint must have exactly 3 members (region, patch, tint)");

// C3: one row per member, the expected offset written from the frozen layout.
struct member_row {
    const char *name;
    std::size_t actual;
    std::size_t expected;
};

constexpr member_row k_member_rows[] = {
    {"slices.top", offsetof(slices_t, top), 0},
    {"slices.right", offsetof(slices_t, right), 8},
    {"slices.bottom", offsetof(slices_t, bottom), 16},
    {"slices.left", offsetof(slices_t, left), 24},
    {"border_widths.top", offsetof(widths_t, top), 0},
    {"border_widths.right", offsetof(widths_t, right), 8},
    {"border_widths.bottom", offsetof(widths_t, bottom), 16},
    {"border_widths.left", offsetof(widths_t, left), 24},
    {"nine_patch.slices", offsetof(patch_t, slices), 0},
    {"nine_patch.border_widths", offsetof(patch_t, border_widths), 32},
    {"nine_patch.repeat_horizontal", offsetof(patch_t, repeat_horizontal), 64},
    {"nine_patch.repeat_vertical", offsetof(patch_t, repeat_vertical), 65},
    {"nine_patch.fill_center", offsetof(patch_t, fill_center), 66},
    {"paint.region", offsetof(paint_t, region), 0},
    {"paint.patch", offsetof(paint_t, patch), 40},
    {"paint.tint", offsetof(paint_t, tint), 112},
};

// The table has one row per member of the four types, and no more and no less.
static_assert(std::size(k_member_rows) == count_fields<slices_t>() + count_fields<widths_t>() +
                                              count_fields<patch_t>() + count_fields<paint_t>(),
              "the member table must have one row per member of the four frozen types");
static_assert(k_paint_patch_offset == 40 && k_paint_tint_offset == 112,
              "the paint offsets written from the primitives must match the document");
static_assert(k_paint_size == 128, "gltfx_nine_patch_paint must be 128 bytes");

// C5: the repeat enumeration has base std::uint8_t and the values 0 to 3, appended only at the end.
// The switch has no default: a fifth enumerator is an unhandled case, and the warning is an error.
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic error "-Wswitch"
#elif defined(_MSC_VER)
#pragma warning(error : 4062)
#endif

constexpr std::uint8_t repeat_number(repeat_t mode) {
    switch (mode) {
    case repeat_t::stretch:
        return 0;
    case repeat_t::repeat:
        return 1;
    case repeat_t::rounded:
        return 2;
    case repeat_t::space:
        return 3;
    }
    return 255;
}

static_assert(std::is_same_v<std::underlying_type_t<repeat_t>, std::uint8_t>,
              "gltfx_nine_patch_repeat must stay a std::uint8_t enumeration");
static_assert(repeat_number(repeat_t::stretch) == 0 && repeat_number(repeat_t::repeat) == 1 &&
                  repeat_number(repeat_t::rounded) == 2 && repeat_number(repeat_t::space) == 3,
              "the four repeat modes must keep their numbers: renumbering breaks the layout");

} // namespace

// C2 and C3, at run time: the table is checked value by value, and the count is a floor that
// must be exact (GL-40): a number of rows other than 16 fails the case.
GLINTFX_TEST(nine_patch_members_sit_at_the_frozen_offsets) {
    int checked = 0;
    for (const member_row &row : k_member_rows) {
        GLINTFX_CHECK_EQ(row.actual, row.expected);
        ++checked;
    }
    GLINTFX_CHECK_EQ(checked, 16);
}

GLINTFX_TEST(nine_patch_repeat_modes_keep_their_numbers) {
    struct mode_row {
        repeat_t mode{};
        std::uint8_t expected{};
    };
    constexpr mode_row rows[] = {
        {repeat_t::stretch, 0},
        {repeat_t::repeat, 1},
        {repeat_t::rounded, 2},
        {repeat_t::space, 3},
    };
    int checked = 0;
    for (const mode_row &row : rows) {
        GLINTFX_CHECK_EQ(static_cast<std::uint8_t>(row.mode), row.expected);
        GLINTFX_CHECK_EQ(repeat_number(row.mode), row.expected);
        ++checked;
    }
    GLINTFX_CHECK_EQ(checked, 4);
}

// C6: the defaults of the paint, field by field. fill_center is off, as in CSS.
GLINTFX_TEST(nine_patch_paint_defaults_are_the_frozen_ones) {
    constexpr paint_t paint{};
    int checked = 0;
    const auto expect = [&checked](bool ok) {
        GLINTFX_CHECK(ok);
        ++checked;
    };
    expect(paint.patch.slices.top == 0.0);
    expect(paint.patch.slices.right == 0.0);
    expect(paint.patch.slices.bottom == 0.0);
    expect(paint.patch.slices.left == 0.0);
    expect(paint.patch.border_widths.top == 0.0);
    expect(paint.patch.border_widths.right == 0.0);
    expect(paint.patch.border_widths.bottom == 0.0);
    expect(paint.patch.border_widths.left == 0.0);
    expect(paint.patch.repeat_horizontal == repeat_t::stretch);
    expect(paint.patch.repeat_vertical == repeat_t::stretch);
    expect(!paint.patch.fill_center);
    expect(paint.tint.red == 1.0F);
    expect(paint.tint.green == 1.0F);
    expect(paint.tint.blue == 1.0F);
    expect(paint.tint.alpha == 1.0F);
    const region_t no_region{};
    expect(paint.region.source.corner.x == no_region.source.corner.x);
    expect(paint.region.source.corner.y == no_region.source.corner.y);
    expect(paint.region.source.size.x == no_region.source.size.x);
    expect(paint.region.source.size.y == no_region.source.size.y);
    expect(paint.region.mirror == no_region.mirror);
    GLINTFX_CHECK_EQ(checked, 20);
}
