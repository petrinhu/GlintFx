// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/clip_chain_segment.hpp"

#include <algorithm>
#include <cstring>

#include "draw2d/clip_shape_buffer.hpp"

// draw2d/clip_chain_segment.cpp - R2D-CLIP-SHAPE, slice F3b4: the payload of a segment's chains.
// The growth is doubling through the batch allocator, and a refusal changes nothing that payload()
// shows.
namespace glintfx::draw2d {

namespace {

constexpr std::size_t k_block_bytes = sizeof(clip_block);
constexpr std::size_t k_header_and_shape_bytes = 16;
constexpr std::size_t k_shape_bytes = sizeof(clip_block_shape);
// In the offset table: the block refused this index. No payload reaches this offset.
constexpr std::uint32_t k_chain_offset_refused = k_chain_offset_unavailable - 1;

// The next multiple of `alignment` at or after `offset`; a non-positive alignment is no rounding.
std::size_t aligned_start(std::size_t offset, std::int32_t alignment) noexcept {
    if (alignment <= 0) {
        return offset;
    }
    const auto step = static_cast<std::size_t>(alignment);
    return (offset + step - 1) / step * step;
}

} // namespace

clip_chain_segment::clip_chain_segment(batch_allocator allocator, std::int32_t alignment,
                                       double surface_w, double surface_h) noexcept
    : allocator(allocator), alignment(alignment), surface_w(surface_w), surface_h(surface_h) {}

clip_chain_segment::~clip_chain_segment() {
    if (bytes != nullptr) {
        allocator.release(bytes);
    }
    if (offsets != nullptr) {
        allocator.release(offsets);
    }
}

void clip_chain_segment::retarget(std::int32_t new_alignment, double new_surface_w,
                                  double new_surface_h) noexcept {
    alignment = new_alignment;
    surface_w = new_surface_w;
    surface_h = new_surface_h;
}

void clip_chain_segment::begin_segment() noexcept {
    used = 0;
    reach = 0;
    std::fill(offsets, offsets + offset_capacity, k_chain_offset_unavailable);
}

// Grows the payload to at least `needed` bytes, doubling. False, with the old block kept, on
// refusal.
bool clip_chain_segment::grow_payload(std::size_t needed) noexcept {
    if (needed <= capacity) {
        return true;
    }
    const std::size_t wanted = std::max(needed, capacity * 2);
    void *grown = allocator.reallocate(bytes, wanted);
    if (grown == nullptr) {
        return false;
    }
    bytes = static_cast<std::byte *>(grown);
    capacity = wanted;
    return true;
}

// Grows the offset table to at least `entries`, the new entries unavailable. False on refusal.
bool clip_chain_segment::grow_table(std::size_t entries) noexcept {
    if (entries <= offset_capacity) {
        return true;
    }
    const std::size_t wanted = std::max(entries, offset_capacity * 2);
    void *grown = allocator.reallocate(offsets, wanted * sizeof(std::uint32_t));
    if (grown == nullptr) {
        return false;
    }
    offsets = static_cast<std::uint32_t *>(grown);
    std::fill(offsets + offset_capacity, offsets + wanted, k_chain_offset_unavailable);
    offset_capacity = wanted;
    return true;
}

// The answer for an index already in the table.
chain_result clip_chain_segment::decided(std::uint32_t entry) noexcept {
    if (entry == k_chain_offset_refused) {
        return chain_result{.offset = 0, .status = chain_status::chain_refused};
    }
    return chain_result{.offset = entry, .status = chain_status::packed};
}

chain_result clip_chain_segment::add_chain(std::uint32_t index,
                                           std::span<const clip_shape> chain) noexcept {
    if (index < offset_capacity && offsets[index] != k_chain_offset_unavailable) {
        return decided(offsets[index]);
    }
    clip_block block{};
    if (!clip_block_fill(chain, surface_w, surface_h, block)) {
        // Remembered when there is room for it; without room the next call reduces again.
        if (grow_table(static_cast<std::size_t>(index) + 1)) {
            offsets[index] = k_chain_offset_refused;
        }
        return chain_result{.offset = 0, .status = chain_status::chain_refused};
    }
    const std::size_t start = aligned_start(used, alignment);
    const std::size_t chain_bytes =
        k_header_and_shape_bytes + k_shape_bytes * static_cast<std::size_t>(block.count);
    if (!grow_payload(start + k_block_bytes) || !grow_table(static_cast<std::size_t>(index) + 1)) {
        return chain_result{.offset = 0, .status = chain_status::allocator_refused};
    }
    std::memset(bytes + start, 0, k_block_bytes);
    std::memcpy(bytes + start, &block, chain_bytes);
    offsets[index] = static_cast<std::uint32_t>(start);
    used = start + chain_bytes;
    reach = std::max(reach, start + k_block_bytes);
    return chain_result{.offset = static_cast<std::uint32_t>(start),
                        .status = chain_status::packed};
}

std::uint32_t clip_chain_segment::offset_of(std::uint32_t index) const noexcept {
    if (index >= offset_capacity || offsets[index] == k_chain_offset_refused) {
        return k_chain_offset_unavailable;
    }
    return offsets[index];
}

std::span<const std::byte> clip_chain_segment::payload() const noexcept {
    return std::span<const std::byte>(bytes, reach);
}

} // namespace glintfx::draw2d
