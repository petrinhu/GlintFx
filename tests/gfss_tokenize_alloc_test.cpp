// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdlib>
#include <new>
#include <print>
#include <string_view>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/gfss/tokenizer.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// gfss_tokenize_alloc_test.cpp - GFSS-TOKENIZE-TETO follow-up (TODO.md, ESCOPO
// Decisao 13, GODS_LAWS.md GL-20/GL-22/GL-40): the ceilings must bound the
// MEMORY of gltfx_gfss_tokenize(), not only the number of tokens. These cases
// count every operator new / operator new[] request made around one call, so a
// regression to a growing std::vector (several requests for one text) is seen
// as a number, never as a timing or a crash.
//
// Every expected count below is a literal derived by hand from the design
// (one exact allocation for a successful text; K requests for a refusal, where
// K is the measured cost of building the refusal error itself). Nothing is read
// back from the implementation.

namespace {

std::size_t g_new_requests = 0;
std::size_t g_new_bytes = 0;
std::size_t g_array_delete_calls = 0;
bool g_force_next_failure = false;

#if defined(__SANITIZE_ADDRESS__)
// ASan's own operator new/delete win over any user override linked in the same
// binary, so the counting cannot be trusted here. Declared, not assumed.
constexpr bool k_counting_not_applicable = true;
#else
constexpr bool k_counting_not_applicable = false;
#endif

void reset_counters() noexcept {
    g_new_requests = 0;
    g_new_bytes = 0;
    g_array_delete_calls = 0;
}

void count_request(std::size_t size) noexcept {
    ++g_new_requests;
    g_new_bytes += size;
}

[[nodiscard]] bool take_forced_failure() noexcept {
    if (!g_force_next_failure) {
        return false;
    }
    g_force_next_failure = false;
    return true;
}

void *allocate_or_throw(std::size_t size) {
    count_request(size);
    if (take_forced_failure()) {
        throw std::bad_alloc{};
    }
    if (void *p = std::malloc(size == 0 ? 1 : size); p != nullptr) {
        return p;
    }
    throw std::bad_alloc{};
}

void *allocate_or_null(std::size_t size) noexcept {
    count_request(size);
    if (take_forced_failure()) {
        return nullptr;
    }
    return std::malloc(size == 0 ? 1 : size);
}

} // namespace

void *operator new(std::size_t size) { return allocate_or_throw(size); }
void *operator new[](std::size_t size) { return allocate_or_throw(size); }
void *operator new(std::size_t size, const std::nothrow_t & /*tag*/) noexcept {
    return allocate_or_null(size);
}
void *operator new[](std::size_t size, const std::nothrow_t & /*tag*/) noexcept {
    return allocate_or_null(size);
}

void operator delete(void *p) noexcept { std::free(p); }
void operator delete(void *p, std::size_t /*size*/) noexcept { std::free(p); }
void operator delete(void *p, const std::nothrow_t & /*tag*/) noexcept { std::free(p); }
void operator delete[](void *p) noexcept {
    ++g_array_delete_calls;
    std::free(p);
}
void operator delete[](void *p, std::size_t /*size*/) noexcept {
    ++g_array_delete_calls;
    std::free(p);
}
void operator delete[](void *p, const std::nothrow_t & /*tag*/) noexcept {
    ++g_array_delete_calls;
    std::free(p);
}

namespace {

using glintfx::gltfx_err_code;
using glintfx::style::gltfx_gfss_tokenize;
using glintfx::style::gltfx_gfss_tokenize_options;

// K: the requests that building the refusal error costs, measured on this
// build. The refusal path of gltfx_gfss_tokenize() must cost exactly this much
// and nothing more (Regra K). Also the control that the counter is alive: a
// counter that never moves would measure K = 0 and pass trivially, so the
// tests below also assert the successful path moves it.
std::size_t measure_refusal_cost(std::string_view rejected) {
    reset_counters();
    glintfx::gltfx_err failure(gltfx_err_code::limit_exceeded);
    failure.with_rejected_value(rejected);
    const std::size_t requests = g_new_requests;
    (void)failure;
    return requests;
}

} // namespace

// a) "a b c" is 6 tokens (a, ws, b, ws, c, EOF). One exact allocation of
// 6 * sizeof(gltfx_gfss_token) bytes, written from the grammar, never read
// back from the list.
GLINTFX_TEST(gfss_tokenize_three_idents_allocates_exactly_one_block) {
    if (k_counting_not_applicable) {
        std::println("skipped: ASan owns operator new");
        return;
    }
    const std::string_view text = "a b c";
    reset_counters();
    const auto tokenized = gltfx_gfss_tokenize(text);
    const std::size_t requests = g_new_requests;
    const std::size_t bytes = g_new_bytes;
    GLINTFX_CHECK(tokenized.has_value());
    GLINTFX_CHECK_EQ(requests, std::size_t{1});
    GLINTFX_CHECK_EQ(bytes, 6 * sizeof(glintfx::style::gltfx_gfss_token));
}

// b) "a a a" is 6 tokens; max_tokens = 5 must refuse it at exactly the cost K
// of the refusal error, with no token storage requested before the refusal.
GLINTFX_TEST(gfss_tokenize_max_tokens_refusal_costs_exactly_k) {
    if (k_counting_not_applicable) {
        std::println("skipped: ASan owns operator new");
        return;
    }
    gltfx_gfss_tokenize_options options;
    options.max_tokens = 5;
    const std::size_t k = measure_refusal_cost("max_tokens");
    const std::string_view text = "a a a";
    reset_counters();
    const auto tokenized = gltfx_gfss_tokenize(text, options);
    const std::size_t requests = g_new_requests;
    GLINTFX_CHECK(!tokenized.has_value());
    GLINTFX_CHECK_EQ(requests, k);
}

// c) max_bytes refusal, text one byte over the ceiling: exactly K. Already
// green with the vector: it is a guard, not a red case.
GLINTFX_TEST(gfss_tokenize_max_bytes_refusal_costs_exactly_k) {
    if (k_counting_not_applicable) {
        std::println("skipped: ASan owns operator new");
        return;
    }
    gltfx_gfss_tokenize_options options;
    options.max_bytes = 3;
    const std::size_t k = measure_refusal_cost("max_bytes");
    const std::string_view text = "abcd";
    reset_counters();
    const auto tokenized = gltfx_gfss_tokenize(text, options);
    const std::size_t requests = g_new_requests;
    GLINTFX_CHECK(!tokenized.has_value());
    GLINTFX_CHECK_EQ(requests, k);
}

// d) the first allocation of the call is forced to fail: the result is
// out_of_memory and the process survives (no bad_alloc escapes).
GLINTFX_TEST(gfss_tokenize_first_allocation_failure_is_out_of_memory) {
    if (k_counting_not_applicable) {
        std::println("skipped: ASan owns operator new");
        return;
    }
    const std::string_view text = "a b c";
    g_force_next_failure = true;
    const auto tokenized = gltfx_gfss_tokenize(text);
    g_force_next_failure = false;
    GLINTFX_CHECK(!tokenized.has_value());
    if (!tokenized.has_value()) {
        GLINTFX_CHECK(tokenized.err().code() == gltfx_err_code::out_of_memory);
    }
}

// e) a moved-from list is empty: no size, no begin/end, no tokens. Written with
// the type (green only, not a red case): the defaulted move would have kept N.
GLINTFX_TEST(gfss_token_list_move_leaves_the_source_empty) {
    if (k_counting_not_applicable) {
        std::println("skipped: ASan owns operator new");
        return;
    }
    const std::string_view text = "a b c";
    auto tokenized = gltfx_gfss_tokenize(text);
    GLINTFX_CHECK(tokenized.has_value());
    if (!tokenized.has_value()) {
        return;
    }
    const auto moved = std::move(tokenized.value());
    GLINTFX_CHECK_EQ(moved.size(), std::size_t{6});
    GLINTFX_CHECK_EQ(tokenized.value().size(), std::size_t{0});
    GLINTFX_CHECK(tokenized.value().begin() == tokenized.value().end());
    GLINTFX_CHECK(tokenized.value().tokens().empty());
}

// f) move-assigning over a full list frees exactly one block: the array delete
// counter rises by one, and the target then holds the source's tokens.
GLINTFX_TEST(gfss_token_list_move_assign_over_full_list_frees_one_block) {
    if (k_counting_not_applicable) {
        std::println("skipped: ASan owns operator new");
        return;
    }
    auto target = gltfx_gfss_tokenize("a b c");
    auto source = gltfx_gfss_tokenize("x");
    GLINTFX_CHECK(target.has_value() && source.has_value());
    if (!target.has_value() || !source.has_value()) {
        return;
    }
    reset_counters();
    target.value() = std::move(source.value());
    GLINTFX_CHECK_EQ(g_array_delete_calls, std::size_t{1});
    GLINTFX_CHECK_EQ(target.value().size(), std::size_t{2});
    GLINTFX_CHECK_EQ(source.value().size(), std::size_t{0});
}
