// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cerrno>
#include <cstddef>
#include <span>
#include <sys/types.h>
#include <unistd.h>

#include "platform/standard_stream.hpp"

// platform/wayland/standard_stream.hpp - the POSIX half of the standard-stream write (TEXTO-SAIDA-
// AVISA-FALHA F1). The syscall is a parameter, so the tests drive partial writes and EINTR through
// a fake (the port seam) and the production path passes ::write.

namespace glintfx::platform {

// errno to the shared failure kind. Pure: no call into the system.
[[nodiscard]] standard_stream_failure failure_from_errno(int os_error) noexcept;

// One write(2) attempt. EINTR is retried here and nowhere else; EAGAIN, EPIPE and a zero-byte
// result are reported, never retried, so a stalled descriptor cannot make the caller spin.
template <typename write_syscall_t>
[[nodiscard]] standard_stream_attempt write_some_fd(int fd, std::span<const std::byte> bytes,
                                                    write_syscall_t write_syscall) noexcept {
    for (;;) {
        const ssize_t taken = write_syscall(fd, bytes.data(), bytes.size());
        if (taken > 0) {
            return static_cast<std::size_t>(taken);
        }
        const int os_error = taken < 0 ? errno : 0;
        if (taken < 0 && os_error == EINTR) {
            continue;
        }
        return std::unexpected(failure_from_errno(os_error));
    }
}

// The Linux entry point. Blocks SIGPIPE for the call (sigpipe_guard), writes every byte, and never
// reads or changes the process disposition of SIGPIPE. A SIGPIPE handler installed by the consumer
// is not called for the SIGPIPE that this write causes in the calling thread.
[[nodiscard]] standard_stream_result write_standard_fd(int fd,
                                                       std::span<const std::byte> bytes) noexcept;

} // namespace glintfx::platform
