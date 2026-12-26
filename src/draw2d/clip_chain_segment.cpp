// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/clip_chain_segment.hpp"

// RED STUB (R2D-CLIP-SHAPE F3b4, GL-20): declared, not implemented yet. The segment tests must fail
// on assertions, not on compilation.
namespace glintfx::draw2d {

clip_chain_segment::clip_chain_segment(batch_allocator allocator, std::int32_t alignment,
                                       double surface_w, double surface_h) noexcept
    : allocator(allocator), alignment(alignment), surface_w(surface_w), surface_h(surface_h) {}

clip_chain_segment::~clip_chain_segment() = default;

void clip_chain_segment::begin_segment() noexcept {}

chain_result clip_chain_segment::add_chain(std::uint32_t index,
                                           std::span<const clip_shape> chain) noexcept {
    (void)index;
    (void)chain;
    return chain_result{};
}

std::uint32_t clip_chain_segment::offset_of(std::uint32_t index) const noexcept {
    (void)index;
    return 0;
}

std::span<const std::byte> clip_chain_segment::payload() const noexcept { return {}; }

} // namespace glintfx::draw2d
