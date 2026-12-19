// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <string_view>

// tests/container/injection_guard.hpp - WL-KEYBOARD section 4 (ordem-wl-entrada.md): the
// one question the fake-input injector asks before it connects or opens a window. The
// host's live session also offers the fake-input protocol, so a test run outside the
// container would type into the user's own session. The answer is yes only when the
// runtime directory is the container's, the socket is the container's, and the ready
// marker the container publishes is present. Pure: no I/O, the caller reads the facts.

namespace glintfx::container {

inline constexpr std::string_view k_container_runtime_dir = "/run/glintfx-test";
inline constexpr std::string_view k_container_socket = "glintfx-test";
// Version 5 is the first one with destroy; version 4 has key but not destroy.
inline constexpr std::uint32_t k_min_fake_input_version = 5;

[[nodiscard]] constexpr bool inside_the_test_container(std::string_view runtime_dir,
                                                       std::string_view socket, bool ready_marker,
                                                       bool inherited_socket) noexcept {
    return !inherited_socket && ready_marker && runtime_dir == k_container_runtime_dir &&
           socket == k_container_socket;
}

[[nodiscard]] constexpr bool fake_input_version_is_enough(std::uint32_t version) noexcept {
    return version >= k_min_fake_input_version;
}

} // namespace glintfx::container
