// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/sweep_wave.hpp"

#include <algorithm>
#include <cstdint>

#include "draw2d/sweep_event_queue.hpp"
#include "draw2d/sweep_side.hpp"
#include "draw2d/sweep_status_tree.hpp"
#include "draw2d/sweep_wave_band.hpp"
#include "draw2d/sweep_wave_order.hpp"
#include "draw2d/sweep_wave_pairs.hpp"

namespace glintfx::draw2d {

namespace {

// Everything one wave holds while it runs. The predicate counter is the one the side functions
// read.
struct wave_run {
    // Motive (Emenda 6): a default initializer would let a construction site forget the
    // caller's allocator and bypass it, including the failing allocator of the R3 tests.
    // reason: reference member, bound by aggregate init at every construction site.
    // cppcheck-suppress uninitMemberVarNoCtor
    const batch_allocator &allocator;
    const pod_buffer<polygon_piece> &swept_pieces;
    std::uint64_t predicate_calls = 0;
    std::uint64_t classify_calls = 0;
    bool order_fault = false;
    sweep_side_view view{};
    sweep_cmp_context cmp{};
    sweep_event_queue queue{};
    sweep_status_tree tree{};
    pod_buffer<std::uint32_t> starts{}; // U: segments that start at the point being processed
    pod_buffer<std::uint32_t> band{};   // R: active segments that pass through the point
    pod_buffer<std::uint32_t> order{};  // N: the segments to insert, in the order they leave
    pod_buffer<wave_pair> pairs{};
};

wave_status from_status_op(status_op op) noexcept {
    return op == status_op::ok        ? wave_status::ok
           : op == status_op::refused ? wave_status::out_of_memory
                                      : wave_status::too_many_crossings;
}

bool push_id(const batch_allocator &allocator, pod_buffer<std::uint32_t> &ids,
             std::uint32_t id) noexcept {
    if (!ensure_room(allocator, ids, 1)) {
        return false;
    }
    ids.data[ids.size++] = id;
    return true;
}

void prepare(wave_run &run) noexcept {
    run.view = sweep_side_view{run.swept_pieces.data, &run.predicate_calls};
    run.cmp.view = run.view;
    run.queue.less = sweep_event_before;
    run.queue.context = &run.view;
}

bool enqueue(wave_run &run, sweep_event_kind kind, std::uint32_t a, std::uint32_t b) noexcept {
    return push_event(run.allocator, run.queue, sweep_event{kind, a, b});
}

// Two events per segment: its start at the left end and its finish at the right end.
bool seed_events(wave_run &run) noexcept {
    for (std::size_t i = 0; i < run.swept_pieces.size; ++i) {
        const auto id = static_cast<std::uint32_t>(i);
        if (!enqueue(run, sweep_event_kind::start, id, 0) ||
            !enqueue(run, sweep_event_kind::finish, id, 0)) {
            return false;
        }
    }
    return true;
}

bool top_is_at(const wave_run &run, const sweep_point &point) noexcept {
    return compare_sweep_points(run.view, event_point(run.view, run.queue.heap.data[0]), point) ==
           0;
}

// Pops the least event and every event at its point: those are one point of the sweep (E3).
bool take_group(wave_run &run, sweep_point &point) noexcept {
    sweep_event first{};
    if (!pop_event(run.queue, first)) {
        return false;
    }
    point = event_point(run.view, first);
    run.starts.size = 0;
    if (first.kind == sweep_event_kind::start && !push_id(run.allocator, run.starts, first.a)) {
        return false;
    }
    while (run.queue.heap.size > 0 && top_is_at(run, point)) {
        sweep_event next{};
        if (!pop_event(run.queue, next)) {
            return false;
        }
        if (next.kind == sweep_event_kind::start && !push_id(run.allocator, run.starts, next.a)) {
            return false;
        }
    }
    return true;
}

bool gather_band(wave_run &run, const sweep_point &point) noexcept {
    run.band.size = 0;
    const band_query query{run.allocator, run.tree, run.view, point};
    return collect_band(query, run.band);
}

// Every pair of R and U is registered; classification later decides which of them count (E-pairs).
wave_status register_pairs(wave_run &run) noexcept {
    const std::size_t m = run.band.size + run.starts.size;
    // All pairs through one point meet there: past the ceiling in one point, the call is refused.
    if (m >= 2 && m * (m - 1) / 2 > k_wave_pair_ceiling) {
        return wave_status::too_many_crossings;
    }
    run.order.size = 0;
    for (std::size_t i = 0; i < run.band.size; ++i) {
        if (!push_id(run.allocator, run.order, run.band.data[i])) {
            return wave_status::out_of_memory;
        }
    }
    for (std::size_t i = 0; i < run.starts.size; ++i) {
        if (!push_id(run.allocator, run.order, run.starts.data[i])) {
            return wave_status::out_of_memory;
        }
    }
    for (std::size_t i = 0; i < m; ++i) {
        for (std::size_t j = i + 1; j < m; ++j) {
            if (!add_pair(run.allocator, run.pairs, run.order.data[i], run.order.data[j])) {
                return wave_status::out_of_memory;
            }
        }
    }
    return wave_status::ok;
}

wave_status erase_band(wave_run &run) noexcept {
    const status_order delete_order{cmp_delete, &run.cmp};
    for (std::size_t i = 0; i < run.band.size; ++i) {
        const status_op op = status_erase(run.tree, run.band.data[i], delete_order);
        if (op != status_op::ok) {
            run.order_fault = op == status_op::fault;
            return from_status_op(op);
        }
    }
    return wave_status::ok;
}

// True when one endpoint of the segment is the point: such a segment leaves the sweep here.
bool ends_at(const wave_run &run, const sweep_point &point, std::uint32_t id) noexcept {
    const polygon_piece &segment = run.swept_pieces.data[id];
    const sweep_point left{false, segment.left, 0, 0};
    const sweep_point right{false, segment.right, 0, 0};
    return compare_sweep_points(run.view, point, left) == 0 ||
           compare_sweep_points(run.view, point, right) == 0;
}

// N: the band segments that go on past the point, plus the segments that start there, in the order
// they have just to the right of the point.
bool build_order(wave_run &run, const sweep_point &point) noexcept {
    run.order.size = 0;
    for (std::size_t i = 0; i < run.band.size; ++i) {
        const std::uint32_t id = run.band.data[i];
        if (!ends_at(run, point, id) && !push_id(run.allocator, run.order, id)) {
            return false;
        }
    }
    for (std::size_t i = 0; i < run.starts.size; ++i) {
        if (!push_id(run.allocator, run.order, run.starts.data[i])) {
            return false;
        }
    }
    const sweep_side_view view = run.view;
    std::sort(run.order.data, run.order.data + run.order.size,
              [view](std::uint32_t x, std::uint32_t y) { return dir_less_right(view, x, y); });
    return true;
}

wave_status insert_order(wave_run &run) noexcept {
    const status_order insert_ctx{cmp_insert, &run.cmp};
    for (std::size_t i = 0; i < run.order.size; ++i) {
        const status_op op = status_insert(run.allocator, run.tree, run.order.data[i], insert_ctx);
        if (op != status_op::ok) {
            return from_status_op(op);
        }
    }
    return wave_status::ok;
}

// testa(a, b, p) of §3: registers the pair, and queues its crossing when the crossing lies after p.
wave_status test_pair(wave_run &run, std::uint32_t x, std::uint32_t y,
                      const sweep_point &point) noexcept {
    if (!add_pair(run.allocator, run.pairs, x, y)) {
        return wave_status::out_of_memory;
    }
    ++run.classify_calls;
    if (!crosses_properly(run.swept_pieces.data[x], run.swept_pieces.data[y])) {
        return wave_status::ok;
    }
    const sweep_point crossing{true, {}, x, y};
    if (compare_sweep_points(run.view, crossing, point) <= 0) {
        return wave_status::ok;
    }
    return enqueue(run, sweep_event_kind::crossing, x, y) ? wave_status::ok
                                                          : wave_status::out_of_memory;
}

wave_status test_neighbours(wave_run &run, const sweep_point &point) noexcept {
    const band_query query{run.allocator, run.tree, run.view, point};
    std::uint32_t below = 0;
    std::uint32_t above = 0;
    const bool has_below = find_below(query, below);
    const bool has_above = find_above(query, above);
    if (run.order.size == 0) {
        return has_below && has_above ? test_pair(run, below, above, point) : wave_status::ok;
    }
    if (has_below) {
        const wave_status st = test_pair(run, below, run.order.data[0], point);
        if (st != wave_status::ok) {
            return st;
        }
    }
    if (has_above) {
        return test_pair(run, run.order.data[run.order.size - 1], above, point);
    }
    return wave_status::ok;
}

// One point of the sweep (§3): collect the band, register its pairs, take it out, put it back in
// its new order, and test the new neighbours.
wave_status process_point(wave_run &run, const sweep_point &point) noexcept {
    run.cmp.point = point;
    if (!gather_band(run, point)) {
        return wave_status::out_of_memory;
    }
    wave_status st = register_pairs(run);
    if (st != wave_status::ok) {
        return st;
    }
    st = erase_band(run);
    if (st != wave_status::ok || !build_order(run, point)) {
        return st != wave_status::ok ? st : wave_status::out_of_memory;
    }
    st = insert_order(run);
    if (st != wave_status::ok) {
        return st;
    }
    return test_neighbours(run, point);
}

wave_status sweep_all(wave_run &run) noexcept {
    if (!status_init(run.allocator, run.tree) || !seed_events(run)) {
        return wave_status::out_of_memory;
    }
    while (run.queue.heap.size > 0) {
        sweep_point point;
        if (!take_group(run, point)) {
            return wave_status::out_of_memory;
        }
        const wave_status st = process_point(run, point);
        if (st != wave_status::ok) {
            return st;
        }
    }
    return wave_status::ok;
}

// Classifies each distinct pair once, after the sweep: counts it, and collects its cuts.
wave_status classify_all(wave_run &run, wave_result &result) noexcept {
    sort_unique_pairs(run.pairs);
    for (std::size_t i = 0; i < run.pairs.size; ++i) {
        ++run.classify_calls;
        if (!cut_pair(run.allocator, run.swept_pieces, run.pairs.data[i], result)) {
            return wave_status::out_of_memory;
        }
    }
    return wave_status::ok;
}

void release_run(wave_run &run) noexcept {
    release_event_queue(run.allocator, run.queue);
    status_release(run.allocator, run.tree);
    for (pod_buffer<std::uint32_t> *ids : {&run.starts, &run.band, &run.order}) {
        if (ids->data != nullptr) {
            run.allocator.release(ids->data);
        }
        *ids = {};
    }
    if (run.pairs.data != nullptr) {
        run.allocator.release(run.pairs.data);
    }
    run.pairs = {};
}

} // namespace

wave_status run_sweep_wave(const batch_allocator &allocator,
                           const pod_buffer<polygon_piece> &swept_pieces,
                           wave_result &result) noexcept {
    wave_run run{allocator, swept_pieces};
    prepare(run);
    wave_status st = sweep_all(run);
    if (st == wave_status::ok) {
        st = classify_all(run, result);
    }
    result.queue_comparisons = run.queue.comparisons;
    result.predicate_calls = run.predicate_calls;
    result.tree_visits = run.tree.visits;
    result.classify_calls = run.classify_calls;
    result.order_fault = run.order_fault;
    result.comparisons = result.queue_comparisons + result.predicate_calls + result.tree_visits +
                         result.classify_calls;
    release_run(run);
    return st;
}

void release_wave_result(const batch_allocator &allocator, wave_result &result) noexcept {
    if (result.cuts.data != nullptr) {
        allocator.release(result.cuts.data);
    }
    result.cuts = {};
    result.counted = 0;
    result.moved = false;
    result.comparisons = 0;
    result.queue_comparisons = 0;
    result.predicate_calls = 0;
    result.tree_visits = 0;
    result.classify_calls = 0;
    result.order_fault = false;
}

} // namespace glintfx::draw2d
