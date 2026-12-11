// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cstddef>
#include <cstdint>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"
#include "platform/input/input_fact.hpp"
#include "platform/wayland/input_fact_sink.hpp"
#include "platform/wayland/seat_input.hpp"

// wayland_seat_input_test.cpp - INPUT-EVENTS atom 5 (ordem section 5 and section 6). The table
// grows on demand; add_window answers false only when the table is refused memory. The probe is a
// test seam: the seat takes it through its own constructor, so no real allocation fails.

namespace {

using glintfx::platform::input_fact_sink;
using glintfx::platform::seat_input;

void drop_fact(void *, std::uint32_t, const glintfx::input_fact &) noexcept {}
void drop_rate(void *, std::uint32_t, glintfx::gltfx_duration) noexcept {}

bool refuse_every_growth(void *, std::size_t) noexcept { return false; }

bool grant_every_growth(void *, std::size_t) noexcept { return true; }

input_fact_sink dropping_sink() noexcept {
    return input_fact_sink{.context = nullptr, .deliver = &drop_fact, .repeat_changed = &drop_rate};
}

} // namespace

GLINTFX_TEST(attach_answers_false_without_memory) {
    seat_input seats(dropping_sink(), &refuse_every_growth, nullptr);
    int marker = 0;
    auto *surface = reinterpret_cast<wl_surface *>(&marker);

    GLINTFX_CHECK(!seats.add_window(surface, 1));
}

GLINTFX_TEST(attach_answers_true_when_memory_is_granted) {
    seat_input seats(dropping_sink(), &grant_every_growth, nullptr);
    int marker = 0;
    auto *surface = reinterpret_cast<wl_surface *>(&marker);

    GLINTFX_CHECK(seats.add_window(surface, 1));
    seats.remove_window(surface);
}
