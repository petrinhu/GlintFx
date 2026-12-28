// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "gfss/value_list_interp.hpp"

#include <array>
#include <cstddef>

#include <glintfx/gfss/keyword.hpp>

#include "gfss/property_value_contract.hpp"
#include "shorthand_four_sides.hpp"

// ANIM-INTERPOLATE IN-3, round 1 correction (cto-interp-in3.md, section 8.2).
// The layer above the pair: it takes the whole value list of a declaration,
// takes the mark out of each side, checks the 1 to 4 arity, pairs the sides
// by the CSS distribution (component_index_for_side), then decides the list
// as one. Discrete wins over refused, and refused wins over interpolable.
namespace glintfx::style::detail {
namespace {

using glintfx::style::gltfx_gfss_keyword;
using glintfx::style::gltfx_gfss_property;
using glintfx::style::gltfx_gfss_value;
using glintfx::style::gltfx_gfss_value_kind;

// The table of marks: one row. A mark is a word that is not a value, so it
// leaves the list before the arity is counted (CSS Backgrounds 3, the
// border-image-slice `fill` keyword).
struct mark_row {
    gltfx_gfss_property property;
    gltfx_gfss_keyword keyword;
};

constexpr std::array<mark_row, 1> k_list_marks{{
    {gltfx_gfss_property::border_image_slice, gltfx_gfss_keyword::fill},
}};

// A contract that holds up to four values can be laid out on four sides.
// Checked once, at compile time, over the whole registry.
consteval bool every_non_comma_contract_fits_four_sides() {
    for (const property_value_contract &c : k_property_value_contracts) {
        if (!c.comma_separated && c.max_count > 4) {
            return false;
        }
    }
    return true;
}
static_assert(every_non_comma_contract_fits_four_sides(),
              "a non-comma contract with more than four values needs a new side layout");

// The components of one side, with at most one mark taken out. `count` may
// exceed the array; the arity check refuses that before any index is used.
struct side_components {
    std::array<gltfx_gfss_value, 4> values{};
    std::size_t count = 0;
    bool marked = false;
};

// One pair of components, one from each side, to be classified together.
struct component_pair {
    gltfx_gfss_value from{};
    gltfx_gfss_value to{};
};

using slot_pairs = std::array<component_pair, 4>;

// The decided shape of a list: the classified slots, how many of them count,
// and whether both ends carried the mark. One value, so the blend takes three
// parameters instead of five.
struct slot_plan {
    slot_pairs pairs{};
    std::size_t slots = 0;
    bool marked = false;
};

side_components strip_mark(gltfx_gfss_property property,
                           std::span<const gltfx_gfss_value> list) noexcept {
    side_components side;
    for (const gltfx_gfss_value &value : list) {
        if (!side.marked && is_list_mark(property, value)) {
            side.marked = true;
            continue;
        }
        if (side.count < side.values.size()) {
            side.values[side.count] = value;
        }
        ++side.count;
    }
    return side;
}

bool within_arity(const property_value_contract &c, std::size_t count) noexcept {
    return count >= c.min_count && count <= c.max_count && count <= 4;
}

// The fill mark as a value of the result. The word has static storage, so the
// result never points into the caller's declaration.
gltfx_gfss_value mark_value() noexcept {
    gltfx_gfss_value value{};
    value.kind = gltfx_gfss_value_kind::keyword;
    value.keyword_text = glintfx::style::gltfx_gfss_keyword_name(gltfx_gfss_keyword::fill);
    return value;
}

// Four-sides contracts pair side i of each list by the CSS distribution; a
// one-value contract pairs its single component with the other's.
slot_pairs pair_slots(const side_components &from, const side_components &to,
                      std::size_t slots) noexcept {
    slot_pairs out{};
    for (std::size_t i = 0; i < slots; ++i) {
        const std::size_t from_index = slots == 4 ? component_index_for_side(from.count, i) : 0;
        const std::size_t to_index = slots == 4 ? component_index_for_side(to.count, i) : 0;
        out[i] = component_pair{from.values[from_index], to.values[to_index]};
    }
    return out;
}

// Discrete wins at once: the standard never interpolates that slot. Otherwise
// the first refusal names the list, and only then is the list interpolable.
pair_outcome combine_outcomes(gltfx_gfss_property property, const slot_pairs &pairs,
                              std::size_t slots) noexcept {
    pair_outcome combined{pair_verdict::interpolable, pair_reason::none};
    for (std::size_t i = 0; i < slots; ++i) {
        const pair_outcome got = classify_value_pair(property, pairs[i].from, pairs[i].to);
        if (got.verdict == pair_verdict::discrete) {
            return got;
        }
        if (got.verdict == pair_verdict::refused_pending &&
            combined.verdict == pair_verdict::interpolable) {
            combined = got;
        }
    }
    return combined;
}

std::expected<value_list_result, pair_outcome>
blend_slots(gltfx_gfss_property property, const slot_plan &plan, double t) noexcept {
    value_list_result out;
    for (std::size_t i = 0; i < plan.slots; ++i) {
        auto blended = interpolate_value(property, plan.pairs[i].from, plan.pairs[i].to, t);
        if (!blended) {
            return std::unexpected(blended.error());
        }
        // operator* instead of value(): the error branch above already returned, and
        // value() may throw bad_expected_access, which must not leave this noexcept function.
        out.values[i] = *blended;
    }
    out.count = plan.slots;
    if (plan.marked) {
        out.values[out.count] = mark_value();
        ++out.count;
    }
    return out;
}

} // namespace

bool is_list_mark(gltfx_gfss_property property, const gltfx_gfss_value &value) noexcept {
    if (value.kind != gltfx_gfss_value_kind::keyword) {
        return false;
    }
    for (const mark_row &row : k_list_marks) {
        if (row.property == property &&
            value.keyword_text == glintfx::style::gltfx_gfss_keyword_name(row.keyword)) {
            return true;
        }
    }
    return false;
}

std::expected<value_list_result, pair_outcome>
interpolate_value_list(gltfx_gfss_property property, std::span<const gltfx_gfss_value> from,
                       std::span<const gltfx_gfss_value> to, double t) noexcept {
    const property_value_contract contract = property_value_contract_for(property);
    if (contract.comma_separated) {
        return std::unexpected(
            pair_outcome{pair_verdict::refused_pending, pair_reason::outside_arity});
    }
    const side_components from_side = strip_mark(property, from);
    const side_components to_side = strip_mark(property, to);
    if (from_side.marked != to_side.marked) {
        return std::unexpected(pair_outcome{pair_verdict::discrete, pair_reason::none});
    }
    if (!within_arity(contract, from_side.count) || !within_arity(contract, to_side.count)) {
        return std::unexpected(
            pair_outcome{pair_verdict::refused_pending, pair_reason::outside_arity});
    }
    const std::size_t slots = contract.max_count == 4 ? 4 : 1;
    const slot_pairs pairs = pair_slots(from_side, to_side, slots);
    const pair_outcome verdict = combine_outcomes(property, pairs, slots);
    if (verdict.verdict != pair_verdict::interpolable) {
        return std::unexpected(verdict);
    }
    const slot_plan plan{pairs, slots, from_side.marked};
    return blend_slots(property, plan, t);
}

} // namespace glintfx::style::detail
