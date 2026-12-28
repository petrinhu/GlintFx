// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <new>
#include <print>
#include <span>
#include <vector>

#include "compression/inflate_begin.hpp"
#include "compression/inflate_machine.hpp"
#include "compression/inflate_state.hpp"

#include "harness/check.hpp"
#include "harness/hostile_fixture.hpp"
#include "harness/inflate_declared_divergences.hpp"
#include "harness/test_registry.hpp"

// inflate_no_alloc_test.cpp - IMG-INFLATE, commit 3, criterion (e) (TODO.md; GODS_LAWS.md GL-20 and
// GL-22). This translation unit replaces the global operator new, so each test case runs in its own
// executable (glintfx_add_test). Only the calls to inflate_run are inside the counted window: the
// state, the input and the output are allocated before it, as the caller owns them. Precedent:
// err_no_alloc_test.cpp.

namespace glintfx::test_support {
#include "fixtures/inflate/inflate_fixtures.inc"
} // namespace glintfx::test_support

namespace {

std::atomic<bool> g_armed{false};
std::atomic<std::size_t> g_allocations{0};

void *counted_allocate(std::size_t size) {
    if (g_armed.load(std::memory_order_relaxed)) {
        g_allocations.fetch_add(1, std::memory_order_relaxed);
    }
    void *pointer = std::malloc(size == 0 ? 1 : size);
    if (pointer == nullptr) {
        throw std::bad_alloc{};
    }
    return pointer;
}

} // namespace

void *operator new(std::size_t size) { return counted_allocate(size); }
void *operator new[](std::size_t size) { return counted_allocate(size); }
void operator delete(void *pointer) noexcept { std::free(pointer); }
void operator delete[](void *pointer) noexcept { std::free(pointer); }
void operator delete(void *pointer, std::size_t) noexcept { std::free(pointer); }
void operator delete[](void *pointer, std::size_t) noexcept { std::free(pointer); }

namespace {

using glintfx::compression::detail::inflate_begin;
using glintfx::compression::detail::inflate_result;
using glintfx::compression::detail::inflate_run;
using glintfx::compression::detail::inflate_state;
using glintfx::compression::detail::inflate_status;

// The input of the test: a byte span whose unread part is peek(); advance() moves it.
struct span_source {
    std::span<const std::byte> data;
    std::size_t taken = 0;

    [[nodiscard]] std::span<const std::byte> peek() const noexcept { return data.subspan(taken); }
    void advance(std::size_t count) noexcept { taken += count; }
};

// Runs `call` with the counter armed and returns how many allocations it made.
template <typename Call> std::size_t allocations_during(Call &&call) {
    g_allocations.store(0);
    g_armed.store(true);
    call();
    g_armed.store(false);
    return g_allocations.load();
}

} // namespace

// The counter is part of criterion (e): a zero from the decoding cases means something only if the
// counter sees an allocation made inside its window. One planted allocation must be counted; if the
// counter stopped counting, this case goes red.
// std::vector is not used to plant it: MSVC's _ITERATOR_DEBUG_LEVEL=2 (Debug) adds a container
// proxy allocation, so one vector would count as two. A bare operator new/delete pair makes exactly
// one.
GLINTFX_TEST(allocation_counter_sees_a_planted_allocation) {
    volatile std::size_t planted_size = 8;
    const std::size_t total = allocations_during([&] {
        const std::size_t size = planted_size;
        void *planted = ::operator new(size);
        ::operator delete(planted, size);
    });
    std::println("alocacoes_plantadas={}", total);
    GLINTFX_CHECK_EQ(total, std::size_t{1});
}

// Every kit fixture, decoded in one call, makes no allocation; so do the refused ones.
GLINTFX_TEST(inflate_run_on_every_kit_fixture_makes_no_allocation) {
    std::size_t total = 0;
    for (const auto &fixture : glintfx::test_support::k_inflate_fixtures) {
        auto state = std::make_unique<inflate_state>();
        inflate_begin(*state, fixture.zlib_wrapped, true);
        span_source source{std::as_bytes(fixture.stream)};
        std::vector<std::byte> out(65536);
        inflate_result result{inflate_status::need_input, 0};
        total += allocations_during([&] { result = inflate_run(*state, source, out); });
    }
    std::println("encontrados={} alocacoes={}",
                 std::size(glintfx::test_support::k_inflate_fixtures), total);
    GLINTFX_CHECK_EQ(total, std::size_t{0});
}

// Resumption in pieces: one byte of output per call, and one byte of input revealed per call. Each
// call is counted; none allocates.
GLINTFX_TEST(inflate_run_resumed_byte_by_byte_makes_no_allocation) {
    std::size_t total = 0;
    for (const auto &fixture : glintfx::test_support::k_inflate_fixtures) {
        if (fixture.zlib_wrapped || !glintfx::test_support::ours_accepts(fixture)) {
            continue;
        }
        auto state = std::make_unique<inflate_state>();
        inflate_begin(*state, false, true);
        const std::size_t size = fixture.stream.size();
        const std::span<const std::byte> whole = std::as_bytes(fixture.stream);
        std::vector<std::byte> out(1);
        span_source source{whole};
        inflate_status status = inflate_status::need_input;
        std::size_t visible = 0;
        while (status == inflate_status::need_input && visible < size) {
            ++visible;
            span_source window{whole.first(visible)};
            window.taken = source.taken;
            inflate_result result{inflate_status::need_input, 0};
            total += allocations_during([&] {
                do {
                    result = inflate_run(*state, window, out);
                } while (result.status == inflate_status::output_full);
            });
            source.taken = window.taken;
            status = result.status;
        }
        GLINTFX_CHECK(status == inflate_status::done);
    }
    std::println("alocacoes_em_retomada={}", total);
    GLINTFX_CHECK_EQ(total, std::size_t{0});
}
