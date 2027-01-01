// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// png_alloc_counter.cpp - the replacement of the global operator new and delete behind
// png_alloc_counter.hpp. Linked into png_decode_owned_test, png_load_file_test,
// stdin_bytes_alloc_probe and diag_no_alloc_test only: each is its own executable
// (cmake/GlintfxTest.cmake), so the replacement never reaches another test. Every form the
// standard library can call is replaced, the throwing and the nothrow ones, the scalar and the
// array ones, so that the counts are the whole process's and not one form's. The counters are
// std::atomic for the reason err_no_alloc_test.cpp gives (a plain counter can be reordered around
// the request by the optimiser, and a false zero would look like a true one).

#include <atomic>
#include <cstddef>
#include <cstdlib>
#include <new>

#include "harness/png_alloc_counter.hpp"

namespace glintfx::test::png_alloc {
namespace {

std::atomic<bool> g_recording{false};
std::atomic<std::size_t> g_array_requests{0};
std::atomic<std::size_t> g_fail_nth{0};
std::atomic<std::size_t> g_fail_size{0};
std::atomic<std::size_t> g_fail_scalar_size{0};
std::atomic<bool> g_scalar_size_failed{false};
std::atomic<bool> g_size_failed{false};
std::atomic<std::size_t> g_array_deletes{0};
std::atomic<std::size_t> g_scalar_deletes{0};
std::atomic<std::size_t> g_logged{0};
std::size_t g_log_sizes[k_max_logged]{};
bool g_log_arrays[k_max_logged]{};

// Logs the request first, then decides: a request that is refused is still a request (P-62 counts
// it).
bool note(std::size_t size, bool array) {
    if (!g_recording.load()) {
        return false;
    }
    const std::size_t slot = g_logged.fetch_add(1);
    if (slot < k_max_logged) {
        g_log_sizes[slot] = size;
        g_log_arrays[slot] = array;
    }
    if (!array) {
        return g_fail_scalar_size.load() == size && !g_scalar_size_failed.exchange(true);
    }
    const std::size_t ordinal = g_array_requests.fetch_add(1) + 1;
    return g_fail_nth.load() == ordinal ||
           (g_fail_size.load() != 0 && g_fail_size.load() == size && !g_size_failed.exchange(true));
}

void *allocate(std::size_t size, bool array) {
    if (note(size, array)) {
        throw std::bad_alloc();
    }
    void *p = std::malloc(size == 0 ? 1 : size);
    if (p == nullptr) {
        throw std::bad_alloc();
    }
    return p;
}

void *allocate_nothrow(std::size_t size, bool array) noexcept {
    try {
        return allocate(size, array);
    } catch (...) {
        return nullptr;
    }
}

void release(void *p, bool array) noexcept {
    if (array) {
        g_array_deletes.fetch_add(1);
    } else {
        g_scalar_deletes.fetch_add(1);
    }
    std::free(p);
}

} // namespace

void start(std::size_t fail_nth_array) noexcept {
    g_recording = false;
    g_array_requests = 0;
    g_fail_nth = fail_nth_array;
    g_fail_size = 0;
    g_size_failed = false;
    g_fail_scalar_size = 0;
    g_scalar_size_failed = false;
    g_array_deletes = 0;
    g_scalar_deletes = 0;
    g_logged = 0;
    g_recording = true;
}

void start_failing_size(std::size_t size) noexcept {
    start(0);
    g_fail_size = size;
}

void start_failing_scalar_size(std::size_t size) noexcept {
    start(0);
    g_fail_scalar_size = size;
}

void stop() noexcept {
    g_recording = false;
    g_fail_nth = 0;
}

request_log requests() noexcept {
    request_log out{};
    const std::size_t total = g_logged.load();
    const std::size_t n = total < k_max_logged ? total : k_max_logged;
    for (std::size_t i = 0; i < n; ++i) {
        out.sizes[i] = g_log_sizes[i];
        out.arrays[i] = g_log_arrays[i];
    }
    out.count = total;
    return out;
}

std::size_t array_count(const request_log &log) noexcept {
    std::size_t n = 0;
    const std::size_t total = log.count < k_max_logged ? log.count : k_max_logged;
    for (std::size_t i = 0; i < total; ++i) {
        n += log.arrays[i] ? 1 : 0;
    }
    return n;
}

std::size_t array_size(const request_log &log, std::size_t k) noexcept {
    const std::size_t total = log.count < k_max_logged ? log.count : k_max_logged;
    std::size_t seen = 0;
    for (std::size_t i = 0; i < total; ++i) {
        if (log.arrays[i] && seen++ == k) {
            return log.sizes[i];
        }
    }
    return 0;
}

std::size_t array_deletes() noexcept { return g_array_deletes.load(); }
std::size_t scalar_deletes() noexcept { return g_scalar_deletes.load(); }

} // namespace glintfx::test::png_alloc

// The replacements, in the global namespace as the standard requires.
void *operator new(std::size_t size) { return glintfx::test::png_alloc::allocate(size, false); }
void *operator new[](std::size_t size) { return glintfx::test::png_alloc::allocate(size, true); }
void *operator new(std::size_t size, const std::nothrow_t &) noexcept {
    return glintfx::test::png_alloc::allocate_nothrow(size, false);
}
void *operator new[](std::size_t size, const std::nothrow_t &) noexcept {
    return glintfx::test::png_alloc::allocate_nothrow(size, true);
}
void operator delete(void *p) noexcept { glintfx::test::png_alloc::release(p, false); }
void operator delete[](void *p) noexcept { glintfx::test::png_alloc::release(p, true); }
void operator delete(void *p, std::size_t) noexcept { glintfx::test::png_alloc::release(p, false); }
void operator delete[](void *p, std::size_t) noexcept {
    glintfx::test::png_alloc::release(p, true);
}
void operator delete(void *p, const std::nothrow_t &) noexcept {
    glintfx::test::png_alloc::release(p, false);
}
void operator delete[](void *p, const std::nothrow_t &) noexcept {
    glintfx::test::png_alloc::release(p, true);
}
