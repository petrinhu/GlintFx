// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>

#include <glintfx/core/rect.hpp>

#include <glintfx/draw2d/frame_2d_report.hpp>

#include "draw2d/clip_rect.hpp"

// draw2d/clip_stack.hpp - R2D-CLIP-RECT, slice C2: the clip stack of a frame and the index table
// of a segment. Pure: no GL, no memory allocation, no exception. Every method is noexcept, and the
// storage is fixed-size, so there is no allocation to fail (GL-22). Internal, not frozen ABI.
//
// THE STACK. push() intersects a new rectangle with the current clip (nested panels need no hand
// intersection). pop() returns to the parent. reset_frame() empties it and restores the surface.
//   - An INVALID push (refused input) pushes the EMPTY clip, so the stack stays balanced and pop
//     still restores the parent. Everything is clipped until its matching pop.
//   - The depth ceiling is clip_stack_depth_ceiling. A push beyond it clips EVERYTHING until the
//     matching pop: the excess is kept as a counter, not as entries, so the stack stays balanced.
//   - pop() on an empty stack is a no-op, counted.
//   - unbalanced() reports the entries still open. The caller decides what that means (C3).
//
// THE INDEX TABLE. Each piece of a segment carries a 32-bit clip index, so that the clip follows
// the piece through the paint-order sort. Index 0 means NO CLIP (the stack is empty). Index 1 is
// the reserved EMPTY clip. Any other index names an entry of the segment's table.
//   - An index is stable within a segment: the same unchanged clip gives the same index.
//   - begin_segment() clears the table (indices of the previous segment are void) and KEEPS the
//     stack: a clip carries across a flush, as the batch transform does.
//   - The table holds clip_index_capacity entries, the reserved empty one included. When it is
//     full, a new clip gets index 1 (the empty clip, fail closed). table_full is counted once per
//     push, at its first piece without a slot; that push then draws under the empty clip until its
//     pop. The limit is declared, not hidden: C3 surfaces it.
//
// MISUSE is counted here, per frame, and cleared by reset_frame(). Mapping the counts onto the
// frame report is C3's job; the names below are the internal ones.

namespace glintfx::draw2d {

inline constexpr std::uint32_t clip_stack_depth_ceiling = 64;
inline constexpr std::uint32_t clip_index_capacity = 1024;

// The counted misuse of one frame. invalid is indexed by clip_refusal (0 is never counted).
struct clip_misuse {
    std::uint32_t pop_on_empty = 0;
    std::uint32_t depth_ceiling = 0;
    std::uint32_t table_full = 0;
    std::array<std::uint32_t, 4> invalid{};
};

class clip_stack {
  public:
    // Frame start: the surface is the clip, the stack and the table are empty, the misuse is zero.
    void reset_frame(std::int32_t surface_width, std::int32_t surface_height) noexcept;

    // Segment start (a flush): clears the index table only. The stack survives.
    void begin_segment() noexcept;

    void push(const gltfx_rect_screen &rect) noexcept;
    void pop() noexcept;

    // The clip in force now: the surface with no push, the empty box while the stack overflows.
    [[nodiscard]] clip_box current() const noexcept;

    // The clip index of the current clip in this segment (0 = no clip; see the header). Cached: the
    // table is searched once per change of the stack or of the segment, not once per call.
    [[nodiscard]] std::uint32_t current_index() noexcept;

    // The box an index of this segment names: index 0 the whole surface, index 1 the empty clip,
    // indices 2..entry_count the interned boxes. Any other index (past the last interned one, or
    // one of an earlier segment) is the empty clip: it fails closed.
    [[nodiscard]] clip_box box_of(std::uint32_t index) const noexcept;

    // Entries still open: the depth plus the pushes held back by the ceiling. Only C3b reads it (at
    // finish_frame(), to count the open pushes); nothing in C3a calls it.
    [[nodiscard]] std::uint32_t unbalanced() const noexcept;

    [[nodiscard]] const clip_misuse &misuse() const noexcept;

    // R2D-CLIP-RECT C3b: the calls of the frame that the report counts, and the first of them in
    // time. The refusals of the call sites (refused_calls()), the clip table full at intern time
    // and the pushes left open at the close, together; first_refusal() is `left_open` when none
    // came earlier and a valid push is still open.
    [[nodiscard]] std::uint32_t refusals_in_frame() const noexcept;
    [[nodiscard]] gltfx_clip_refusal first_refusal() const noexcept;

    // The calls the frame refused, one each: an invalid push, a push beyond the ceiling (an invalid
    // one that is also beyond it counts ONCE), a pop on an empty stack. Cleared by reset_frame().
    [[nodiscard]] std::uint32_t refused_calls() const noexcept;

  private:
    std::array<clip_box, clip_stack_depth_ceiling> frames{};
    std::array<clip_box, clip_index_capacity> entries{};
    std::uint32_t depth = 0;
    std::uint32_t overflow = 0;
    std::uint32_t entry_count = 1; // slot 0 is the reserved empty clip, index 1
    std::int32_t surface_width = 0;
    std::int32_t surface_height = 0;
    clip_misuse misuse_counts{};
    std::uint32_t refused = 0;
    std::uint32_t cached_index = 0;
    bool cache_valid = false;
    gltfx_clip_refusal first_in_frame = gltfx_clip_refusal::none;
    // Per stack entry: whether it is already counted as a refusal and draws under the empty clip.
    // That is an invalid push (counted at the call) or a push that found no table slot (counted at
    // its first piece). refused_open counts those still in the stack, so the close counts only the
    // accepted pushes as left_open, and no push is counted twice.
    std::array<bool, clip_stack_depth_ceiling> refused_entry{};
    std::uint32_t refused_open = 0;

    [[nodiscard]] std::uint32_t intern_current() noexcept;
};

} // namespace glintfx::draw2d
