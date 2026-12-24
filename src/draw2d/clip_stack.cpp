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
        return;
    }
    ++misuse_counts.pop_on_empty;
    ++refused;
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
    ++misuse_counts.table_full;
    return k_empty_index;
}

std::uint32_t clip_stack::unbalanced() const noexcept { return depth + overflow; }

const clip_misuse &clip_stack::misuse() const noexcept { return misuse_counts; }

} // namespace glintfx::draw2d
