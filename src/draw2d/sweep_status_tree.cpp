// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/sweep_status_tree.hpp"

#include <cstddef>

namespace glintfx::draw2d {

namespace {

// Descent modes of erase: by the comparator, or always left / always right, which find the
// minimum or the maximum of a subtree by id (the successor and predecessor swaps of E5).
enum class walk : std::uint8_t { by_compare, leftmost, rightmost };

// One erase in progress: the tree it changes, the order its descent follows, and the fault flag.
struct erase_job {
    sweep_status_tree &tree;
    status_order order{};
    bool fault = false;
};

// Read access only. Every write goes through mut(), the single write function of the tree.
const aa_node &at(const sweep_status_tree &tree, std::uint32_t index) noexcept {
    return tree.nodes.data[index];
}

// Write access: records the written index when a log is attached (D-WP1-0285, Emenda 3).
// NOLINTNEXTLINE(misc-const-correctness) reason: node written through mut().
aa_node &mut(sweep_status_tree &tree, std::uint32_t index) noexcept {
    if (tree.log != nullptr) {
        if (tree.log->count < tree.log->capacity) {
            tree.log->indices[tree.log->count] = index;
            ++tree.log->count;
        } else {
            tree.log->overflow = true;
        }
    }
    return tree.nodes.data[index];
}

std::uint8_t level_of(const sweep_status_tree &tree, std::uint32_t index) noexcept {
    return tree.nodes.data[index].level;
}

bool is_leaf(const sweep_status_tree &tree, std::uint32_t index) noexcept {
    return at(tree, index).left == 0 && at(tree, index).right == 0;
}

// A node that is not in the tree's list yet: from the free list, or from the room reserved by
// status_insert (the caller guarantees one fresh slot when the free list is empty).
std::uint32_t new_leaf(sweep_status_tree &tree, std::uint32_t seg) noexcept {
    std::uint32_t index = 0;
    if (tree.free_head != 0) {
        index = tree.free_head;
        tree.free_head = at(tree, index).right;
    } else {
        index = static_cast<std::uint32_t>(tree.nodes.size);
        ++tree.nodes.size;
    }
    mut(tree, index) = aa_node{seg, 0, 0, 1};
    return index;
}

void free_node(sweep_status_tree &tree, std::uint32_t index) noexcept {
    mut(tree, index) = aa_node{0, 0, tree.free_head, 0};
    tree.free_head = index;
}

// Removes a left horizontal link: t's left child at the same level turns into the new root.
std::uint32_t skew(sweep_status_tree &tree, std::uint32_t t) noexcept {
    if (t == 0) {
        return 0;
    }
    const std::uint32_t l = at(tree, t).left;
    if (l != 0 && level_of(tree, l) == level_of(tree, t)) {
        mut(tree, t).left = at(tree, l).right;
        mut(tree, l).right = t;
        return l;
    }
    return t;
}

// Removes two consecutive right horizontal links, and raises the level of the new root.
std::uint32_t split(sweep_status_tree &tree, std::uint32_t t) noexcept {
    if (t == 0) {
        return 0;
    }
    const std::uint32_t r = at(tree, t).right;
    if (r != 0 && level_of(tree, at(tree, r).right) == level_of(tree, t)) {
        mut(tree, t).right = at(tree, r).left;
        mut(tree, r).left = t;
        ++mut(tree, r).level;
        return r;
    }
    return t;
}

// The node reached from s by always going left (side leftmost) or always right: the minimum or the
// maximum of the subtree, found by position and not by any comparator.
std::uint32_t extreme_node(const sweep_status_tree &tree, std::uint32_t s, walk side) noexcept {
    for (;;) {
        const std::uint32_t next = side == walk::leftmost ? at(tree, s).left : at(tree, s).right;
        if (next == 0) {
            return s;
        }
        s = next;
    }
}

// NOLINTNEXTLINE(misc-no-recursion) reason: bounded by k_aa_max_depth.
std::uint32_t insert_at(sweep_status_tree &tree, std::uint32_t t, std::uint32_t seg,
                        const status_order &order) noexcept {
    if (t == 0) {
        return new_leaf(tree, seg);
    }
    ++tree.visits;
    if (order.cmp(order.context, seg, at(tree, t).seg) < 0) {
        const std::uint32_t l = insert_at(tree, at(tree, t).left, seg, order);
        mut(tree, t).left = l;
    } else {
        const std::uint32_t r = insert_at(tree, at(tree, t).right, seg, order);
        mut(tree, t).right = r;
    }
    return split(tree, skew(tree, t));
}

std::uint32_t erase_at(erase_job &job, std::uint32_t t, std::uint32_t seg, walk mode) noexcept;

// Descends one level toward seg by the walk mode, and writes the child back.
// NOLINTNEXTLINE(misc-no-recursion) reason: bounded by k_aa_max_depth.
void erase_child(erase_job &job, std::uint32_t t, std::uint32_t seg, walk mode) noexcept {
    const bool go_left =
        mode == walk::leftmost || (mode == walk::by_compare &&
                                   job.order.cmp(job.order.context, seg, at(job.tree, t).seg) < 0);
    if (go_left) {
        const std::uint32_t l = erase_at(job, at(job.tree, t).left, seg, mode);
        mut(job.tree, t).left = l;
    } else {
        const std::uint32_t r = erase_at(job, at(job.tree, t).right, seg, mode);
        mut(job.tree, t).right = r;
    }
}

// t holds the segment being erased and has children. Its seg is replaced by the id of its successor
// (side leftmost) or of its predecessor (side rightmost), and that id is erased from the subtree it
// came from, by id.
// NOLINTNEXTLINE(misc-no-recursion) reason: bounded by k_aa_max_depth.
void replace_by_neighbour(erase_job &job, std::uint32_t t, walk side) noexcept {
    const bool successor = side == walk::leftmost;
    const std::uint32_t from = successor ? at(job.tree, t).right : at(job.tree, t).left;
    const std::uint32_t moved = at(job.tree, extreme_node(job.tree, from, side)).seg;
    mut(job.tree, t).seg = moved;
    const std::uint32_t sub = erase_at(job, from, moved, side);
    if (successor) {
        mut(job.tree, t).right = sub;
    } else {
        mut(job.tree, t).left = sub;
    }
}

// Lowers the level of t, and of its right child, when the AA rule says so.
void lower_level(sweep_status_tree &tree, std::uint32_t t) noexcept {
    const std::uint8_t lv_left = level_of(tree, at(tree, t).left);
    const std::uint8_t lv_right = level_of(tree, at(tree, t).right);
    const std::uint8_t should_be =
        static_cast<std::uint8_t>((lv_left < lv_right ? lv_left : lv_right) + 1);
    if (should_be < at(tree, t).level) {
        mut(tree, t).level = should_be;
        if (should_be < level_of(tree, at(tree, t).right)) {
            mut(tree, at(tree, t).right).level = should_be;
        }
    }
}

// Skews the right child of root and its right grandchild: the second half of the rebalance.
void skew_right_spine(sweep_status_tree &tree, std::uint32_t root) noexcept {
    mut(tree, root).right = skew(tree, at(tree, root).right);
    if (at(tree, root).right != 0) {
        const std::uint32_t rr = at(tree, at(tree, root).right).right;
        mut(tree, at(tree, root).right).right = skew(tree, rr);
    }
}

// The skew and split that close an erase at t. Returns the new root of the subtree.
std::uint32_t restore_links(sweep_status_tree &tree, std::uint32_t t) noexcept {
    std::uint32_t root = skew(tree, t);
    skew_right_spine(tree, root);
    root = split(tree, root);
    mut(tree, root).right = split(tree, at(tree, root).right);
    return root;
}

// NOLINTNEXTLINE(misc-no-recursion) reason: bounded by k_aa_max_depth.
std::uint32_t erase_at(erase_job &job, std::uint32_t t, std::uint32_t seg, walk mode) noexcept {
    if (t == 0) {
        job.fault = true; // the segment is not in the tree: an internal order fault
        return 0;
    }
    ++job.tree.visits;
    if (at(job.tree, t).seg != seg) {
        erase_child(job, t, seg, mode);
    } else if (is_leaf(job.tree, t)) {
        free_node(job.tree, t);
        return 0;
    } else {
        replace_by_neighbour(job, t, at(job.tree, t).left == 0 ? walk::leftmost : walk::rightmost);
    }
    if (job.fault) {
        return t;
    }
    lower_level(job.tree, t);
    return restore_links(job.tree, t);
}

} // namespace

bool status_init(const batch_allocator &allocator, sweep_status_tree &tree) noexcept {
    if (!ensure_room<aa_node>(allocator, tree.nodes, 1)) {
        return false;
    }
    // The sentinel is written once, here, and never through mut(): the log must never see node 0.
    tree.nodes.data[0] = aa_node{0, 0, 0, 0};
    tree.nodes.size = 1;
    tree.root = 0;
    tree.free_head = 0;
    tree.visits = 0;
    return true;
}

status_op status_insert(const batch_allocator &allocator, sweep_status_tree &tree,
                        std::uint32_t seg, const status_order &order) noexcept {
    // One fresh slot is reserved before the descent, so no step of the insert can fail midway.
    if (tree.free_head == 0 && !ensure_room<aa_node>(allocator, tree.nodes, 1)) {
        return status_op::refused;
    }
    tree.root = insert_at(tree, tree.root, seg, order);
    return status_op::ok;
}

status_op status_erase(sweep_status_tree &tree, std::uint32_t seg,
                       const status_order &order) noexcept {
    erase_job job{tree, order, false};
    tree.root = erase_at(job, tree.root, seg, walk::by_compare);
    return job.fault ? status_op::fault : status_op::ok;
}

void status_release(const batch_allocator &allocator, sweep_status_tree &tree) noexcept {
    allocator.release(tree.nodes.data);
    tree.nodes = pod_buffer<aa_node>{};
    tree.root = 0;
    tree.free_head = 0;
    tree.visits = 0;
}

} // namespace glintfx::draw2d
