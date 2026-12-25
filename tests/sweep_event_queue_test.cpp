// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// sweep_event_queue_test.cpp - R2D-FILL-POLYGON, P4 (D-WP1-0284, Emenda 2, E4). The heap, alone:
// 2^16 pushes with repeated keys, then 2^16 pops. The pops must come out in non-decreasing order
// and must be exactly the pushed events (a checksum over the multiset). The comparison count is
// printed; zero comparisons or zero pops reprove (GL-40).
//
// RED, SEEN: the stub in src/draw2d/sweep_event_queue.cpp pushes nothing and pops nothing; log in
// .trabalho/logs-p4/step2-red.log.

#include <cstddef>
#include <cstdint>
#include <print>
#include <string_view>

#include "draw2d/pod_buffer.hpp"
#include "draw2d/sweep_event_queue.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

namespace {

using glintfx::draw2d::sweep_event;
using glintfx::draw2d::sweep_event_kind;
using glintfx::draw2d::sweep_event_queue;

int g_cases = 0;

void count_case(bool ok, std::string_view name) {
    ++g_cases;
    if (!ok) {
        std::println("sweep_event_queue_test: FALHOU {}", name);
    }
    GLINTFX_CHECK(ok);
}

// Key order of the test: a, then kind, then b. Integers only: the heap needs no geometry.
bool by_key(const void *, const sweep_event &x, const sweep_event &y) noexcept {
    if (x.a != y.a) {
        return x.a < y.a;
    }
    if (x.kind != y.kind) {
        return static_cast<std::uint8_t>(x.kind) < static_cast<std::uint8_t>(y.kind);
    }
    return x.b < y.b;
}

std::uint64_t mix(const sweep_event &e) noexcept {
    return static_cast<std::uint64_t>(e.a) * 1000003U + static_cast<std::uint64_t>(e.kind) * 131U +
           e.b;
}

void pushed_then_popped_come_out_sorted_and_complete() {
    constexpr std::size_t count = 65536;
    const glintfx::draw2d::batch_allocator allocator = glintfx::draw2d::default_batch_allocator();
    sweep_event_queue queue{};
    queue.less = by_key;

    std::uint32_t state = 9001U;
    const auto next = [&state](std::uint32_t modulus) -> std::uint32_t {
        state = state * 1664525U + 1013904223U;
        return (state >> 8U) % modulus;
    };

    std::uint64_t pushed_sum = 0;
    std::size_t pushed = 0;
    for (std::size_t i = 0; i < count; ++i) {
        // Repeated keys on purpose: 256 values of a, 3 kinds, 8 values of b.
        const sweep_event e{static_cast<sweep_event_kind>(next(3U)), next(256U), next(8U)};
        const bool ok = glintfx::draw2d::push_event(allocator, queue, e);
        if (!ok) {
            break;
        }
        pushed_sum += mix(e);
        ++pushed;
    }

    std::uint64_t popped_sum = 0;
    std::size_t popped = 0;
    std::size_t out_of_order = 0;
    sweep_event previous{sweep_event_kind::finish, 0U, 0U};
    sweep_event current{};
    while (glintfx::draw2d::pop_event(queue, current)) {
        if (popped > 0 && by_key(nullptr, current, previous)) {
            ++out_of_order;
        }
        popped_sum += mix(current);
        previous = current;
        ++popped;
    }

    const std::uint64_t comparisons = queue.comparisons;
    std::println("sweep_event_queue_test: empilhados={} desempilhados={} fora_de_ordem={} "
                 "comparacoes={}",
                 pushed, popped, out_of_order, comparisons);
    glintfx::draw2d::release_event_queue(allocator, queue);
    count_case(pushed == count, "heap: 2^16 empilhamentos aceitos");
    count_case(popped == count, "heap: os 2^16 eventos saem todos");
    count_case(out_of_order == 0, "heap: saida nao decrescente");
    count_case(popped_sum == pushed_sum,
               "heap: saida e exatamente a entrada (soma de conferencia)");
    count_case(comparisons > 0, "heap: contador de comparacoes nao zero");
}

} // namespace

GLINTFX_TEST(sweep_event_queue_test_main) {
    pushed_then_popped_come_out_sorted_and_complete();
    std::println("sweep_event_queue_test: casos={}", g_cases);
    GLINTFX_CHECK(g_cases > 0);
}
