// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdint>

#include "draw2d/pod_buffer.hpp"

// draw2d/sweep_event_queue.hpp - R2D-FILL-POLYGON, P4 (D-WP1-0284, Emenda 2, E2 to E4). The event
// queue of one static sweep wave: a binary min-heap over pod_buffer, ordered by a comparator the
// caller injects (a plain function pointer plus its context, so no std::function, which allocates).
// The queue knows nothing about geometry: the wave supplies the exact order of its events. Every
// call to the comparator counts one in `comparisons`, the cost counter of the wave (D-WP1-0280).
// Memory only through the batch allocator (GL-04); no exception crosses the API (GL-22).

namespace glintfx::draw2d {

// finish < crossing < start: the order of kinds at one point (Emenda 2, E3).
enum class sweep_event_kind : std::uint8_t { finish = 0, crossing = 1, start = 2 };

struct sweep_event {
    sweep_event_kind kind;
    std::uint32_t a;
    std::uint32_t b;
};

// True when x must leave the queue before y. It must be a strict weak order.
using sweep_event_less = bool (*)(const void *context, const sweep_event &x,
                                  const sweep_event &y) noexcept;

struct sweep_event_queue {
    pod_buffer<sweep_event> heap{};
    sweep_event_less less = nullptr;
    const void *context = nullptr;
    std::uint64_t comparisons = 0;
};

// Adds one event. False when the allocator refused; the queue is then untouched.
[[nodiscard]] bool push_event(const batch_allocator &allocator, sweep_event_queue &queue,
                              sweep_event event) noexcept;

// Takes the least event into `out`. False when the queue is empty.
[[nodiscard]] bool pop_event(sweep_event_queue &queue, sweep_event &out) noexcept;

// Gives the heap block back and empties the queue.
void release_event_queue(const batch_allocator &allocator, sweep_event_queue &queue) noexcept;

} // namespace glintfx::draw2d
