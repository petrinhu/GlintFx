// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>

#include <glintfx/core/rect.hpp>

#include <glintfx/draw2d/frame_2d_report.hpp>

#include "draw2d/clip_rect.hpp"
#include "draw2d/clip_shape.hpp"
#include "draw2d/pod_buffer.hpp"

// draw2d/clip_stack.hpp - R2D-CLIP-RECT, slice C2 (D1: the limit of the table is gone): the clip
// stack of a frame and the index table of a segment. No exception, no GL. Every method is noexcept
// and a memory growth goes through the realloc-shaped batch_allocator of the renderer (GL-22): when
// the allocator refuses, the call says so and nothing is changed. Internal, not frozen ABI.
//
// THE STACK. push() intersects a new rectangle with the current clip (nested panels need no hand
// intersection). pop() returns to the parent. reset_frame() empties it and restores the surface.
//   - An INVALID push (refused input) pushes the EMPTY clip, so the stack stays balanced and pop
//     still restores the parent. Everything is clipped until its matching pop.
//   - The depth ceiling is clip_stack_depth_ceiling. A push beyond it clips EVERYTHING until the
//     matching pop: the excess is kept as a counter, not as entries, so the stack stays balanced.
//   - pop() on an empty stack is a no-op, counted.
//   - unbalanced() reports the entries still open. The caller decides what that means (C3).
//   - THE CHAIN (R2D-CLIP-SHAPE F2). push_shape() pushes a turned or rounded clip: its box is
//     intersected like a rectangle, and the shape itself joins the CHAIN of the stack, in push
//     order. A plain hard rectangle (no turn, every corner square) is not a shape: it joins no
//     chain and takes the index of the equivalent rectangle. A rectangle pushed on a shape keeps
//     the chain of the shape.
//
// THE INDEX TABLE. Each piece of a segment carries a 32-bit clip index, so that the clip follows
// the piece through the paint-order sort. Index 0 means NO CLIP (the stack is empty). Index 1 is
// the reserved EMPTY clip. Any other index names an entry of the segment's table.
//   - An index is stable within a segment: the same unchanged clip gives the same index.
//   - An entry is the pair (box, chain). Two clips with the same box and different chains get two
//     indices; the cost is only the dedupe. The chain is stored BY VALUE in the table, packed in
//     the segment's chain pool, so chain_of() still answers after the stack has moved on.
//   - There is no limit on the distinct clips of a segment: the table grows through the allocator.
//     Lookup is an open-addressing index keyed on (box, chain), kept at most half full; a new
//     segment empties it by a generation stamp, so it costs nothing per old slot.
//   - begin_segment() voids the indices of the previous segment and KEEPS the stack and the
//     memory: a clip carries across a flush, as the batch transform does, and a steady frame
//     allocates nothing. A frame with no shape never allocates the chain pool.
//   - When the allocator refuses a growth, current_index() returns clip_index_unavailable. The
//     caller must not draw that piece (piece_list does not add it and counts it as dropped out of
//     memory). Nothing is cached, so the next call retries. It is not a refusal of the clip.
//
// MISUSE is counted here, per frame, and cleared by reset_frame(). Mapping the counts onto the
// frame report is C3's job; the names below are the internal ones.

namespace glintfx::draw2d {

inline constexpr std::uint32_t clip_stack_depth_ceiling = 64;

// The value current_index() returns when the table cannot grow: the piece must not be drawn.
inline constexpr std::uint32_t clip_index_unavailable = std::numeric_limits<std::uint32_t>::max();

// The counted misuse of one frame. invalid is indexed by clip_refusal (0 is never counted).
struct clip_misuse {
    std::uint32_t pop_on_empty = 0;
    std::uint32_t depth_ceiling = 0;
    std::array<std::uint32_t, 4> invalid{};
};

class clip_stack {
  public:
    explicit clip_stack(batch_allocator allocator = default_batch_allocator()) noexcept;
    ~clip_stack();
    clip_stack(const clip_stack &) = delete;
    clip_stack &operator=(const clip_stack &) = delete;
    clip_stack(clip_stack &&) = delete;
    clip_stack &operator=(clip_stack &&) = delete;

    // Frame start: the surface is the clip, the stack and the table are empty, the misuse is zero.
    void reset_frame(std::int32_t surface_width, std::int32_t surface_height) noexcept;

    // Segment start (a flush): empties the index table and its chain pool. The stack survives.
    void begin_segment() noexcept;

    void push(const gltfx_rect_screen &rect) noexcept;

    // R2D-CLIP-SHAPE F2: a turned or rounded clip. The caller has fitted the shape and taken its
    // bounds (clip_shape.cpp, F1), so this unit does not call that file: the test targets that
    // compile clip_stack.cpp do not link it. A refusal pushes the empty clip, as push() does.
    void push_shape(const clip_shape &fitted, const clip_shape_extent &bounds,
                    clip_refusal refusal) noexcept;
    void pop() noexcept;

    // The open shapes of the stack now, in push order (0 for a stack of plain rectangles).
    [[nodiscard]] std::uint32_t chain_length() const noexcept;

    // The chain of an index of this segment, in push order. Empty for index 0, index 1 and any
    // index the segment does not name. The span stays valid until the next interning or the next
    // begin_segment().
    [[nodiscard]] std::span<const clip_shape> chain_of(std::uint32_t index) const noexcept;

    // The clip in force now: the surface with no push, the empty box while the stack overflows.
    [[nodiscard]] clip_box current() const noexcept;

    // The clip index of the current clip in this segment (0 = no clip; see the header). Cached: the
    // table is searched once per change of the stack or of the segment, not once per call.
    // Returns clip_index_unavailable when the table cannot grow (not cached).
    [[nodiscard]] std::uint32_t current_index() noexcept;

    // The box an index of this segment names: index 0 the whole surface, index 1 the empty clip,
    // indices 2..entry_count+1 the interned boxes. Any other index (past the last interned one, or
    // one of an earlier segment) is the empty clip: it fails closed.
    [[nodiscard]] clip_box box_of(std::uint32_t index) const noexcept;

    // Entries still open: the depth plus the pushes held back by the ceiling. Only C3b reads it (at
    // finish_frame(), to count the open pushes); nothing in C3a calls it.
    [[nodiscard]] std::uint32_t unbalanced() const noexcept;

    [[nodiscard]] const clip_misuse &misuse() const noexcept;

    // R2D-CLIP-RECT C3b: the calls of the frame that the report counts, and the first of them in
    // time. The refusals of the call sites (refused_calls()) and the pushes left open at the close,
    // together; first_refusal() is `left_open` when none came earlier and a valid push is still
    // open.
    [[nodiscard]] std::uint32_t refusals_in_frame() const noexcept;
    [[nodiscard]] gltfx_clip_refusal first_refusal() const noexcept;

    // The calls the frame refused, one each: an invalid push, a push beyond the ceiling (an invalid
    // one that is also beyond it counts ONCE), a pop on an empty stack. Cleared by reset_frame().
    [[nodiscard]] std::uint32_t refused_calls() const noexcept;

  private:
    // One entry of the table: the clip's box, the serial of the newest shape in its chain (0 for
    // none), and where that chain lies in the segment's chain pool.
    struct clip_entry {
        clip_box box{};
        std::uint32_t chain = 0;
        std::uint32_t first = 0;
        std::uint32_t count = 0;
    };

    // One slot of the lookup index. A slot is live when its generation is the stack's current one.
    struct lookup_slot {
        std::uint32_t generation = 0;
        std::uint32_t entry = 0; // position in entries (>= 1): the index of the clip is entry + 1
    };

    batch_allocator allocator;
    std::array<clip_box, clip_stack_depth_ceiling> frames{};
    // Per stack entry: the shape it pushed (valid where shaped), whether it pushed one, and the
    // serial of the chain that the entry leaves in force. Serial 0 is no chain.
    std::array<clip_shape, clip_stack_depth_ceiling> shapes{};
    std::array<bool, clip_stack_depth_ceiling> shaped{};
    std::array<std::uint32_t, clip_stack_depth_ceiling> chain_at{};
    std::uint32_t chain_serial = 0;
    // entries[0] is the reserved empty clip; entries.size is 0 until the first interned clip of the
    // segment (then 1 + the interned clips). Capacity survives begin_segment().
    pod_buffer<clip_entry> entries;
    // The chains of the segment, packed one after another; an entry names its run.
    pod_buffer<clip_shape> chain_shapes;
    lookup_slot *slots = nullptr;
    std::size_t slot_count = 0;   // a power of two, or 0 before the first growth
    std::uint32_t generation = 1; // never 0: a zeroed slot is always dead
    std::uint32_t depth = 0;
    std::uint32_t overflow = 0;
    std::int32_t surface_width = 0;
    std::int32_t surface_height = 0;
    clip_misuse misuse_counts{};
    std::uint32_t refused = 0;
    std::uint32_t cached_index = 0;
    bool cache_valid = false;
    gltfx_clip_refusal first_in_frame = gltfx_clip_refusal::none;
    // Per stack entry: whether it is an invalid push (counted at the call) and draws under the
    // empty clip. refused_open counts those still in the stack, so the close counts only the
    // accepted pushes as left_open, and no push is counted twice.
    std::array<bool, clip_stack_depth_ceiling> refused_entry{};
    std::uint32_t refused_open = 0;

    void push_entry(const clip_box &box, clip_refusal refusal, const clip_shape *shape) noexcept;
    [[nodiscard]] std::uint32_t chain_now() const noexcept;
    [[nodiscard]] std::uint32_t next_chain_serial() noexcept;
    [[nodiscard]] std::uint32_t intern_current() noexcept;
    [[nodiscard]] std::uint32_t add_entry(clip_entry key) noexcept;
    void copy_chain() noexcept;
    [[nodiscard]] bool start_entries() noexcept;
    [[nodiscard]] bool grow_slots() noexcept;
    [[nodiscard]] std::uint32_t find_in_table(const clip_entry &key) const noexcept;
    void insert_slot(const clip_entry &key, std::uint32_t entry) noexcept;
};

} // namespace glintfx::draw2d
