// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <expected>

#include "platform/stdin/stdin_read_to_end.hpp"

// platform/stdin/stdin_read_chunk_win.hpp - the operating-system reads of the stdin core on
// Windows, on a handle the caller names. ReadFile on the handle: the C runtime text mode is never
// touched, so no byte is translated. No windows.h here (GODS_LAWS.md GL-19): a HANDLE travels as
// void *, and the calls live in stdin_read_chunk_win.cpp.
namespace glintfx::platform {

// The bytes read (0 means end of input) or the failure. On a pipe the end is the writer closing;
// a write of zero bytes is not the end and is read past. A message
// longer than the buffer, on a message-mode pipe, arrives over several calls. A non-blocking
// pipe with no data yet is asked again after a short pause.
[[nodiscard]] stdin_chunk_result read_chunk_win32(void *handle, std::byte *dst,
                                                  std::size_t capacity) noexcept;

// A source on the handle. A console is refused at once, never waited on (leader, 25/12/2026); a
// null or invalid handle is an io_failure.
[[nodiscard]] std::expected<stdin_source, stdin_read_error>
open_stdin_source_win32(void *handle) noexcept;

} // namespace glintfx::platform
