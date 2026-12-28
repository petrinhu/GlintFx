// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>

#include <glintfx/core/err.hpp>

#include "core/argument_list.hpp"

// core/utf16_to_utf8.hpp - the Windows half of criterion 10 of the w9 plan, as a pure step: the
// program's arguments arrive as UTF-16 (the system command line) and leave as UTF-8 in one block
// (core/argument_list). No system call here, so it runs on every system the suite runs on.
//
// noexcept (GL-22): no exception crosses it. A lone surrogate gives invalid_argument, before any
// memory is reserved; a size that does not fit, or a refused heap, gives out_of_memory.

namespace glintfx::core {

// Converts count arguments read through source. Each one is validated first, then copied into the
// block, so a lone surrogate in any argument refuses the whole list.
gltfx_rslt<argument_list> argument_list_from_utf16(std::size_t count,
                                                   utf16_argument_source source) noexcept;

} // namespace glintfx::core
