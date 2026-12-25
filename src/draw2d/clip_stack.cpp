// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/clip_stack.hpp"

#include <algorithm>
#include <cstddef>

// draw2d/clip_stack.cpp - R2D-CLIP-RECT C2 (D1), the implementation of the rules in clip_stack.hpp.
// The entry of an index is (index - 1): entries[0] is the reserved empty clip, so entry k (k >= 1)
// is index k + 1, and entries.size counts the reserved entry too.

namespace glintfx::draw2d {
namespace {

constexpr std::uint32_t k_empty_index = 1;
constexpr std::size_t k_first_slot_count = 16; // a power of two

bool same_box(const clip_box &a, const clip_box &b) noexcept {
    return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h;
}

// The first refusal of the frame, in time: the earliest one keeps its name.
void note_first(gltfx_clip_refusal &first, gltfx_clip_refusal reason) noexcept {
    if (first == gltfx_clip_refusal::none) {
        first = reason;
    }
}

// Mixes the four fields of a box into a 32-bit hash. Unsigned wrap-around is the defined behaviour.
std::size_t hash_box(const clip_box &box) noexcept {
    std::uint32_t h = static_cast<std::uint32_t>(box.x) * 0x9E3779B1u;
    h = (h ^ static_cast<std::uint32_t>(box.y)) * 0x85EBCA77u;
    h = (h ^ static_cast<std::uint32_t>(box.w)) * 0xC2B2AE3Du;
    h = (h ^ static_cast<std::uint32_t>(box.h)) * 0x27D4EB2Fu;
    h ^= h >> 15;
    return static_cast<std::size_t>(h);
}

} // namespace

clip_stack::clip_stack(batch_allocator allocator_in) noexcept : allocator(allocator_in) {}

clip_stack::~clip_stack() {
    allocator.release(entries.data);
    allocator.release(slots);
}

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
    // The stored boxes are void; the memory stays. Bumping the generation kills every slot at once.
    entries.size = 0;
    if (generation == std::numeric_limits<std::uint32_t>::max()) {
        std::fill_n(slots, slot_count, lookup_slot{});
        generation = 1;
    } else {
        ++generation;
    }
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

// RED STUB (R2D-CLIP-SHAPE F2, GL-20): declared, not implemented yet. The chain tests must fail.
void clip_stack::push_shape(const clip_shape &, const clip_shape_extent &, clip_refusal) noexcept {}

std::uint32_t clip_stack::chain_length() const noexcept { return 0; }

std::span<const clip_shape> clip_stack::chain_of(std::uint32_t) const noexcept { return {}; }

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
    if (index == k_empty_index || index > entries.size) {
        return clip_box{};
    }
    return entries.data[index - 1];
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
    if (depth == 0 && overflow == 0) {
        cached_index = 0;
        cache_valid = true;
        return 0;
    }
    const std::uint32_t index = intern_current();
    if (index == clip_index_unavailable) {
        return index; // not cached: the next piece asks again
    }
    cached_index = index;
    cache_valid = true;
    return index;
}

std::uint32_t clip_stack::intern_current() noexcept {
    // A push already refused (invalid) stays under the empty clip, in this segment or a later one:
    // its pieces add nothing to the counts.
    if (depth > 0 && refused_entry[depth - 1]) {
        return k_empty_index;
    }
    const clip_box box = current();
    if (is_empty_clip(box)) {
        return k_empty_index;
    }
    if (entries.size == 0 && !start_entries()) {
        return clip_index_unavailable;
    }
    const std::uint32_t found = find_in_table(box);
    if (found != 0) {
        return found;
    }
    // A new clip: the entry first, then the lookup slot, so that a refusal changes nothing.
    if (!ensure_room<clip_box>(allocator, entries, 1) || !grow_slots()) {
        return clip_index_unavailable;
    }
    const auto entry = static_cast<std::uint32_t>(entries.size);
    entries.data[entries.size] = box;
    ++entries.size;
    insert_slot(box, entry);
    return entry + 1;
}

bool clip_stack::start_entries() noexcept {
    if (!ensure_room<clip_box>(allocator, entries, 1)) {
        return false;
    }
    entries.data[0] = clip_box{}; // the reserved empty clip, index 1
    entries.size = 1;
    return true;
}

// Doubles the lookup index when it would be more than half full with the new entry. The live
// entries of this segment are rehashed into the new block; the old block is released after that.
bool clip_stack::grow_slots() noexcept {
    if (2 * (entries.size + 1) <= slot_count) {
        return true;
    }
    const std::size_t next = slot_count == 0 ? k_first_slot_count : slot_count * 2;
    if (next > std::numeric_limits<std::size_t>::max() / sizeof(lookup_slot)) {
        return false;
    }
    auto *fresh =
        static_cast<lookup_slot *>(allocator.reallocate(nullptr, next * sizeof(lookup_slot)));
    if (fresh == nullptr) {
        return false; // the old index is untouched
    }
    std::fill_n(fresh, next, lookup_slot{}); // generation 0 is dead
    lookup_slot *old = slots;
    slots = fresh;
    slot_count = next;
    for (std::size_t entry = 1; entry < entries.size; ++entry) {
        insert_slot(entries.data[entry], static_cast<std::uint32_t>(entry));
    }
    allocator.release(old);
    return true;
}

// The index (not the entry) of a box already in this segment, or 0 when it is not there.
std::uint32_t clip_stack::find_in_table(const clip_box &box) const noexcept {
    if (slot_count == 0) {
        return 0;
    }
    const std::size_t mask = slot_count - 1;
    std::size_t at = hash_box(box) & mask;
    for (;;) {
        const lookup_slot &slot = slots[at];
        if (slot.generation != generation) {
            return 0; // a dead slot ends the probe: the index is never full
        }
        if (same_box(entries.data[slot.entry], box)) {
            return slot.entry + 1;
        }
        at = (at + 1) & mask;
    }
}

void clip_stack::insert_slot(const clip_box &box, std::uint32_t entry) noexcept {
    const std::size_t mask = slot_count - 1;
    std::size_t at = hash_box(box) & mask;
    while (slots[at].generation == generation) {
        at = (at + 1) & mask;
    }
    slots[at] = lookup_slot{generation, entry};
}

std::uint32_t clip_stack::unbalanced() const noexcept { return depth + overflow; }

const clip_misuse &clip_stack::misuse() const noexcept { return misuse_counts; }

std::uint32_t clip_stack::refusals_in_frame() const noexcept {
    return refused + (depth - refused_open);
}

gltfx_clip_refusal clip_stack::first_refusal() const noexcept {
    if (first_in_frame != gltfx_clip_refusal::none) {
        return first_in_frame;
    }
    return depth > refused_open ? gltfx_clip_refusal::left_open : gltfx_clip_refusal::none;
}

} // namespace glintfx::draw2d
