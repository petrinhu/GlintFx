// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/sweep_status_tree.hpp"

#include <cstddef>

namespace glintfx::draw2d {

namespace {

// Descent modes of erase: by the comparator, or always left / always right, which find the
// minimum or the maximum of a subtree by id (the successor and predecessor swaps of E5).
enum class walk : std::uint8_t { by_compare, leftmost, rightmost };

// Read access only. Every write goes through mut(), the single write function of the tree.
const aa_node &at(const sweep_status_tree &tree, std::uint32_t index) noexcept {
    return tree.nodes.data[index];
}

// Write access: records the written index when a log is attached (D-WP1-0285, Emenda 3).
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

std::uint32_t insert_at(sweep_status_tree &tree, std::uint32_t t, std::uint32_t seg,
                        status_compare cmp, const void *context) noexcept {
    if (t == 0) {
        return new_leaf(tree, seg);
    }
    ++tree.visits;
    if (cmp(context, seg, at(tree, t).seg) < 0) {
        const std::uint32_t l = insert_at(tree, at(tree, t).left, seg, cmp, context);
        mut(tree, t).left = l;
    } else {
        const std::uint32_t r = insert_at(tree, at(tree, t).right, seg, cmp, context);
        mut(tree, t).right = r;
    }
    return split(tree, skew(tree, t));
}

std::uint32_t erase_at(sweep_status_tree &tree, std::uint32_t t, std::uint32_t seg, walk mode,
                       status_compare cmp, const void *context, bool &fault) noexcept;

// Erases seg from the subtree of t, which is an extreme of its subtree when mode is not by_compare.
std::uint32_t erase_extreme(sweep_status_tree &tree, std::uint32_t t, std::uint32_t seg, walk mode,
                            status_compare cmp, const void *context, bool &fault) noexcept {
    return erase_at(tree, t, seg, mode, cmp, context, fault);
}

std::uint32_t erase_at(sweep_status_tree &tree, std::uint32_t t, std::uint32_t seg, walk mode,
                       status_compare cmp, const void *context, bool &fault) noexcept {
    if (t == 0) {
        fault = true; // the segment is not in the tree: an internal order fault
        return 0;
    }
    ++tree.visits;
    if (at(tree, t).seg == seg) {
        if (at(tree, t).left == 0 && at(tree, t).right == 0) {
            free_node(tree, t);
            return 0;
        }
        if (at(tree, t).left == 0) {
            // The successor: the leftmost of the right subtree takes t's place by id.
            std::uint32_t s = at(tree, t).right;
            while (at(tree, s).left != 0) {
                s = at(tree, s).left;
            }
            const std::uint32_t moved = at(tree, s).seg;
            mut(tree, t).seg = moved;
            const std::uint32_t r =
                erase_extreme(tree, at(tree, t).right, moved, walk::leftmost, cmp, context, fault);
            mut(tree, t).right = r;
        } else {
            // The predecessor: the rightmost of the left subtree takes t's place by id.
            std::uint32_t s = at(tree, t).left;
            while (at(tree, s).right != 0) {
                s = at(tree, s).right;
            }
            const std::uint32_t moved = at(tree, s).seg;
            mut(tree, t).seg = moved;
            const std::uint32_t l =
                erase_extreme(tree, at(tree, t).left, moved, walk::rightmost, cmp, context, fault);
            mut(tree, t).left = l;
        }
    } else if (mode == walk::leftmost ||
               (mode == walk::by_compare && cmp(context, seg, at(tree, t).seg) < 0)) {
        const std::uint32_t l = erase_at(tree, at(tree, t).left, seg, mode, cmp, context, fault);
        mut(tree, t).left = l;
    } else if (mode == walk::rightmost || mode == walk::by_compare) {
        const std::uint32_t r = erase_at(tree, at(tree, t).right, seg, mode, cmp, context, fault);
        mut(tree, t).right = r;
    }
    if (fault) {
        return t;
    }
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
    std::uint32_t root = skew(tree, t);
    mut(tree, root).right = skew(tree, at(tree, root).right);
    if (at(tree, root).right != 0) {
        const std::uint32_t rr = at(tree, at(tree, root).right).right;
        mut(tree, at(tree, root).right).right = skew(tree, rr);
    }
    root = split(tree, root);
    mut(tree, root).right = split(tree, at(tree, root).right);
    return root;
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
                        std::uint32_t seg, status_compare cmp, const void *context) noexcept {
    // One fresh slot is reserved before the descent, so no step of the insert can fail midway.
    if (tree.free_head == 0 && !ensure_room<aa_node>(allocator, tree.nodes, 1)) {
        return status_op::refused;
    }
    tree.root = insert_at(tree, tree.root, seg, cmp, context);
    return status_op::ok;
}

status_op status_erase(sweep_status_tree &tree, std::uint32_t seg, status_compare cmp,
                       const void *context) noexcept {
    bool fault = false;
    tree.root = erase_at(tree, tree.root, seg, walk::by_compare, cmp, context, fault);
    return fault ? status_op::fault : status_op::ok;
}

void status_release(const batch_allocator &allocator, sweep_status_tree &tree) noexcept {
    allocator.release(tree.nodes.data);
    tree.nodes = pod_buffer<aa_node>{};
    tree.root = 0;
    tree.free_head = 0;
    tree.visits = 0;
}

} // namespace glintfx::draw2d
