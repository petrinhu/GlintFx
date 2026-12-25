// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdint>
#include <vector>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_target_table.hpp"
#include "platform/wayland/input_fact_sink.hpp"
#include "platform/wayland/pointer_event_router.hpp"

// wayland_pointer_router_test.cpp - WL-POINTER atom 9, the part that does not touch the
// protocol (ordem-wl-entrada.md section 2.2, rules 8 and 9). The router takes the events
// already read from wl_pointer, as 24.8 fixed-point integers, and delivers facts to the
// window of the surface the pointer is over. The cases pin arrival order, the wheel last,
// the full frame, surfaces without a window, and the mouse_left on close.

namespace {

using glintfx::input_fact_kind;
using glintfx::input_target_table;
using glintfx::platform::input_fact_sink;
using glintfx::platform::pointer_event_router;

constexpr std::uintptr_t k_surface = 0x10;
constexpr std::uintptr_t k_unbound_surface = 0x20;
constexpr std::uint32_t k_window = 3;
constexpr std::uint32_t k_axis_vertical = 0;
constexpr std::uint32_t k_button_left = 0x110;
constexpr std::uint32_t k_button_unknown = 0x0;
constexpr std::int32_t k_one = 256;
constexpr std::size_t k_full_frame_extra = 17;

struct recorder {
    std::vector<std::uint32_t> windows;
    std::vector<input_fact_kind> kinds;
    std::vector<glintfx::gltfx_mouse_button> buttons;
    std::vector<std::uint32_t> native_codes;
};

void record(void *context, std::uint32_t window, const glintfx::input_fact &fact) noexcept {
    auto *seen = static_cast<recorder *>(context);
    seen->windows.push_back(window);
    seen->kinds.push_back(fact.kind);
    seen->buttons.push_back(fact.button);
    seen->native_codes.push_back(fact.native_code);
}

void repeat_ignored(void *, std::uint32_t, glintfx::gltfx_duration) noexcept {}

input_fact_sink sink_for(recorder &seen) {
    return input_fact_sink{&seen, &record, &repeat_ignored};
}

} // namespace

GLINTFX_TEST(enter_and_frame_deliver_to_the_surfaces_window) {
    input_target_table table;
    GLINTFX_CHECK(table.bind(k_surface, k_window));
    recorder seen;
    pointer_event_router router(table, sink_for(seen));
    router.enter(k_surface, 5 * k_one, 6 * k_one);
    router.frame();
    GLINTFX_CHECK(seen.kinds.size() == 1);
    GLINTFX_CHECK(seen.kinds.size() == 1 && seen.kinds[0] == input_fact_kind::mouse_entered);
    GLINTFX_CHECK(seen.windows.size() == 1 && seen.windows[0] == k_window);
}

GLINTFX_TEST(motion_then_wheel_arrive_in_order_with_the_wheel_last) {
    input_target_table table;
    GLINTFX_CHECK(table.bind(k_surface, k_window));
    recorder seen;
    pointer_event_router router(table, sink_for(seen));
    router.enter(k_surface, 0, 0);
    router.frame();
    router.motion(2 * k_one, 3 * k_one);
    router.axis_value120(k_axis_vertical, 120);
    router.frame();
    GLINTFX_CHECK(seen.kinds.size() == 3);
    GLINTFX_CHECK(seen.kinds.size() == 3 && seen.kinds[1] == input_fact_kind::mouse_moved);
    GLINTFX_CHECK(seen.kinds.size() == 3 && seen.kinds[2] == input_fact_kind::wheel_scrolled);
}

GLINTFX_TEST(a_surface_with_no_window_gets_nothing) {
    input_target_table table;
    recorder seen;
    pointer_event_router router(table, sink_for(seen));
    router.enter(k_unbound_surface, 0, 0);
    router.motion(k_one, k_one);
    router.frame();
    GLINTFX_CHECK(seen.kinds.empty());
}

GLINTFX_TEST(a_full_frame_is_flushed_and_nothing_is_lost) {
    input_target_table table;
    GLINTFX_CHECK(table.bind(k_surface, k_window));
    recorder seen;
    pointer_event_router router(table, sink_for(seen));
    router.enter(k_surface, 0, 0);
    router.frame();
    for (std::size_t i = 0; i < k_full_frame_extra; ++i) {
        router.motion(static_cast<std::int32_t>(i) * k_one, 0);
    }
    router.frame();
    GLINTFX_CHECK(seen.kinds.size() == 1 + k_full_frame_extra);
    GLINTFX_CHECK(seen.kinds.size() == 1 + k_full_frame_extra &&
                  seen.kinds.back() == input_fact_kind::mouse_moved);
}

GLINTFX_TEST(leave_delivers_mouse_left_and_close_after_it_adds_nothing) {
    input_target_table table;
    GLINTFX_CHECK(table.bind(k_surface, k_window));
    recorder seen;
    pointer_event_router router(table, sink_for(seen));
    router.enter(k_surface, 0, 0);
    router.frame();
    router.leave();
    router.frame();
    router.close();
    GLINTFX_CHECK(seen.kinds.size() == 2);
    GLINTFX_CHECK(seen.kinds.size() == 2 && seen.kinds[1] == input_fact_kind::mouse_left);
}

GLINTFX_TEST(close_with_the_mouse_inside_delivers_mouse_left) {
    input_target_table table;
    GLINTFX_CHECK(table.bind(k_surface, k_window));
    recorder seen;
    pointer_event_router router(table, sink_for(seen));
    router.enter(k_surface, 0, 0);
    router.frame();
    router.close();
    GLINTFX_CHECK(seen.kinds.size() == 2);
    GLINTFX_CHECK(seen.kinds.size() == 2 && seen.kinds[1] == input_fact_kind::mouse_left);
}

GLINTFX_TEST(an_unknown_button_arrives_as_none_with_its_native_code) {
    input_target_table table;
    GLINTFX_CHECK(table.bind(k_surface, k_window));
    recorder seen;
    pointer_event_router router(table, sink_for(seen));
    router.enter(k_surface, 0, 0);
    router.frame();
    router.button(k_button_unknown, true); // no button number: it still arrives (I11)
    router.button(k_button_left, true);
    router.frame();
    GLINTFX_CHECK(seen.kinds.size() == 3);
    GLINTFX_CHECK(seen.kinds.size() == 3 && seen.buttons[1] == glintfx::gltfx_mouse_button::none);
    GLINTFX_CHECK(seen.native_codes.size() == 3 && seen.native_codes[1] == k_button_unknown);
    GLINTFX_CHECK(seen.kinds.size() == 3 && seen.buttons[2] == glintfx::gltfx_mouse_button::left);
}

GLINTFX_TEST(a_button_code_above_16_bits_arrives_as_none_with_its_whole_code) {
    input_target_table table;
    GLINTFX_CHECK(table.bind(k_surface, k_window));
    recorder seen;
    pointer_event_router router(table, sink_for(seen));
    router.enter(k_surface, 0, 0);
    router.frame();
    router.button(0x10110, true); // truncated to 16 bits it would be BTN_LEFT: it must not be
    router.frame();
    GLINTFX_CHECK(seen.kinds.size() == 2);
    GLINTFX_CHECK(seen.kinds.size() == 2 && seen.buttons[1] == glintfx::gltfx_mouse_button::none);
    GLINTFX_CHECK(seen.native_codes.size() == 2 && seen.native_codes[1] == 0x10110U);
}

GLINTFX_TEST(forget_window_drops_the_mouse_and_its_group_without_delivering) {
    input_target_table table;
    GLINTFX_CHECK(table.bind(k_surface, k_window));
    recorder seen;
    pointer_event_router router(table, sink_for(seen));
    router.enter(k_surface, 0, 0);
    router.frame();              // entered
    router.motion(k_one, k_one); // pending
    router.axis_value120(k_axis_vertical, 120);
    router.forget_window(k_window); // the window is removed: nothing is said, nothing kept
    router.close();                 // the mouse is no longer inside: no mouse_left either
    router.frame();
    GLINTFX_CHECK(seen.kinds.size() == 1);
}

GLINTFX_TEST(a_leave_without_a_surface_reaches_the_window_that_had_the_mouse) {
    input_target_table table;
    GLINTFX_CHECK(table.bind(k_surface, k_window));
    recorder seen;
    pointer_event_router router(table, sink_for(seen));
    router.enter(k_surface, 0, 0);
    router.frame();
    router.leave(); // the surface may be gone: the window that had the mouse is the one told
    router.frame();
    GLINTFX_CHECK(seen.kinds.size() == 2);
    GLINTFX_CHECK(seen.kinds.size() == 2 && seen.kinds[1] == input_fact_kind::mouse_left);
    GLINTFX_CHECK(seen.windows.size() == 2 && seen.windows[1] == k_window);
}

GLINTFX_TEST(closing_drops_a_half_group) {
    input_target_table table;
    GLINTFX_CHECK(table.bind(k_surface, k_window));
    recorder seen;
    pointer_event_router router(table, sink_for(seen));
    router.enter(k_surface, 0, 0);
    router.frame();              // entered
    router.motion(k_one, k_one); // pending, the frame has not come
    router.axis_value120(k_axis_vertical, 120);
    router.close(); // inside: mouse_left, and the pending group is dropped
    GLINTFX_CHECK(seen.kinds.size() == 2);
    GLINTFX_CHECK(seen.kinds.size() == 2 && seen.kinds[1] == input_fact_kind::mouse_left);
    router.enter(k_surface, 0, 0);
    router.frame(); // no wheel from the dropped group comes back
    GLINTFX_CHECK(seen.kinds.size() == 3);
    GLINTFX_CHECK(seen.kinds.size() == 3 && seen.kinds[2] == input_fact_kind::mouse_entered);
}

GLINTFX_TEST(closing_outside_drops_the_wheel_too) {
    input_target_table table;
    GLINTFX_CHECK(table.bind(k_surface, k_window));
    recorder seen;
    pointer_event_router router(table, sink_for(seen));
    router.enter(k_surface, 0, 0);
    router.frame();
    router.leave();
    router.frame(); // entered, left
    router.axis_value120(k_axis_vertical, 120);
    router.close(); // outside: nothing to say, and the wheel is dropped
    router.enter(k_surface, 0, 0);
    router.frame();
    GLINTFX_CHECK(seen.kinds.size() == 3);
    GLINTFX_CHECK(seen.kinds.size() == 3 && seen.kinds[2] == input_fact_kind::mouse_entered);
}
