// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/sweep_event_queue.hpp"

#include <cstddef>
#include <utility>

namespace glintfx::draw2d {

namespace {

// Every call of the injected comparator counts one, so the cost of the heap is in the report.
bool less_counted(sweep_event_queue &queue, const sweep_event &x, const sweep_event &y) noexcept {
    ++queue.comparisons;
    return queue.less(queue.context, x, y);
}

void sift_up(sweep_event_queue &queue, std::size_t index) noexcept {
    sweep_event *heap = queue.heap.data;
    while (index > 0) {
        const std::size_t parent = (index - 1) / 2;
        if (!less_counted(queue, heap[index], heap[parent])) {
            return;
        }
        std::swap(heap[index], heap[parent]);
        index = parent;
    }
}

void sift_down(sweep_event_queue &queue, std::size_t index) noexcept {
    sweep_event *heap = queue.heap.data;
    const std::size_t size = queue.heap.size;
    for (;;) {
        const std::size_t left = 2 * index + 1;
        if (left >= size) {
            return;
        }
        std::size_t child = left;
        const std::size_t right = left + 1;
        if (right < size && less_counted(queue, heap[right], heap[left])) {
            child = right;
        }
        if (!less_counted(queue, heap[child], heap[index])) {
            return;
        }
        std::swap(heap[index], heap[child]);
        index = child;
    }
}

} // namespace

bool push_event(const batch_allocator &allocator, sweep_event_queue &queue,
                sweep_event event) noexcept {
    if (!ensure_room<sweep_event>(allocator, queue.heap, 1)) {
        return false;
    }
    queue.heap.data[queue.heap.size] = event;
    ++queue.heap.size;
    sift_up(queue, queue.heap.size - 1);
    return true;
}

bool pop_event(sweep_event_queue &queue, sweep_event &out) noexcept {
    if (queue.heap.size == 0) {
        return false;
    }
    out = queue.heap.data[0];
    --queue.heap.size;
    if (queue.heap.size > 0) {
        queue.heap.data[0] = queue.heap.data[queue.heap.size];
        sift_down(queue, 0);
    }
    return true;
}

void release_event_queue(const batch_allocator &allocator, sweep_event_queue &queue) noexcept {
    allocator.release(queue.heap.data);
    queue.heap = pod_buffer<sweep_event>{};
    queue.comparisons = 0;
}

} // namespace glintfx::draw2d
