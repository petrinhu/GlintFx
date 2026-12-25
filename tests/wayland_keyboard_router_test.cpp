// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>
#include <span>
#include <vector>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_target_table.hpp"
#include "platform/wayland/input_fact_sink.hpp"
#include "platform/wayland/keyboard_event_router.hpp"

// wayland_keyboard_router_test.cpp - WL-KEYBOARD atom 4, the part that does not touch the
// protocol (ordem-wl-entrada.md section 2.1, rule 4 and the test table of section 3). The
// router takes the events already read from wl_keyboard and delivers facts to the focused
// window. The cases pin: the enter list gives the modifiers and no key facts; a surface with no
// window gets no focus; the kernel codes are kept; a null leave still loses the focus of the
// window that had it; keys after a leave are ignored; close with focus says focus_lost; the
// repeat rate and delay reach the sink.

namespace {

using glintfx::input_fact_kind;
using glintfx::input_target_table;
using glintfx::platform::input_fact_sink;
using glintfx::platform::keyboard_event_router;

constexpr std::uintptr_t k_surface = 0x40;
constexpr std::uintptr_t k_unbound_surface = 0x50;
constexpr std::uint32_t k_window = 6;
constexpr std::uint32_t k_key_a = 30;          // KEY_A, the kernel's code, unchanged
constexpr std::uint32_t k_key_left_shift = 42; // KEY_LEFTSHIFT
constexpr std::uint8_t k_shift_bit = 0x02;     // left shift in the modifier mask

struct recorder {
    std::vector<std::uint32_t> windows;
    std::vector<input_fact_kind> kinds;
    std::vector<std::uint8_t> bits;
    std::vector<std::uint32_t> native_codes;
    std::vector<glintfx::gltfx_physical_key> keys;
    std::uint32_t repeat_rate = 0;
    std::int64_t repeat_delay_ns = -1;
    int repeat_calls = 0;
};

void record(void *context, std::uint32_t window, const glintfx::input_fact &fact) noexcept {
    auto *seen = static_cast<recorder *>(context);
    seen->windows.push_back(window);
    seen->kinds.push_back(fact.kind);
    seen->bits.push_back(fact.modifier_bits);
    seen->native_codes.push_back(fact.native_code);
    seen->keys.push_back(fact.key);
}

void record_repeat(void *context, std::uint32_t rate, glintfx::gltfx_duration delay) noexcept {
    auto *seen = static_cast<recorder *>(context);
    seen->repeat_rate = rate;
    seen->repeat_delay_ns = delay.nanoseconds;
    ++seen->repeat_calls;
}

input_fact_sink sink_for(recorder &seen) { return input_fact_sink{&seen, &record, &record_repeat}; }

} // namespace

GLINTFX_TEST(enter_gives_focus_and_the_modifiers_of_its_list) {
    input_target_table table;
    GLINTFX_CHECK(table.bind(k_surface, k_window));
    recorder seen;
    keyboard_event_router router(table, sink_for(seen));
    const std::uint32_t keys[] = {k_key_left_shift};
    router.enter(k_surface, keys);
    GLINTFX_CHECK(seen.kinds.size() == 1);
    GLINTFX_CHECK(seen.kinds.size() == 1 && seen.kinds[0] == input_fact_kind::focus_gained);
    GLINTFX_CHECK(seen.bits.size() == 1 && seen.bits[0] == k_shift_bit);
    GLINTFX_CHECK(router.has_focus());
}

GLINTFX_TEST(the_other_keys_of_the_enter_list_generate_nothing) {
    input_target_table table;
    GLINTFX_CHECK(table.bind(k_surface, k_window));
    recorder seen;
    keyboard_event_router router(table, sink_for(seen));
    const std::uint32_t keys[] = {k_key_a, k_key_left_shift};
    router.enter(k_surface, keys);
    GLINTFX_CHECK(seen.kinds.size() == 1); // only focus_gained: rule 4 and I6
}

GLINTFX_TEST(a_surface_with_no_window_gets_no_focus_and_its_keys_are_ignored) {
    input_target_table table;
    recorder seen;
    keyboard_event_router router(table, sink_for(seen));
    router.enter(k_unbound_surface, {});
    router.key(k_key_a, true);
    GLINTFX_CHECK(seen.kinds.empty());
    GLINTFX_CHECK(!router.has_focus());
}

GLINTFX_TEST(a_key_keeps_the_kernel_code_and_the_current_modifiers) {
    input_target_table table;
    GLINTFX_CHECK(table.bind(k_surface, k_window));
    recorder seen;
    keyboard_event_router router(table, sink_for(seen));
    router.enter(k_surface, {});
    router.key(k_key_left_shift, true);
    router.key(k_key_a, true);
    GLINTFX_CHECK(seen.kinds.size() == 3);
    GLINTFX_CHECK(seen.kinds.size() == 3 && seen.kinds[2] == input_fact_kind::key_pressed);
    GLINTFX_CHECK(seen.native_codes.size() == 3 && seen.native_codes[2] == k_key_a);
    GLINTFX_CHECK(seen.bits.size() == 3 && seen.bits[2] == k_shift_bit);
}

GLINTFX_TEST(a_null_leave_still_loses_the_focus_of_the_window_that_had_it) {
    input_target_table table;
    GLINTFX_CHECK(table.bind(k_surface, k_window));
    recorder seen;
    keyboard_event_router router(table, sink_for(seen));
    router.enter(k_surface, {});
    router.leave(); // the surface may be null: the window that had the focus is the one told
    GLINTFX_CHECK(seen.kinds.size() == 2);
    GLINTFX_CHECK(seen.kinds.size() == 2 && seen.kinds[1] == input_fact_kind::focus_lost);
    GLINTFX_CHECK(seen.windows.size() == 2 && seen.windows[1] == k_window);
    GLINTFX_CHECK(!router.has_focus());
}

GLINTFX_TEST(keys_after_a_leave_are_ignored) {
    input_target_table table;
    GLINTFX_CHECK(table.bind(k_surface, k_window));
    recorder seen;
    keyboard_event_router router(table, sink_for(seen));
    router.enter(k_surface, {});
    router.leave();
    router.key(k_key_a, true);
    GLINTFX_CHECK(seen.kinds.size() == 2);
}

GLINTFX_TEST(close_with_focus_delivers_focus_lost_once) {
    input_target_table table;
    GLINTFX_CHECK(table.bind(k_surface, k_window));
    recorder seen;
    keyboard_event_router router(table, sink_for(seen));
    router.enter(k_surface, {});
    router.close();
    router.close(); // a second close finds no focus and says nothing
    GLINTFX_CHECK(seen.kinds.size() == 2);
    GLINTFX_CHECK(seen.kinds.size() == 2 && seen.kinds[1] == input_fact_kind::focus_lost);
}

GLINTFX_TEST(repeat_info_reaches_the_sink_with_the_delay_in_nanoseconds) {
    input_target_table table;
    recorder seen;
    keyboard_event_router router(table, sink_for(seen));
    router.repeat_info(25, 600);
    GLINTFX_CHECK(seen.repeat_calls == 1);
    GLINTFX_CHECK(seen.repeat_rate == 25);
    GLINTFX_CHECK(seen.repeat_delay_ns == 600LL * 1000000LL);
}

GLINTFX_TEST(forget_window_clears_focus_without_delivering) {
    input_target_table table;
    GLINTFX_CHECK(table.bind(k_surface, k_window));
    recorder seen;
    keyboard_event_router router(table, sink_for(seen));
    router.enter(k_surface, {});
    router.forget_window(k_window); // the window is being removed: no focus_lost (rule 5)
    GLINTFX_CHECK(!router.has_focus());
    router.key(k_key_a, true);
    GLINTFX_CHECK(seen.kinds.size() == 1); // only the focus_gained of the enter
}

GLINTFX_TEST(a_key_code_above_16_bits_arrives_as_unknown_with_its_whole_code) {
    input_target_table table;
    GLINTFX_CHECK(table.bind(k_surface, k_window));
    recorder seen;
    keyboard_event_router router(table, sink_for(seen));
    router.enter(k_surface, {});
    router.key(0x1002AU, true); // 42 with a high bit: not left shift, and not truncated to it
    GLINTFX_CHECK(seen.kinds.size() == 2);
    GLINTFX_CHECK(seen.kinds.size() == 2 && seen.keys[1] == glintfx::gltfx_physical_key::unknown);
    GLINTFX_CHECK(seen.native_codes.size() == 2 && seen.native_codes[1] == 0x1002AU);
    GLINTFX_CHECK(seen.bits.size() == 2 && seen.bits[1] == 0);
}
