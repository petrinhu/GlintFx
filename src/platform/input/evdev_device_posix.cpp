// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/input/evdev_device_posix.hpp"

#include <fcntl.h>
#include <unistd.h>

#include <cerrno>
#include <cstddef>

// platform/input/evdev_device_posix.cpp - the POSIX half of GP-EVDEV-HOSTIL (UNIX only, GL-19). The
// open is read-only, non-blocking, close-on-exec and never takes a controlling terminal, so a
// device that stalls cannot block the game and no child process inherits it. errno is read at once
// after the failing call, before anything else can overwrite it.

namespace glintfx {

int evdev_open_flags() noexcept { return O_RDONLY | O_NONBLOCK | O_CLOEXEC | O_NOCTTY; }

evdev_io_error evdev_classify_errno(int os_errno) noexcept {
    if (os_errno == EINTR) {
        return evdev_io_error::interrupted;
    }
    if (os_errno == EAGAIN || os_errno == EWOULDBLOCK) {
        return evdev_io_error::would_block;
    }
    if (os_errno == ENODEV) {
        return evdev_io_error::no_device;
    }
    return evdev_io_error::other;
}

gltfx_err_code evdev_open_error_code(int os_errno) noexcept {
    // ENODEV comes from evdev_classify_errno, the single source for "the device went away".
    const bool gone = os_errno == ENOENT || os_errno == ENXIO ||
                      evdev_classify_errno(os_errno) == evdev_io_error::no_device;
    return gone ? gltfx_err_code::not_found : gltfx_err_code::io_failure;
}

void evdev_fd::reset() noexcept {
    if (m_fd >= 0) {
        ::close(m_fd);
        m_fd = -1;
    }
}

gltfx_rslt<evdev_fd> open_evdev_device(const char *path) noexcept {
    if (path == nullptr || path[0] == '\0') {
        return gltfx_rslt<evdev_fd>::err(
            gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("path"));
    }
    const int fd = ::open(path, evdev_open_flags());
    if (fd < 0) {
        const gltfx_err_code code = evdev_open_error_code(errno);
        return gltfx_rslt<evdev_fd>::err(gltfx_err(code).with_rejected_value("open"));
    }
    return gltfx_rslt<evdev_fd>::ok(evdev_fd(fd));
}

evdev_read_result read_evdev_fd(int fd, std::span<std::byte> buffer) noexcept {
    const ssize_t n = ::read(fd, buffer.data(), buffer.size());
    if (n < 0) {
        const int saved = errno;
        return evdev_read_result{0, evdev_classify_errno(saved)};
    }
    return evdev_read_result{static_cast<std::size_t>(n), evdev_io_error::none};
}

evdev_read_fn make_evdev_reader(int fd) {
    return [fd](std::span<std::byte> buffer) { return read_evdev_fd(fd, buffer); };
}

} // namespace glintfx
