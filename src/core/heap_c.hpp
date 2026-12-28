// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>

// core/heap_c.hpp - the one seam of the C heap the library grows its arrays on (GL-22: growth never
// throws, a failed growth leaves the array as it was). atlas_memory.hpp and pod_buffer.hpp take
// their default allocators from here, so every block the library grows through the C heap passes
// one place. Nothing else in src/ may call the malloc family: check_c_heap_confined.py proves it.
//
// The seam is also what a test counts. renderer_2d_facade_refusal_test defines these two functions
// itself, the same link seam the facade test uses, and counts the bytes they hand out and take
// back. A declared seam, not a second allocator: the definition below only forwards to the C heap.
namespace glintfx::heap_c {

// realloc-shaped: reallocate(nullptr, n) allocates; a null return is a failure and leaves the old
// block allocated and untouched; release(nullptr) is harmless. Both noexcept.
[[nodiscard]] void *reallocate(void *block, std::size_t bytes) noexcept;
void release(void *block) noexcept;

} // namespace glintfx::heap_c
