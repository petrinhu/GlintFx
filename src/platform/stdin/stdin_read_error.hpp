// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

// platform/stdin/stdin_read_error.hpp - why a read of the standard input failed, inside the
// library, the same on every system: what kind of failure, and the system code when there is one
// (errno on Linux, GetLastError() on Windows).
namespace glintfx::platform {

enum class stdin_read_category : std::uint8_t {
    invalid_argument,
    terminal,
    over_ceiling,
    out_of_memory,
    io_failure
};

struct stdin_read_error {
    stdin_read_category category = stdin_read_category::io_failure;
    int os_code = 0;
};

} // namespace glintfx::platform
