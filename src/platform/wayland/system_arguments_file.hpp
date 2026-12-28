// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <glintfx/core/err.hpp>

#include "core/argument_list.hpp"

// platform/wayland/system_arguments_file.hpp - the Linux reader of a NUL-separated argument block,
// internal to this backend. Kept out of platform/system_arguments.hpp on purpose: the neutral
// header declares only system_arguments(). The test of the refused path includes this one.

namespace glintfx::platform {

// Reads the whole file at path (to its end: /proc files report size 0) and turns it into the
// arguments. platform_failure when the file cannot be opened or read; out_of_memory when the heap
// refuses the buffer.
[[nodiscard]] gltfx_rslt<core::argument_list> read_argument_file(const char *path) noexcept;

} // namespace glintfx::platform
