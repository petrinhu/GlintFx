// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "draw2d/polygon_crossings.hpp"

#include <algorithm>
#include <utility>

#include "draw2d/polygon_rebuild.hpp"
#include "draw2d/sweep_wave.hpp"

namespace glintfx::draw2d {

namespace {

// W_max of D-WP1-0284 (Emenda 2, §1): a call whose third wave still moves a point is refused.
constexpr std::size_t k_max_waves = 3;

// The canonical piece of one input edge: its ends in lexicographic order, the weight of its
// direction.
polygon_piece canonical_piece(const polygon_edge &e) noexcept {
    if (point_before(e.to, e.from)) {
        return polygon_piece{e.to, e.from, -1};
    }
    return polygon_piece{e.from, e.to, 1};
}

bool make_initial(const batch_allocator &allocator, const pod_buffer<polygon_edge> &edges,
                  pod_buffer<polygon_piece> &out) noexcept {
    for (std::size_t i = 0; i < edges.size; ++i) {
        if (!ensure_room(allocator, out, 1)) {
            return false;
        }
        out.data[out.size++] = canonical_piece(edges.data[i]);
    }
    return true;
}

void release_buffer(const batch_allocator &allocator, auto &buffer) noexcept {
    if (buffer.data != nullptr) {
        allocator.release(buffer.data);
    }
    buffer = {};
}

// Adds the weights of the adjacent pieces that coincide, and drops the ones whose weights cancel.
void merge_coincident(pod_buffer<polygon_piece> &swept_pieces) noexcept {
    std::size_t kept = 0;
    for (std::size_t r = 0; r < swept_pieces.size; ++r) {
        if (kept > 0 && same_point(swept_pieces.data[kept - 1].left, swept_pieces.data[r].left) &&
            same_point(swept_pieces.data[kept - 1].right, swept_pieces.data[r].right)) {
            swept_pieces.data[kept - 1].weight += swept_pieces.data[r].weight;
        } else {
            swept_pieces.data[kept++] = swept_pieces.data[r];
        }
    }
    std::size_t out = 0;
    for (std::size_t r = 0; r < kept; ++r) {
        if (swept_pieces.data[r].weight != 0) {
            swept_pieces.data[out++] = swept_pieces.data[r];
        }
    }
    swept_pieces.size = out;
}

crossing_status copy_out(const batch_allocator &allocator, const pod_buffer<polygon_piece> &from,
                         pod_buffer<polygon_piece> &to) noexcept {
    for (std::size_t i = 0; i < from.size; ++i) {
        if (!ensure_room(allocator, to, 1)) {
            return crossing_status::out_of_memory;
        }
        to.data[to.size++] = from.data[i];
    }
    return crossing_status::ok;
}

crossing_status from_wave_status(wave_status st) noexcept {
    switch (st) {
    case wave_status::ok:
        return crossing_status::ok;
    case wave_status::out_of_memory:
        return crossing_status::out_of_memory;
    case wave_status::too_many_crossings:
        break;
    }
    return crossing_status::too_many_crossings;
}

// Counts one wave against the report and the internal ceiling (the unit of D-WP1-0215).
crossing_status account_wave(crossing_report &report, const wave_result &wr) noexcept {
    if (report.rounds == 1) {
        report.input_crossings = wr.counted;
    }
    report.created_points += wr.counted;
    if (report.created_points > k_polygon_internal_crossing_ceiling) {
        return crossing_status::too_many_crossings;
    }
    return crossing_status::ok;
}

// Applies the cuts of a wave to the pieces, in a second buffer, then sorts and merges them.
bool apply_wave(const batch_allocator &allocator, pod_buffer<polygon_piece> &swept_pieces,
                pod_buffer<polygon_piece> &scratch, wave_result &wr) noexcept {
    scratch.size = 0;
    if (!rebuild_pieces(allocator, swept_pieces, wr.cuts, scratch)) {
        return false;
    }
    std::swap(swept_pieces, scratch);
    std::sort(swept_pieces.data, swept_pieces.data + swept_pieces.size, piece_before);
    merge_coincident(swept_pieces);
    return true;
}

// The state of the chain of waves: the pieces the next wave sweeps, a buffer for the cut result,
// and the report the waves fill.
struct wave_chain {
    // Motive (Emenda 6): a default initializer would let a construction site forget the
    // caller's allocator and bypass it, including the failing allocator of the R3 tests.
    // reason: reference member, bound by aggregate init at every construction site.
    // cppcheck-suppress uninitMemberVarNoCtor
    const batch_allocator &allocator;
    crossing_report &report;
    pod_buffer<polygon_piece> current{};
    pod_buffer<polygon_piece> scratch{};
};

// One wave: sweep, count, cut. `more` is set when the wave moved a point, so another wave is due.
crossing_status run_wave(wave_chain &chain, bool &more) noexcept {
    wave_result wr;
    const wave_status st = run_sweep_wave(chain.allocator, chain.current, wr);
    ++chain.report.rounds;
    chain.report.comparisons += wr.comparisons;
    chain.report.order_fault = chain.report.order_fault || wr.order_fault;
    crossing_status out = from_wave_status(st);
    if (out == crossing_status::ok) {
        out = account_wave(chain.report, wr);
    }
    if (out == crossing_status::ok &&
        !apply_wave(chain.allocator, chain.current, chain.scratch, wr)) {
        out = crossing_status::out_of_memory;
    }
    more = out == crossing_status::ok && wr.moved;
    release_wave_result(chain.allocator, wr);
    return out;
}

// The waves, at most k_max_waves. The pieces of the last wave are left in chain.current on ok.
crossing_status run_waves(wave_chain &chain, const pod_buffer<polygon_edge> &edges) noexcept {
    if (!make_initial(chain.allocator, edges, chain.current)) {
        return crossing_status::out_of_memory;
    }
    std::sort(chain.current.data, chain.current.data + chain.current.size, piece_before);
    for (std::size_t w = 0; w < k_max_waves; ++w) {
        bool more = false;
        const crossing_status st = run_wave(chain, more);
        if (st != crossing_status::ok || !more) {
            return st;
        }
    }
    chain.report.wave_limit_hit = true;
    return crossing_status::too_many_crossings;
}

} // namespace

crossing_status split_polygon_edges(const batch_allocator &allocator,
                                    const pod_buffer<polygon_edge> &edges,
                                    pod_buffer<polygon_piece> &swept_pieces,
                                    crossing_report &report) noexcept {
    report = crossing_report{};
    wave_chain chain{allocator, report};
    crossing_status st = run_waves(chain, edges);
    if (st == crossing_status::ok) {
        st = copy_out(allocator, chain.current, swept_pieces);
    }
    release_buffer(allocator, chain.current);
    release_buffer(allocator, chain.scratch);
    return st;
}

} // namespace glintfx::draw2d
