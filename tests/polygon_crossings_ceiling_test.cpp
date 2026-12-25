// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdint>
#include <print>
#include <string_view>
#include <vector>

#include <glintfx/core/vec2.hpp>

#include "draw2d/polygon_crossings.hpp"
#include "draw2d/polygon_piece.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// polygon_crossings_ceiling_test.cpp - R2D-FILL-POLYGON, P4 (Emenda 28). One scene only: a family
// of about 2^18 crossings, refused by the internal ceiling. The scene left polygon_crossings_test,
// where it was the same scene twice; this executable is its only home. Enumeration printed as
// "casos=N" (GL-40); the count is exact.
//
// TIMEOUT: rule 4 of the repository, three times the worst measured time under AddressSanitizer
// (14 s alone, run of 07/12/2026), rounded up to 30 s steps: 60 s.

using glintfx::gltfx_vec2_world;
using glintfx::draw2d::crossing_report;
using glintfx::draw2d::crossing_status;
using glintfx::draw2d::default_batch_allocator;
using glintfx::draw2d::k_polygon_internal_crossing_ceiling;
using glintfx::draw2d::pod_buffer;
using glintfx::draw2d::polygon_edge;
using glintfx::draw2d::polygon_piece;
using glintfx::draw2d::split_polygon_edges;

namespace {

int g_cases = 0;

void count_case(bool ok, std::string_view name) {
    ++g_cases;
    if (!ok) {
        std::println("polygon_crossings_ceiling_test: FALHOU {}", name);
    }
    GLINTFX_CHECK(ok);
}

// A buffer that gives its block back on every exit path (the same rule as 9e008c9a).
template <typename T> struct owned_buffer : pod_buffer<T> {
    owned_buffer() = default;
    owned_buffer(const owned_buffer &) = delete;
    owned_buffer &operator=(const owned_buffer &) = delete;
    owned_buffer &operator=(owned_buffer &&) = delete;
    owned_buffer(owned_buffer &&other) noexcept {
        this->data = other.data;
        this->size = other.size;
        this->capacity = other.capacity;
        other.data = nullptr;
        other.size = 0;
        other.capacity = 0;
    }
    ~owned_buffer() { default_batch_allocator().release(this->data); }
};
using owned_edges = owned_buffer<polygon_edge>;
using owned_pieces = owned_buffer<polygon_piece>;

struct ipt {
    std::int64_t x;
    std::int64_t y;
};

polygon_edge edge(ipt a, ipt b) {
    return polygon_edge{gltfx_vec2_world{static_cast<double>(a.x), static_cast<double>(a.y)},
                        gltfx_vec2_world{static_cast<double>(b.x), static_cast<double>(b.y)}};
}

owned_edges make_edges(const std::vector<polygon_edge> &list) {
    owned_edges out;
    for (const polygon_edge &e : list) {
        const bool room = glintfx::draw2d::ensure_room(default_batch_allocator(), out, 1);
        GLINTFX_CHECK(room);
        out.data[out.size] = e;
        ++out.size;
    }
    return out;
}

crossing_status run(const std::vector<polygon_edge> &list, pod_buffer<polygon_piece> &pieces,
                    crossing_report &report) {
    const owned_edges edges = make_edges(list);
    return split_polygon_edges(default_batch_allocator(), edges, pieces, report);
}

// A family of about 2^18 crossings is refused, and the comparisons stay bounded by the work of the
// refused call (the internal ceiling stops the sweep). The whole 512 by 512 grid, moved from
// polygon_crossings_test.
void beyond_the_ceiling_is_refused() {
    std::vector<polygon_edge> list;
    for (std::int64_t i = 0; i < 512; ++i) {
        list.push_back(edge(ipt{0, i + 1}, ipt{513, i + 1}));
        list.push_back(edge(ipt{i + 1, 0}, ipt{i + 1, 513}));
    }
    owned_pieces pieces;
    crossing_report report;
    const crossing_status st = run(list, pieces, report);
    count_case(st == crossing_status::too_many_crossings, "acima do teto: recusado");
    count_case(report.created_points > k_polygon_internal_crossing_ceiling,
               "acima do teto: passou o teto");
}

} // namespace

GLINTFX_TEST(polygon_crossings_ceiling) {
    beyond_the_ceiling_is_refused();
    std::println("polygon_crossings_ceiling_test: casos={}", g_cases);
    GLINTFX_CHECK(g_cases > 0);
}
