// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <span>

#include "platform/standard_stream.hpp"

// platform/win32/standard_stream.hpp - the Win32 half of the standard-stream write (TEXTO-SAIDA-
// AVISA-FALHA F2). The handle is a void* so this header never needs windows.h: the consumer of the
// layer includes nothing of the system (GL-19).

namespace glintfx::platform {

// GetLastError() value to the shared failure kind. Pure table: no call into the system.
[[nodiscard]] standard_stream_failure failure_from_win32(unsigned long os_code) noexcept;

// Writes every byte to a Win32 handle, in DWORD-sized chunks. A null or INVALID_HANDLE_VALUE handle
// fails as io_failure without attaching or creating a console.
[[nodiscard]] standard_stream_result
write_standard_handle(void *handle, std::span<const std::byte> bytes) noexcept;

} // namespace glintfx::platform
