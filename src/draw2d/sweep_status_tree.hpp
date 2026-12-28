// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>

#include "draw2d/pod_buffer.hpp"

// draw2d/sweep_status_tree.hpp - R2D-FILL-POLYGON, P4 (D-WP1-0284, Emenda 2, E5). The status of a
// static sweep wave: an AA tree (Andersson, 1993) of segment ids, with no parent pointer and no
// neighbour list. Every operation descends from the root with a comparator the caller injects (a
// function pointer and its context). Nodes live in a pod_buffer and are addressed by index; node 0
// is the sentinel (level 0, no children) and is never written. Freed nodes have level 0 and go to a
// list through `right`. Memory only through the batch allocator (GL-04); no exception crosses the
// API (GL-22).

namespace glintfx::draw2d {

// Bound on the depth of the recursive AA operations (Andersson: depth <= 2 * ceil(log2(N + 1))).
// With fewer than 2^33 pieces (n < 2^32 and c <= 2^17) that is at most 68 frames. The recursion in
// this unit and in sweep_wave_band.cpp is bounded by it; the depth test of the AA tree checks the
// height.
inline constexpr std::uint32_t k_aa_max_depth = 68;

struct aa_node {
    std::uint32_t seg;
    std::uint32_t left;
    std::uint32_t right;
    std::uint8_t level;
};

// Test hook (D-WP1-0285, Emenda 3): every write to a node goes through one function, and when a log
// is attached it records the index of the written node. The product attaches no log (nullptr), and
// the cost is one branch per write. The log never allocates: `indices` is the caller's buffer.
struct status_write_log {
    std::uint32_t *indices = nullptr;
    std::size_t capacity = 0;
    std::size_t count = 0;
    bool overflow = false; // more writes than capacity in one operation: the check must fail
};

// Where segment x goes against the segment u of a node: negative when x goes to the left of u,
// positive when it goes to the right. It must never answer 0 for two different segments.
using status_compare = int (*)(const void *context, std::uint32_t x, std::uint32_t u) noexcept;

// The order a descent follows: the comparator and its context, grouped so the operations take at
// most four parameters (GL-17).
struct status_order {
    status_compare cmp;
    const void *context;
};

enum class status_op : std::uint8_t {
    ok,      // done
    refused, // the allocator refused the node: the tree is untouched
    fault,   // an internal order fault: erase did not find the segment (never published, GL-20)
};

struct sweep_status_tree {
    pod_buffer<aa_node> nodes{}; // nodes.data[0] is the sentinel
    std::uint32_t root = 0;
    std::uint32_t free_head = 0;     // free list through `right`; 0 when empty
    std::uint64_t visits = 0;        // cost: every node visited by a descent or a rebalance step
    status_write_log *log = nullptr; // nullptr in the product
};

// Creates the sentinel. False when the allocator refused. Keeps the attached log, if any.
[[nodiscard]] bool status_init(const batch_allocator &allocator, sweep_status_tree &tree) noexcept;

// Inserts seg, placed by cmp. Ids are unique: inserting an id twice is a caller error.
[[nodiscard]] status_op status_insert(const batch_allocator &allocator, sweep_status_tree &tree,
                                      std::uint32_t seg, const status_order &order) noexcept;

// Removes seg, found by descent with cmp, and compares by id at the node: the node is found when
// its seg equals seg.
[[nodiscard]] status_op status_erase(sweep_status_tree &tree, std::uint32_t seg,
                                     const status_order &order) noexcept;

// Gives every block back and leaves the tree empty.
void status_release(const batch_allocator &allocator, sweep_status_tree &tree) noexcept;

} // namespace glintfx::draw2d
