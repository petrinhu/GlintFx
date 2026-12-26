// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "draw2d/clip_shape.hpp"
#include "draw2d/pod_buffer.hpp"

// draw2d/clip_chain_segment.hpp - R2D-CLIP-SHAPE, slice F3b4 (decision of the CTO, 26/12 03:07,
// option (b), no new ceiling): the payload of one segment's chains, sent ONCE to the uniform
// buffer. No GL. Internal, not frozen ABI.
//
// THE PAYLOAD. Each chain of the segment is packed at its own offset, aligned to the alignment the
// driver reports (aligned_offset, clip_block_binding.hpp). A chain occupies its header and its
// shapes (16 + 64 * count bytes); the segment ends with a tail pad so that a binding of
// sizeof(clip_block) bytes at the last offset stays inside the buffer. The payload grows by
// doubling through the batch allocator and never shrinks.
//
// THE TABLE. One uint32 offset per clip index of the segment, grown through the same allocator. An
// index not packed in this segment has no offset.
//
// REFUSAL. An allocator refusal changes nothing and is reported as allocator_refused: the caller
// draws no piece under that clip (clip_index_unavailable). A chain the block cannot take (an
// invalid or unreducible shape, or more than 64 shapes) is reported as chain_refused and packs
// nothing: the caller draws under the empty clip.

namespace glintfx::draw2d {

inline constexpr std::uint32_t k_chain_offset_unavailable = 0xFFFFFFFFU;

enum class chain_status : std::uint8_t {
    packed = 0,
    allocator_refused = 1,
    chain_refused = 2,
};

struct chain_result {
    std::uint32_t offset = 0;
    chain_status status = chain_status::packed;
};

class clip_chain_segment {
  public:
    clip_chain_segment(batch_allocator allocator, std::int32_t alignment, double surface_w,
                       double surface_h) noexcept;
    ~clip_chain_segment();
    clip_chain_segment(const clip_chain_segment &) = delete;
    clip_chain_segment &operator=(const clip_chain_segment &) = delete;
    clip_chain_segment(clip_chain_segment &&) = delete;
    clip_chain_segment &operator=(clip_chain_segment &&) = delete;

    // The alignment and the surface the next chains are packed for. Call before begin_segment():
    // chains already packed are not repacked.
    void retarget(std::int32_t new_alignment, double new_surface_w, double new_surface_h) noexcept;

    // Segment start: packs nothing, forgets every offset, keeps the memory.
    void begin_segment() noexcept;

    // Packs the chain of clip index `index` at the next aligned offset. An index already packed or
    // refused in this segment gets the same answer, and nothing is reduced again.
    [[nodiscard]] chain_result add_chain(std::uint32_t index,
                                         std::span<const clip_shape> chain) noexcept;

    // The offset of an index packed in this segment, or k_chain_offset_unavailable.
    [[nodiscard]] std::uint32_t offset_of(std::uint32_t index) const noexcept;

    // The bytes to send, tail pad included. Empty before the first chain.
    [[nodiscard]] std::span<const std::byte> payload() const noexcept;

  private:
    [[nodiscard]] static chain_result decided(std::uint32_t entry) noexcept;
    [[nodiscard]] bool grow_payload(std::size_t needed) noexcept;
    [[nodiscard]] bool grow_table(std::size_t entries) noexcept;

    batch_allocator allocator;
    std::int32_t alignment;
    double surface_w;
    double surface_h;
    std::byte *bytes = nullptr;
    std::size_t capacity = 0;
    std::size_t used = 0;  // the end of the last chain, before the tail pad
    std::size_t reach = 0; // the largest offset + sizeof(clip_block) packed so far
    std::uint32_t *offsets = nullptr;
    std::size_t offset_capacity = 0;
};

} // namespace glintfx::draw2d
