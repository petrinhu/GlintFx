// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw2d/clip_stack.hpp"

// RED STUB (GL-20): every method returns a sentinel that no expected value equals, so the test
// fails for the right reason. The implementation replaces this file in the green commit.

namespace glintfx::draw2d {
namespace {
clip_misuse sentinel_misuse() {
    clip_misuse sentinel;
    sentinel.pop_on_empty = 0xFFFFFFFFu;
    sentinel.depth_ceiling = 0xFFFFFFFFu;
    sentinel.table_full = 0xFFFFFFFFu;
    sentinel.invalid.fill(0xFFFFFFFFu);
    return sentinel;
}
} // namespace

void clip_stack::reset_frame(std::int32_t, std::int32_t) noexcept {}

void clip_stack::begin_segment() noexcept {}

void clip_stack::push(const gltfx_rect_screen &) noexcept {}

void clip_stack::pop() noexcept {}

clip_box clip_stack::current() const noexcept { return clip_box{-1, -1, -1, -1}; }

std::uint32_t clip_stack::current_index() noexcept { return 0xFFFFFFFFu; }

std::uint32_t clip_stack::unbalanced() const noexcept { return 0xFFFFFFFFu; }

const clip_misuse &clip_stack::misuse() const noexcept {
    static const clip_misuse sentinel = sentinel_misuse();
    return sentinel;
}

std::uint32_t clip_stack::intern_current() noexcept { return 0xFFFFFFFFu; }

} // namespace glintfx::draw2d
