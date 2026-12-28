// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstdint>
#include <optional>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/wayland/window_configure_sequence.hpp"

// window_configure_sequence_test.cpp - W-C' (docs/plano-w6a-janela.md
// fatia 4): five cases - a real size, the 0x0 "keep current size"
// rule, translating maximized+activated, translating fullscreen while
// silently ignoring codes this project does not track (resizing,
// tiled_left), and the single-use serial ack (D-W5-7).
//
// Registered UNGUARDED in tests/CMakeLists.txt (not inside an
// if(UNIX) block), on purpose: window_configure_sequence.{hpp,cpp}
// touches zero Wayland type (see that header's own comment - the
// state codes are plain std::int32_t, not the generated protocol
// enum), the exact same shape tests/CMakeLists.txt's own comment above
// global_catalog_test documents as a PREVIOUS bug it fixed ("Guarding
// them meant these three cases silently never ran on Windows"). Not
// gating this one repeats the fix instead of the mistake.

using glintfx::platform::window_configure_sequence;

GLINTFX_TEST(configure_with_nonzero_size_reports_has_size_true) {
    window_configure_sequence sequence;

    const auto result = sequence.apply_configure(640, 480, {}, 1);

    GLINTFX_CHECK(result.has_size);
    GLINTFX_CHECK(result.width == 640);
    GLINTFX_CHECK(result.height == 480);
    GLINTFX_CHECK(!result.maximized);
    GLINTFX_CHECK(!result.fullscreen);
    GLINTFX_CHECK(!result.activated);
}

GLINTFX_TEST(configure_with_zero_by_zero_size_reports_has_size_false) {
    // xdg_shell.xml's own rule: 0x0 from the compositor means "no size
    // preference, keep whatever you have" - never "resize to zero".
    window_configure_sequence sequence;

    const auto result = sequence.apply_configure(0, 0, {}, 1);

    GLINTFX_CHECK(!result.has_size);
}

// The MIXED case, missing until an adversarial review proved it by
// mutation (GODS_LAWS.md L-36/GL-40, 06/09/2026): the two cases above
// (both zero, both nonzero) pass identically whether apply_configure()
// combines the two dimensions with && or ||, because neither dimension
// is ever zero while the other is nonzero - the review swapped &&
// for || in a copy of the tree, confirmed the mutation reached the
// rebuilt binary, ran this file's own suite in container, and every
// case here stayed green. Only a MIXED size - exactly one dimension
// zero - tells the two operators apart: && (the compositor's own
// contract, xdg_shell.xml - a size hint is a single WIDTHxHEIGHT pair,
// not two independent axes) says a lone zero still means "no size
// preference" for the pair as a whole; || would wrongly report
// has_size == true off the nonzero half alone. The two orders (width
// zero, height zero) are both written out - a fix that only checked
// one operand's position would still leave this exact bug on the
// other side.
GLINTFX_TEST(configure_with_zero_width_only_reports_has_size_false) {
    window_configure_sequence sequence;

    const auto result = sequence.apply_configure(0, 480, {}, 1);

    GLINTFX_CHECK(!result.has_size);
}

GLINTFX_TEST(configure_with_zero_height_only_reports_has_size_false) {
    window_configure_sequence sequence;

    const auto result = sequence.apply_configure(640, 0, {}, 1);

    GLINTFX_CHECK(!result.has_size);
}

GLINTFX_TEST(configure_translates_maximized_and_activated_states) {
    window_configure_sequence sequence;
    const std::array<std::int32_t, 2> states{
        glintfx::platform::k_xdg_toplevel_state_maximized,
        glintfx::platform::k_xdg_toplevel_state_activated,
    };

    const auto result = sequence.apply_configure(800, 600, states, 2);

    GLINTFX_CHECK(result.maximized);
    GLINTFX_CHECK(result.activated);
    GLINTFX_CHECK(!result.fullscreen);
}

GLINTFX_TEST(configure_translates_fullscreen_and_ignores_untracked_states) {
    window_configure_sequence sequence;
    // fullscreen (2), plus resizing (3) and tiled_left (5) - two real
    // xdg_toplevel_state codes this project's v1 deliberately does not
    // track (D-W5-3) - mixed in to prove an untracked code neither
    // crashes nor gets mistaken for one this project does track.
    const std::array<std::int32_t, 3> states{
        glintfx::platform::k_xdg_toplevel_state_fullscreen,
        3,
        5,
    };

    const auto result = sequence.apply_configure(1920, 1080, states, 3);

    GLINTFX_CHECK(result.fullscreen);
    GLINTFX_CHECK(!result.maximized);
    GLINTFX_CHECK(!result.activated);
}

// D-W6b-51 (docs/plano-w6b-fatias-6-8.md): suspended (9) is now
// TRACKED, not silently ignored - the same enumeration-with-untracked-
// codes shape as the test above, but proving the code THIS slice added
// is actually read, mixed with two it still does not track.
GLINTFX_TEST(configure_translates_suspended_and_still_ignores_untracked_states) {
    window_configure_sequence sequence;
    const std::array<std::int32_t, 3> states{
        glintfx::platform::k_xdg_toplevel_state_suspended,
        3,
        5,
    };

    const auto result = sequence.apply_configure(640, 480, states, 4);

    GLINTFX_CHECK(result.suspended);
    GLINTFX_CHECK(!result.maximized);
    GLINTFX_CHECK(!result.fullscreen);
    GLINTFX_CHECK(!result.activated);
}

GLINTFX_TEST(configure_without_suspended_state_leaves_it_false) {
    window_configure_sequence sequence;
    const std::array<std::int32_t, 1> states{
        glintfx::platform::k_xdg_toplevel_state_activated,
    };

    const auto result = sequence.apply_configure(640, 480, states, 5);

    GLINTFX_CHECK(!result.suspended);
    GLINTFX_CHECK(result.activated);
}

GLINTFX_TEST(take_serial_to_ack_is_single_use) {
    window_configure_sequence sequence;
    static_cast<void>(sequence.apply_configure(640, 480, {}, 7));

    const std::optional<std::uint32_t> first = sequence.take_serial_to_ack();
    GLINTFX_CHECK(first.has_value());
    GLINTFX_CHECK(first.value() == 7);

    // A double ack of the same serial must be impossible BY
    // CONSTRUCTION (D-W5-7) - the second call, before any new
    // apply_configure(), has nothing left to hand back.
    const std::optional<std::uint32_t> second = sequence.take_serial_to_ack();
    GLINTFX_CHECK(!second.has_value());
}

GLINTFX_TEST(serial_for_commit_has_nothing_before_any_configure) {
    window_configure_sequence sequence;

    GLINTFX_CHECK(!sequence.serial_for_commit(false).has_value());
    GLINTFX_CHECK(!sequence.serial_for_commit(true).has_value());
}

GLINTFX_TEST(serial_for_commit_answers_at_once_a_configure_that_did_not_resize) {
    window_configure_sequence sequence;
    static_cast<void>(sequence.apply_configure(640, 480, {}, 7));

    GLINTFX_CHECK(sequence.serial_for_commit(false) == std::optional<std::uint32_t>{7});
    // Once per serial, the same rule as take_serial_to_ack() (D-W5-7).
    GLINTFX_CHECK(!sequence.serial_for_commit(false).has_value());
}

GLINTFX_TEST(serial_for_commit_holds_a_resizing_configure_for_one_commit) {
    window_configure_sequence sequence;
    static_cast<void>(sequence.apply_configure(800, 600, {}, 7));

    // This commit carries the buffer drawn before the resize: no ack yet.
    GLINTFX_CHECK(!sequence.serial_for_commit(true).has_value());
    GLINTFX_CHECK(sequence.serial_for_commit(false) == std::optional<std::uint32_t>{7});
    GLINTFX_CHECK(!sequence.serial_for_commit(false).has_value());
}

GLINTFX_TEST(serial_for_commit_never_starves_under_a_resize_on_every_commit) {
    window_configure_sequence sequence;

    // A compositor that sends a new size before every commit (an interactive
    // resize): each commit still answers the configure held by the one before.
    static_cast<void>(sequence.apply_configure(800, 600, {}, 7));
    GLINTFX_CHECK(!sequence.serial_for_commit(true).has_value());
    static_cast<void>(sequence.apply_configure(801, 600, {}, 9));
    GLINTFX_CHECK(sequence.serial_for_commit(true) == std::optional<std::uint32_t>{7});
    static_cast<void>(sequence.apply_configure(802, 600, {}, 11));
    GLINTFX_CHECK(sequence.serial_for_commit(true) == std::optional<std::uint32_t>{9});
    GLINTFX_CHECK(sequence.serial_for_commit(false) == std::optional<std::uint32_t>{11});
}

GLINTFX_TEST(serial_for_commit_prefers_a_newer_configure_over_the_held_one) {
    window_configure_sequence sequence;
    static_cast<void>(sequence.apply_configure(800, 600, {}, 7));
    GLINTFX_CHECK(!sequence.serial_for_commit(true).has_value());

    // A later configure that changes no size, like losing the activated state:
    // xdg-shell.xml, "it only has to ack the last configure event".
    static_cast<void>(sequence.apply_configure(800, 600, {}, 9));
    GLINTFX_CHECK(sequence.serial_for_commit(false) == std::optional<std::uint32_t>{9});
    GLINTFX_CHECK(!sequence.serial_for_commit(false).has_value());
}

GLINTFX_TEST(serial_for_commit_does_not_repeat_the_first_ack) {
    window_configure_sequence sequence;
    static_cast<void>(sequence.apply_configure(640, 480, {}, 1));
    GLINTFX_CHECK(sequence.take_serial_to_ack() == std::optional<std::uint32_t>{1});

    GLINTFX_CHECK(!sequence.serial_for_commit(false).has_value());
}
