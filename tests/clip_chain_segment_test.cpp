// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <span>
#include <vector>

#include "draw2d/clip_chain_segment.hpp"
#include "draw2d/clip_shape.hpp"
#include "draw2d/pod_buffer.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// clip_chain_segment_test.cpp - R2D-CLIP-SHAPE, slice F3b4 (CTO decision 26/12 03:07, option (b)):
// the payload of a segment's chains, offsets, table and refusals. Every expected value is a literal
// or a hand computation from the geometry, never copied from the packing code (GL-20). The
// allocator is a counting one, so a refusal is proved by the payload that did not change.

namespace {

using glintfx::draw2d::batch_allocator;
using glintfx::draw2d::chain_result;
using glintfx::draw2d::chain_status;
using glintfx::draw2d::clip_chain_segment;
using glintfx::draw2d::clip_shape;
using glintfx::draw2d::clip_shape_edge;
using glintfx::draw2d::k_chain_offset_unavailable;

constexpr std::int32_t k_alignment = 256;
constexpr double k_surface_w = 100.0;
constexpr double k_surface_h = 60.0;
constexpr std::size_t k_clip_block_bytes = 4112; // sizeof(clip_block): the header plus 64 shapes

bool refuse_growth = false;

void *counting_reallocate(void *block, std::size_t bytes) noexcept {
    if (refuse_growth) {
        return nullptr;
    }
    return std::realloc(block, bytes);
}

void counting_release(void *block) noexcept { std::free(block); }

batch_allocator counting_allocator() {
    return batch_allocator{&counting_reallocate, &counting_release};
}

clip_shape rect() {
    clip_shape s{};
    s.x = 0.0;
    s.y = 0.0;
    s.w = 100.0;
    s.h = 60.0;
    s.edge = clip_shape_edge::hard;
    return s;
}

std::int32_t int_at(std::span<const std::byte> bytes, std::size_t at) {
    std::int32_t value = 0;
    std::memcpy(&value, bytes.data() + at, sizeof value);
    return value;
}

// --- Two chains: the first at 0 (16 + 64 bytes, its header and one shape), the second at the next
//     multiple of 256 after 80 bytes, which is 256. The payload ends at 256 + 4112. ---

void chains_pack_at_aligned_offsets() {
    refuse_growth = false;
    clip_chain_segment segment(counting_allocator(), k_alignment, k_surface_w, k_surface_h);
    const clip_shape one[1] = {rect()};
    const clip_shape two[2] = {rect(), rect()};
    const chain_result first = segment.add_chain(2, one);
    GLINTFX_CHECK(first.status == chain_status::packed);
    GLINTFX_CHECK(first.offset == 0);
    const chain_result second = segment.add_chain(3, two);
    GLINTFX_CHECK(second.status == chain_status::packed);
    GLINTFX_CHECK(second.offset == 256);
    GLINTFX_CHECK(segment.offset_of(2) == 0);
    GLINTFX_CHECK(segment.offset_of(3) == 256);
    GLINTFX_CHECK(segment.payload().size() == 256 + k_clip_block_bytes);
    GLINTFX_CHECK(int_at(segment.payload(), 256) == 2); // the header count of the second chain
}

// --- Three hundred one-shape chains: each occupies 80 bytes, so each starts at the next multiple
// of
//     256, and chain i starts at 256 * i. The payload is 256 * 299 + 4112 bytes. ---

void three_hundred_chains_stride_by_alignment() {
    refuse_growth = false;
    clip_chain_segment segment(counting_allocator(), k_alignment, k_surface_w, k_surface_h);
    const clip_shape one[1] = {rect()};
    for (std::uint32_t i = 0; i < 300; ++i) {
        const chain_result r = segment.add_chain(2 + i, one);
        GLINTFX_CHECK(r.status == chain_status::packed);
        GLINTFX_CHECK(r.offset == 256U * i);
    }
    GLINTFX_CHECK(segment.offset_of(2 + 299) == 256U * 299U);
    GLINTFX_CHECK(segment.payload().size() == std::size_t{256} * 299 + k_clip_block_bytes);
}

// --- The allocator refuses the growth: nothing is packed, the payload stays empty, the refusal
// says so. ---

void allocator_refusal_packs_nothing() {
    refuse_growth = true;
    clip_chain_segment segment(counting_allocator(), k_alignment, k_surface_w, k_surface_h);
    const clip_shape one[1] = {rect()};
    const chain_result r = segment.add_chain(2, one);
    GLINTFX_CHECK(r.status == chain_status::allocator_refused);
    GLINTFX_CHECK(segment.offset_of(2) == k_chain_offset_unavailable);
    GLINTFX_CHECK(segment.payload().empty());
    refuse_growth = false;
}

// --- A chain the block refuses (a NaN corner) packs nothing and says so: the caller draws under
// the
//     empty clip. ---

void refused_chain_packs_nothing() {
    refuse_growth = false;
    clip_chain_segment segment(counting_allocator(), k_alignment, k_surface_w, k_surface_h);
    clip_shape bad = rect();
    bad.x = std::numeric_limits<double>::quiet_NaN();
    const clip_shape chain[1] = {bad};
    const chain_result r = segment.add_chain(2, chain);
    GLINTFX_CHECK(r.status == chain_status::chain_refused);
    GLINTFX_CHECK(segment.offset_of(2) == k_chain_offset_unavailable);
    GLINTFX_CHECK(segment.payload().empty());
}

// --- An index is decided once per segment: a packed one is not packed again, a refused one is not
//     reduced again. begin_segment() forgets both. ---

void an_index_is_decided_once_per_segment() {
    refuse_growth = false;
    clip_chain_segment segment(counting_allocator(), k_alignment, k_surface_w, k_surface_h);
    const clip_shape good[1] = {rect()};
    clip_shape bad[1] = {rect()};
    bad[0].x = std::numeric_limits<double>::quiet_NaN();
    GLINTFX_CHECK(segment.add_chain(2, good).offset == 0);
    const std::size_t size = segment.payload().size();
    GLINTFX_CHECK(segment.add_chain(2, good).offset == 0);
    GLINTFX_CHECK(segment.payload().size() == size);
    GLINTFX_CHECK(segment.add_chain(3, bad).status == chain_status::chain_refused);
    GLINTFX_CHECK(segment.add_chain(3, good).status == chain_status::chain_refused);
    GLINTFX_CHECK(segment.offset_of(3) == k_chain_offset_unavailable);
    segment.begin_segment();
    GLINTFX_CHECK(segment.add_chain(3, good).status == chain_status::packed);
}

// --- begin_segment forgets the offsets and starts again at zero; the memory is kept. ---

void begin_segment_starts_again_at_zero() {
    refuse_growth = false;
    clip_chain_segment segment(counting_allocator(), k_alignment, k_surface_w, k_surface_h);
    const clip_shape one[1] = {rect()};
    GLINTFX_CHECK(segment.add_chain(2, one).offset == 0);
    GLINTFX_CHECK(segment.add_chain(3, one).offset == 256);
    segment.begin_segment();
    GLINTFX_CHECK(segment.offset_of(2) == k_chain_offset_unavailable);
    GLINTFX_CHECK(segment.payload().empty());
    GLINTFX_CHECK(segment.add_chain(5, one).offset == 0);
    GLINTFX_CHECK(segment.offset_of(5) == 0);
}

} // namespace

GLINTFX_TEST(clip_chain_segment_aligned_offsets) { chains_pack_at_aligned_offsets(); }
GLINTFX_TEST(clip_chain_segment_three_hundred_stride) {
    three_hundred_chains_stride_by_alignment();
}
GLINTFX_TEST(clip_chain_segment_allocator_refusal) { allocator_refusal_packs_nothing(); }
GLINTFX_TEST(clip_chain_segment_refused_chain) { refused_chain_packs_nothing(); }
GLINTFX_TEST(clip_chain_segment_decided_once) { an_index_is_decided_once_per_segment(); }
GLINTFX_TEST(clip_chain_segment_begin_resets) { begin_segment_starts_again_at_zero(); }
