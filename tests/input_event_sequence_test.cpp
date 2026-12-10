// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cstddef>
#include <cstdint>
#include <span>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_event.hpp"
#include "platform/input/input_event_sequence.hpp"

// input_event_sequence_test.cpp - atom 9 of INPUT-SEQUENCE-CORE: promises I2 and I10. The memory
// probe is a fake that counts its calls and answers what the case asks for.

using glintfx::event_draft;
using glintfx::gltfx_input_event;
using glintfx::gltfx_input_event_kind;
using glintfx::input_event_sequence;

namespace {

struct probe_state {
    bool allow = true;
    std::size_t calls = 0;
    std::size_t last_wanted = 0;
};

bool probe_answer(void *context, std::size_t wanted) noexcept {
    auto *state = static_cast<probe_state *>(context);
    ++state->calls;
    state->last_wanted = wanted;
    return state->allow;
}

event_draft key_draft(gltfx_input_event_kind kind) {
    event_draft draft{};
    draft.kind = kind;
    return draft;
}

} // namespace

GLINTFX_TEST(numbers_are_contiguous_from_one_per_window) {
    probe_state probe;
    input_event_sequence sequence(&probe_answer, &probe);
    sequence.start_step();
    sequence.append(key_draft(gltfx_input_event_kind::key_pressed));
    sequence.append(key_draft(gltfx_input_event_kind::key_released));
    sequence.close_step(glintfx::gltfx_time_point{1});
    sequence.start_step();
    sequence.append(key_draft(gltfx_input_event_kind::focus_lost));
    sequence.close_step(glintfx::gltfx_time_point{2});
    const std::span<const gltfx_input_event> listed = sequence.events();
    GLINTFX_CHECK(listed.size() == 1);
    GLINTFX_CHECK(listed.size() == 1 && listed[0].sequence == 3);
}

GLINTFX_TEST(keyboard_and_pointer_events_keep_their_arrival_order) {
    probe_state probe;
    input_event_sequence sequence(&probe_answer, &probe);
    sequence.start_step();
    sequence.append(key_draft(gltfx_input_event_kind::key_pressed));
    sequence.append(key_draft(gltfx_input_event_kind::mouse_moved));
    sequence.append(key_draft(gltfx_input_event_kind::key_released));
    sequence.append(key_draft(gltfx_input_event_kind::mouse_button_pressed));
    sequence.close_step(glintfx::gltfx_time_point{1});
    const std::span<const gltfx_input_event> listed = sequence.events();
    GLINTFX_CHECK(listed.size() == 4);
    GLINTFX_CHECK(listed.size() == 4 && listed[0].kind == gltfx_input_event_kind::key_pressed);
    GLINTFX_CHECK(listed.size() == 4 && listed[1].kind == gltfx_input_event_kind::mouse_moved);
    GLINTFX_CHECK(listed.size() == 4 && listed[2].kind == gltfx_input_event_kind::key_released);
    GLINTFX_CHECK(listed.size() == 4 &&
                  listed[3].kind == gltfx_input_event_kind::mouse_button_pressed);
}

GLINTFX_TEST(reserve_denied_lists_nothing_after_the_first_denial_in_that_step) {
    probe_state probe;
    probe.allow = false;
    input_event_sequence sequence(&probe_answer, &probe);
    sequence.start_step();
    for (std::size_t i = 0; i < 300; ++i) {
        sequence.append(key_draft(gltfx_input_event_kind::mouse_moved));
    }
    sequence.close_step(glintfx::gltfx_time_point{1});
    GLINTFX_CHECK(probe.calls == 1);
    GLINTFX_CHECK(sequence.events().size() == 257);
}

GLINTFX_TEST(events_lost_carries_the_number_after_the_last_lost_one) {
    probe_state probe;
    probe.allow = false;
    input_event_sequence sequence(&probe_answer, &probe);
    sequence.start_step();
    for (std::size_t i = 0; i < 300; ++i) {
        sequence.append(key_draft(gltfx_input_event_kind::mouse_moved));
    }
    sequence.close_step(glintfx::gltfx_time_point{1});
    const std::span<const gltfx_input_event> listed = sequence.events();
    GLINTFX_CHECK(listed.size() == 257);
    GLINTFX_CHECK(listed.size() == 257 && listed[256].kind == gltfx_input_event_kind::events_lost);
    GLINTFX_CHECK(listed.size() == 257 && listed[256].sequence == 301);
}

GLINTFX_TEST(events_lost_count_is_its_number_minus_last_listed_minus_one) {
    probe_state probe;
    probe.allow = false;
    input_event_sequence sequence(&probe_answer, &probe);
    sequence.start_step();
    for (std::size_t i = 0; i < 300; ++i) {
        sequence.append(key_draft(gltfx_input_event_kind::mouse_moved));
    }
    sequence.close_step(glintfx::gltfx_time_point{1});
    const std::span<const gltfx_input_event> listed = sequence.events();
    GLINTFX_CHECK(listed.size() == 257);
    if (listed.size() == 257) {
        const std::uint64_t last_listed = listed[255].sequence;
        const std::uint64_t lost = listed[256].sequence - last_listed - 1;
        GLINTFX_CHECK(lost == 44);
    }
}

GLINTFX_TEST(events_lost_fits_even_when_memory_is_denied) {
    probe_state probe;
    probe.allow = false;
    input_event_sequence sequence(&probe_answer, &probe);
    sequence.start_step();
    for (std::size_t i = 0; i < 1000; ++i) {
        sequence.append(key_draft(gltfx_input_event_kind::key_pressed));
    }
    sequence.close_step(glintfx::gltfx_time_point{1});
    const std::span<const gltfx_input_event> listed = sequence.events();
    GLINTFX_CHECK(!listed.empty());
    GLINTFX_CHECK(!listed.empty() && listed.back().kind == gltfx_input_event_kind::events_lost);
}

GLINTFX_TEST(normal_use_never_asks_for_memory_beyond_the_initial_256) {
    probe_state probe;
    input_event_sequence sequence(&probe_answer, &probe);
    sequence.start_step();
    for (std::size_t i = 0; i < 256; ++i) {
        sequence.append(key_draft(gltfx_input_event_kind::key_pressed));
    }
    sequence.close_step(glintfx::gltfx_time_point{1});
    GLINTFX_CHECK(probe.calls == 0);
    GLINTFX_CHECK(sequence.events().size() == 256);
}

GLINTFX_TEST(ten_thousand_edges_in_one_step_all_come_out_in_order) {
    probe_state probe;
    input_event_sequence sequence(&probe_answer, &probe);
    sequence.start_step();
    for (std::size_t i = 0; i < 10000; ++i) {
        sequence.append(key_draft(gltfx_input_event_kind::key_pressed));
    }
    sequence.close_step(glintfx::gltfx_time_point{1});
    const std::span<const gltfx_input_event> listed = sequence.events();
    GLINTFX_CHECK(listed.size() == 10000);
    if (listed.size() == 10000) {
        GLINTFX_CHECK(listed[0].sequence == 1);
        GLINTFX_CHECK(listed[9999].sequence == 10000);
    }
}
