// SPDX-License-Identifier: AGPL-3.0-or-later
// example_escape_tap.cpp - one Escape press and release, sent to the nested compositor of the test
// container (APP-EXAMPLES L4b). The capture driver runs it again and again while an example waits
// for Escape, until the example exits; each call is one tap, so the driver owns the repetition and
// the time budget. It uses the same fake-input injector as the input tests, so it never opens
// /dev/uinput and never reads the host's runtime directory: connect() refuses anywhere but the
// container (injection_guard.hpp).
//
// USAGE: example_escape_tap        (no arguments)
// EXIT: 0 the tap was sent; 1 refused or not connected (the reason goes to stderr); 2 bad usage.

#include <cstdint>
#include <cstdio>
#include <string>

#include "fake_input_injector.hpp"

namespace {

// KEY_ESC of linux/input-event-codes.h: the code the injector takes (the same one
// input_driver_wayland.cpp sends for physical escape_key).
constexpr std::uint32_t k_key_escape = 1;

} // namespace

int main(int argc, char **) {
    if (argc != 1) {
        (void)std::fprintf(stderr, "usage: example_escape_tap   (no arguments)\n");
        return 2;
    }
    std::string refusal;
    if (!glintfx::container::test_container_facts_ok(refusal)) {
        (void)std::fprintf(stderr, "example_escape_tap: %s\n", refusal.c_str());
        return 1;
    }
    glintfx::container::fake_input_injector injector;
    if (!injector.connect()) {
        (void)std::fprintf(stderr, "example_escape_tap: %s\n",
                           std::string(injector.refusal()).c_str());
        return 1;
    }
    injector.tap(k_key_escape);
    injector.disconnect();
    return 0;
}
