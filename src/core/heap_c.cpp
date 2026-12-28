// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "core/heap_c.hpp"

#include <cstdlib>

// The one file of src/ allowed to call the malloc family (check_c_heap_confined.py). The library's
// C-heap growth goes through here and nowhere else.
namespace glintfx::heap_c {

void *reallocate(void *block, std::size_t bytes) noexcept { return std::realloc(block, bytes); }

void release(void *block) noexcept { std::free(block); }

} // namespace glintfx::heap_c
