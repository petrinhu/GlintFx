// SPDX-License-Identifier: AGPL-3.0-or-later
#include <string_view>

#include "container/injection_guard.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// container_injection_guard_test.cpp - WL-KEYBOARD section 4 (ordem-wl-entrada.md):
// the fake-input injector connects only inside the test container. The guard is a
// pure function over three facts, so it is proven here, on the host, with no
// compositor and no socket. A test run outside the container would otherwise type
// into the live session (GODS_LAWS.md GL-09).

GLINTFX_TEST(a_live_session_is_refused) {
    // The host session: its own runtime directory and its own socket, with the marker present.
    GLINTFX_CHECK(
        !glintfx::container::inside_the_test_container("/run/user/1000", "wayland-0", true));
}

GLINTFX_TEST(the_test_container_is_accepted) {
    GLINTFX_CHECK(
        glintfx::container::inside_the_test_container("/run/glintfx-test", "glintfx-test", true));
}

GLINTFX_TEST(a_missing_ready_marker_is_refused) {
    GLINTFX_CHECK(
        !glintfx::container::inside_the_test_container("/run/glintfx-test", "glintfx-test", false));
}

GLINTFX_TEST(a_right_directory_with_the_host_socket_name_is_refused) {
    // The socket name alone is not enough: the directory has to be the container's too.
    GLINTFX_CHECK(
        !glintfx::container::inside_the_test_container("/run/user/1000", "glintfx-test", true));
}
