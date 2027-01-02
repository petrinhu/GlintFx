// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>

#include "platform/wayland/egl_display_use_count.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// egl_display_use_count_test.cpp - GL-CTX-SHARED-EGLDISPLAY: who may terminate a shared EGLDisplay.
// The keys are the addresses of plain ints: the atom never looks behind a display handle. No
// platform guard: it runs on every system.

using glintfx::platform::egl_display_acquisition;
using glintfx::platform::egl_display_release;
using glintfx::platform::egl_display_use_count;
using glintfx::platform::k_egl_display_table_capacity;

GLINTFX_TEST(egl_display_use_count_first_use) {
    egl_display_use_count uses;
    const int display = 0;

    GLINTFX_CHECK(uses.acquire(&display) == egl_display_acquisition::first_use);
}

GLINTFX_TEST(egl_display_use_count_repeated_uses_end_at_the_last_one) {
    egl_display_use_count uses;
    const int display = 0;

    GLINTFX_CHECK(uses.acquire(&display) == egl_display_acquisition::first_use);
    GLINTFX_CHECK(uses.acquire(&display) == egl_display_acquisition::shared_use);
    GLINTFX_CHECK(uses.acquire(&display) == egl_display_acquisition::shared_use);
    GLINTFX_CHECK(uses.release(&display) == egl_display_release::still_used);
    GLINTFX_CHECK(uses.release(&display) == egl_display_release::still_used);
    GLINTFX_CHECK(uses.release(&display) == egl_display_release::last_use);
    GLINTFX_CHECK(uses.acquire(&display) == egl_display_acquisition::first_use);
}

GLINTFX_TEST(egl_display_use_count_keeps_two_displays_apart) {
    egl_display_use_count uses;
    const int one = 0;
    const int other = 0;

    GLINTFX_CHECK(uses.acquire(&one) == egl_display_acquisition::first_use);
    GLINTFX_CHECK(uses.acquire(&other) == egl_display_acquisition::first_use);
    GLINTFX_CHECK(uses.release(&one) == egl_display_release::last_use);
    GLINTFX_CHECK(uses.release(&other) == egl_display_release::last_use);
}

GLINTFX_TEST(egl_display_use_count_unknown_display_is_never_the_last_use) {
    egl_display_use_count uses;
    const int held = 0;
    const int stranger = 0;

    GLINTFX_CHECK(uses.acquire(&held) == egl_display_acquisition::first_use);
    GLINTFX_CHECK(uses.release(&stranger) == egl_display_release::unknown);
    GLINTFX_CHECK(uses.release(&held) == egl_display_release::last_use);
    GLINTFX_CHECK(uses.release(&held) == egl_display_release::unknown);
}

// A null key is what a free slot looks like inside: it must never be counted as a display.
GLINTFX_TEST(egl_display_use_count_null_display_is_never_recorded) {
    egl_display_use_count uses;

    GLINTFX_CHECK(uses.acquire(nullptr) == egl_display_acquisition::refused);
    GLINTFX_CHECK(uses.release(nullptr) == egl_display_release::unknown);
}

GLINTFX_TEST(egl_display_use_count_full_table_refuses_only_a_new_display) {
    egl_display_use_count uses;
    const std::array<int, k_egl_display_table_capacity + 1> displays{};
    std::size_t recorded = 0;

    for (std::size_t i = 0; i < k_egl_display_table_capacity; ++i) {
        GLINTFX_CHECK(uses.acquire(&displays[i]) == egl_display_acquisition::first_use);
        ++recorded;
    }
    GLINTFX_CHECK_EQ(recorded, k_egl_display_table_capacity);

    const int *extra = &displays[k_egl_display_table_capacity];
    GLINTFX_CHECK(uses.acquire(extra) == egl_display_acquisition::refused);
    GLINTFX_CHECK(uses.release(extra) == egl_display_release::unknown);
    GLINTFX_CHECK(uses.acquire(displays.data()) == egl_display_acquisition::shared_use);

    GLINTFX_CHECK(uses.release(&displays[1]) == egl_display_release::last_use);
    GLINTFX_CHECK(uses.acquire(extra) == egl_display_acquisition::first_use);
}
