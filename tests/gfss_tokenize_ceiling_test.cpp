// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cstddef>
#include <print>
#include <string>
#include <string_view>
#include <vector>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/gfss/tokenizer.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// gfss_tokenize_ceiling_test.cpp - GFSS-TOKENIZE-TETO (TODO.md, GODS_LAWS.md
// GL-20/GL-22/GL-40): gltfx_gfss_tokenize() refuses a text above its byte
// ceiling or above its token ceiling as limit_exceeded, never truncates it,
// and lets a text exactly at a ceiling through. The byte ceiling default is
// 16 MiB (leader's approval, 23/12/2026). Every expected count below is a
// literal written by hand, never read back from the implementation.

namespace {

using glintfx::gltfx_err_code;
using glintfx::style::gltfx_gfss_tokenize;
using glintfx::style::gltfx_gfss_tokenize_options;

constexpr std::size_t k_sixteen_mib = static_cast<std::size_t>(16) * 1024 * 1024;

} // namespace

// Default byte ceiling, boundary: exactly 16 MiB of one whitespace run is
// one token plus the trailing <EOF-token>, so it passes without tripping any
// token ceiling.
GLINTFX_TEST(gltfx_gfss_tokenize_default_byte_ceiling_passes_at_the_limit) {
    const std::string at_limit(k_sixteen_mib, ' ');
    const auto result = gltfx_gfss_tokenize(at_limit);
    GLINTFX_CHECK(result.has_value());
    if (result.has_value()) {
        GLINTFX_CHECK_EQ(result.value().size(), static_cast<std::size_t>(2));
    }
    std::println("tokenize_at_byte_ceiling_tokens={}",
                 result.has_value() ? result.value().size() : 0);
}

// One byte over 16 MiB is refused as limit_exceeded, naming the byte ceiling.
GLINTFX_TEST(gltfx_gfss_tokenize_default_byte_ceiling_refuses_one_byte_over) {
    const std::string over(k_sixteen_mib + 1, ' ');
    const auto result = gltfx_gfss_tokenize(over);
    GLINTFX_CHECK(!result.has_value());
    if (!result.has_value()) {
        GLINTFX_CHECK(result.err().code() == gltfx_err_code::limit_exceeded);
        GLINTFX_CHECK(result.err().rejected_value() == "max_bytes");
    }
}

// Explicit byte ceiling set by the caller: "abc" fits in 3 bytes, "abcd" does not.
GLINTFX_TEST(gltfx_gfss_tokenize_explicit_byte_ceiling_is_exact) {
    gltfx_gfss_tokenize_options options;
    options.max_bytes = 3;
    GLINTFX_CHECK(gltfx_gfss_tokenize("abc", options).has_value());
    const auto refused = gltfx_gfss_tokenize("abcd", options);
    GLINTFX_CHECK(!refused.has_value());
    if (!refused.has_value()) {
        GLINTFX_CHECK(refused.err().code() == gltfx_err_code::limit_exceeded);
        GLINTFX_CHECK(refused.err().rejected_value() == "max_bytes");
    }
}

// Token ceiling, boundary: "a a a" is five tokens (three idents, two spaces)
// plus the trailing <EOF-token>, six in all. Six passes, five is refused.
GLINTFX_TEST(gltfx_gfss_tokenize_token_ceiling_is_exact_and_counts_eof) {
    gltfx_gfss_tokenize_options at_limit;
    at_limit.max_tokens = 6;
    const auto passed = gltfx_gfss_tokenize("a a a", at_limit);
    GLINTFX_CHECK(passed.has_value());
    if (passed.has_value()) {
        GLINTFX_CHECK_EQ(passed.value().size(), static_cast<std::size_t>(6));
    }

    gltfx_gfss_tokenize_options one_under;
    one_under.max_tokens = 5;
    const auto refused = gltfx_gfss_tokenize("a a a", one_under);
    GLINTFX_CHECK(!refused.has_value());
    if (!refused.has_value()) {
        GLINTFX_CHECK(refused.err().code() == gltfx_err_code::limit_exceeded);
        GLINTFX_CHECK(refused.err().rejected_value() == "max_tokens");
    }
}

// A refused text never yields a truncated token list: the result is an
// error, with no value to read at all.
GLINTFX_TEST(gltfx_gfss_tokenize_refusal_carries_no_partial_tokens) {
    gltfx_gfss_tokenize_options tight;
    tight.max_tokens = 2;
    const auto refused = gltfx_gfss_tokenize("a b c d e f", tight);
    GLINTFX_CHECK(!refused.has_value());
}

// Linear cost, measured as the number of tokens produced (one
// gltfx_gfss_next_token() step per token) when the text doubles. "a " repeated
// n times is 2n tokens plus the <EOF-token>. Doubling n must double the
// tokens before the EOF: 2n+1, 4n+1, 8n+1, so the step count ratio is 2.
GLINTFX_TEST(gltfx_gfss_tokenize_cost_is_linear_in_the_text) {
    constexpr std::size_t n = 20000;
    std::string base;
    base.reserve(std::size_t{8} * n);
    std::size_t counts[3] = {0, 0, 0};
    const std::size_t multipliers[3] = {1, 2, 4};
    std::size_t built = 0;
    for (std::size_t i = 0; i < 3; ++i) {
        while (built < multipliers[i] * n) {
            base += "a ";
            ++built;
        }
        const auto result = gltfx_gfss_tokenize(base);
        GLINTFX_CHECK(result.has_value());
        if (result.has_value()) {
            counts[i] = result.value().size();
        }
    }
    std::println("tokenize_cost_steps n={} 2n={} 4n={} ratio_2n={:.3f} ratio_4n={:.3f}", counts[0],
                 counts[1], counts[2],
                 static_cast<double>(counts[1] - 1) / static_cast<double>(counts[0] - 1),
                 static_cast<double>(counts[2] - 1) / static_cast<double>(counts[0] - 1));
    GLINTFX_CHECK(counts[0] > 1);
    GLINTFX_CHECK_EQ(counts[0], 2 * n + 1);
    GLINTFX_CHECK_EQ(counts[1], 4 * n + 1);
    GLINTFX_CHECK_EQ(counts[2], 8 * n + 1);
}

// Default token ceiling, the leader's decision of 23/12/2026: 256 MiB of
// gltfx_gfss_token. The bound is written from the decision, never read back
// from the constant: the ceiling is the largest whole number of tokens whose
// bytes fit in 256 MiB (floor division by sizeof).
GLINTFX_TEST(gltfx_gfss_tokenize_default_token_ceiling_is_256_mib_of_tokens) {
    constexpr std::size_t k_two_fifty_six_mib = static_cast<std::size_t>(256) * 1024 * 1024;
    constexpr std::size_t k_token_bytes = sizeof(glintfx::style::gltfx_gfss_token);
    constexpr std::size_t k_ceiling = glintfx::style::gltfx_gfss_default_max_tokens;
    GLINTFX_CHECK(k_ceiling * k_token_bytes <= k_two_fifty_six_mib);
    GLINTFX_CHECK(k_two_fifty_six_mib < (k_ceiling + 1) * k_token_bytes);
}
