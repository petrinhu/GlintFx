// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <span>

#include "platform/input/evdev_read_pump.hpp"
#include <glintfx/core/err.hpp>

// platform/input/evdev_device_posix.hpp - the POSIX half of the evdev reader (GP-EVDEV-HOSTIL).
// The only file of the evdev path that includes <fcntl.h>, <unistd.h> and <cerrno>; it is built
// only on UNIX (GL-19). It opens a device with O_NONBLOCK | O_CLOEXEC | O_NOCTTY, reads it, and
// turns errno into an evdev_io_error before the pure loop sees it. The device path is never text
// from the user (revisao-2312/3-seguranca.md, section 5).

namespace glintfx {

// Flags of every evdev open: read-only, non-blocking, close-on-exec, never a controlling terminal.
[[nodiscard]] int evdev_open_flags() noexcept;

// Classifies the errno of a failed open or read (EINTR, EAGAIN, ENODEV, EIO and the rest).
[[nodiscard]] evdev_io_error evdev_classify_errno(int os_errno) noexcept;

// Maps the errno of a failed open to the public error code. ENOENT, ENODEV and ENXIO mean the
// device is not there any more (not_found); every other errno is io_failure.
[[nodiscard]] gltfx_err_code evdev_open_error_code(int os_errno) noexcept;

// Owns a file descriptor and closes it exactly once, on reset or destruction.
class evdev_fd {
  public:
    evdev_fd() noexcept = default;
    explicit evdev_fd(int fd) noexcept : m_fd(fd) {}
    ~evdev_fd() { reset(); }
    evdev_fd(const evdev_fd &) = delete;
    evdev_fd &operator=(const evdev_fd &) = delete;
    evdev_fd(evdev_fd &&other) noexcept : m_fd(other.m_fd) { other.m_fd = -1; }
    evdev_fd &operator=(evdev_fd &&other) noexcept {
        if (this != &other) {
            reset();
            m_fd = other.m_fd;
            other.m_fd = -1;
        }
        return *this;
    }

    [[nodiscard]] int get() const noexcept { return m_fd; }
    [[nodiscard]] bool valid() const noexcept { return m_fd >= 0; }
    void reset() noexcept;

  private:
    int m_fd = -1;
};

// Opens `path` with evdev_open_flags(). A missing path is not_found; an empty path is refused as
// invalid_argument; any other failure is io_failure with rejected value "open".
[[nodiscard]] gltfx_rslt<evdev_fd> open_evdev_device(const char *path) noexcept;

// One read from `fd` into `buffer`, with the failure classified. Does not own `fd`.
[[nodiscard]] evdev_read_result read_evdev_fd(int fd, std::span<std::byte> buffer) noexcept;

// An evdev_read_fn over `fd`, which must outlive the function object. Does not own `fd`.
[[nodiscard]] evdev_read_fn make_evdev_reader(int fd);

} // namespace glintfx
