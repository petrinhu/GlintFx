// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cerrno>
#include <cstddef>
#include <string_view>

#include <fcntl.h>
#include <sys/types.h>
#include <unistd.h>

#include "platform/port/power_saver.hpp"
#include "platform/wayland/power_profile_rule.hpp"

// platform/wayland/power_saver_adapter.hpp - GFX-POWER-SAVER, P2 (D-WP1-0258,
// D-WP1-0259). The Linux reader of the kernel's platform profile. POSIX open,
// read and close only: no popen, no process, no library (GODS_LAWS.md GL-07).
//
// NEVER ALLOCATES: the text sits in a 64-byte buffer on the stack. The rule
// compares the whole text with exact names, and no name is 64 bytes long, so a
// longer file (read only up to 64 bytes) never matches and reads unknown. A
// file that is missing, unreadable or fails mid-read reads unknown.
namespace glintfx::platform {

inline constexpr const char *k_platform_profile_path = "/sys/firmware/acpi/platform_profile";

// The path is an argument only so the test can point at a fake file.
[[nodiscard]] inline gltfx_power_saver read_power_saver_at(const char *path) noexcept {
    const int fd = ::open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        return gltfx_power_saver::unknown;
    }
    char buffer[64];
    std::size_t used = 0;
    while (used < sizeof buffer) {
        const ssize_t n = ::read(fd, buffer + used, sizeof buffer - used);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            ::close(fd);
            return gltfx_power_saver::unknown;
        }
        if (n == 0) {
            break;
        }
        used += static_cast<std::size_t>(n);
    }
    ::close(fd);
    return classify_power_profile(std::string_view{buffer, used});
}

// The concrete reader selected on Linux. Stateless.
class wayland_power_saver_adapter {
  public:
    // Fresh at every call. Never an error, never an exception.
    [[nodiscard]] gltfx_power_saver read() const noexcept {
        return read_power_saver_at(k_platform_profile_path);
    }
};

} // namespace glintfx::platform
