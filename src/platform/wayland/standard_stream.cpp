// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md

#include "platform/wayland/standard_stream.hpp"

#include <cerrno>
#include <cstddef>
#include <span>
#include <sys/types.h>
#include <unistd.h>

#include "platform/standard_stream.hpp"
#include "platform/wayland/sigpipe_guard.hpp"

namespace glintfx::platform {

namespace {

using write_fn = ssize_t (*)(int, const void *, std::size_t);

// The real kernel write, bound to one descriptor for the loop.
class posix_fd_port {
  public:
    posix_fd_port(int fd, write_fn write_syscall) noexcept
        : fd_(fd), write_syscall_(write_syscall) {}

    [[nodiscard]] standard_stream_attempt write_some(std::span<const std::byte> rest) noexcept {
        return write_some_fd(fd_, rest, write_syscall_);
    }

  private:
    int fd_;
    write_fn write_syscall_;
};

} // namespace

standard_stream_failure failure_from_errno(int os_error) noexcept {
    switch (os_error) {
    case EPIPE:
        return {standard_stream_error::broken_pipe, os_error};
    case ENOSPC:
    case EDQUOT:
        return {standard_stream_error::no_space, os_error};
    default:
        return {standard_stream_error::io_failure, os_error};
    }
}

standard_stream_result write_standard_fd(int fd, std::span<const std::byte> bytes) noexcept {
    // The guard must outlive the loop: its destructor consumes the SIGPIPE our own writes raised.
    const sigpipe_guard guard;
    posix_fd_port port(fd, &::write);
    return write_all(port, bytes);
}

} // namespace glintfx::platform
