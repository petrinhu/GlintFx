// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/clip_stack.hpp"

#include <algorithm>
#include <cstddef>

// draw2d/clip_stack.cpp - R2D-CLIP-RECT C2, the implementation of the rules in clip_stack.hpp.
// The table slot of an index is (index - 1): slot 0 is the reserved empty clip, so entry_count
// counts the reserved slot too, and the index of the last used slot equals entry_count.

namespace glintfx::draw2d {
namespace {

constexpr std::uint32_t k_empty_index = 1;

bool same_box(const clip_box &a, const clip_box &b) noexcept {
    return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h;
}

// The first refusal of the frame, in time: the earliest one keeps its name.
void note_first(gltfx_clip_refusal &first, gltfx_clip_refusal reason) noexcept {
    if (first == gltfx_clip_refusal::none) {
        first = reason;
    }
}

// The index of a box already in the table, or 0 when it is not there. Slot s has index s + 1, and
// slot 0 (the reserved empty clip) is never searched: an empty box never reaches the table.
// Linear, no allocation: the table is bounded by clip_index_capacity.
std::uint32_t find_in_table(const std::array<clip_box, clip_index_capacity> &entries,
                            std::uint32_t entry_count, const clip_box &box) noexcept {
    for (std::uint32_t slot = 1; slot < entry_count; ++slot) {
        if (same_box(entries[slot], box)) {
            return slot + 1;
        }
    }
    return 0;
}

} // namespace

void clip_stack::reset_frame(std::int32_t width, std::int32_t height) noexcept {
    surface_width = std::max(width, 0);
    surface_height = std::max(height, 0);
    depth = 0;
    overflow = 0;
    misuse_counts = clip_misuse{};
    refused = 0;
    first_in_frame = gltfx_clip_refusal::none;
    refused_open = 0;
    begin_segment();
}

void clip_stack::begin_segment() noexcept {
    entries[0] = clip_box{};
    entry_count = 1;
    cache_valid = false;
}

void clip_stack::push(const gltfx_rect_screen &rect) noexcept {
    cache_valid = false;
    const clip_snap snap = snap_rect_to_pixels(rect, surface_width, surface_height);
    const bool invalid = snap.refusal != clip_refusal::none;
    const bool beyond_ceiling = depth == clip_stack_depth_ceiling;
    if (invalid) {
        ++misuse_counts.invalid[static_cast<std::size_t>(snap.refusal)];
        note_first(first_in_frame, gltfx_clip_refusal::invalid_value);
    } else if (beyond_ceiling) {
        note_first(first_in_frame, gltfx_clip_refusal::too_deep);
    }
    if (invalid || beyond_ceiling) {
        ++refused; // one CALL, even when it is both invalid and beyond the ceiling
    }
    if (beyond_ceiling) {
        // Held back: the clip is empty until the matching pop, and nothing is stored.
        ++overflow;
        ++misuse_counts.depth_ceiling;
        return;
    }
    frames[depth] = intersect_clip(current(), snap.box);
    refused_entry[depth] = invalid;
    if (invalid) {
        ++refused_open;
    }
    ++depth;
}

void clip_stack::pop() noexcept {
    cache_valid = false;
    if (overflow > 0) {
        --overflow;
        return;
    }
    if (depth > 0) {
        --depth;
        if (refused_entry[depth]) {
            refused_entry[depth] = false;
            --refused_open;
        }
        return;
    }
    ++misuse_counts.pop_on_empty;
    ++refused;
    note_first(first_in_frame, gltfx_clip_refusal::pop_on_empty);
}

clip_box clip_stack::box_of(std::uint32_t index) const noexcept {
    if (index == 0) {
        return surface_clip_box(surface_width, surface_height);
    }
    if (index == k_empty_index || index > entry_count) {
        return clip_box{};
    }
    return entries[index - 1];
}

std::uint32_t clip_stack::refused_calls() const noexcept { return refused; }

clip_box clip_stack::current() const noexcept {
    if (overflow > 0) {
        return clip_box{};
    }
    if (depth == 0) {
        return surface_clip_box(surface_width, surface_height);
    }
    return frames[depth - 1];
}

std::uint32_t clip_stack::current_index() noexcept {
    if (cache_valid) {
        return cached_index;
    }
    cached_index = (depth == 0 && overflow == 0) ? 0 : intern_current();
    cache_valid = true;
    return cached_index;
}

std::uint32_t clip_stack::intern_current() noexcept {
    // A push already refused (invalid, or without a slot earlier) stays under the empty clip, in
    // this segment or a later one: its pieces add nothing to the counts.
    if (depth > 0 && refused_entry[depth - 1]) {
        return k_empty_index;
    }
    const clip_box box = current();
    if (is_empty_clip(box)) {
        return k_empty_index;
    }
    const std::uint32_t found = find_in_table(entries, entry_count, box);
    if (found != 0) {
        return found;
    }
    if (entry_count < clip_index_capacity) {
        entries[entry_count] = box;
        ++entry_count;
        return entry_count;
    }
    // The first piece of this push that finds no slot: one count for the push (contract of
    // table_full), and the push is marked so that the later pieces under it count nothing.
    if (depth > 0) {
        refused_entry[depth - 1] = true;
        ++refused_open;
        ++misuse_counts.table_full;
        note_first(first_in_frame, gltfx_clip_refusal::table_full);
    }
    return k_empty_index;
}

std::uint32_t clip_stack::unbalanced() const noexcept { return depth + overflow; }

const clip_misuse &clip_stack::misuse() const noexcept { return misuse_counts; }

std::uint32_t clip_stack::refusals_in_frame() const noexcept {
    return refused + misuse_counts.table_full + (depth - refused_open);
}

gltfx_clip_refusal clip_stack::first_refusal() const noexcept {
    if (first_in_frame != gltfx_clip_refusal::none) {
        return first_in_frame;
    }
    return depth > refused_open ? gltfx_clip_refusal::left_open : gltfx_clip_refusal::none;
}

} // namespace glintfx::draw2d
