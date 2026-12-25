// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <memory>
#include <print>
#include <string>
#include <string_view>
#include <vector>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/core/err_format.hpp>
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

// The step the seam calls once per token: forwards to the real
// gltfx_gfss_next_token() and counts the call in a counter the test owns.
struct counting_step {
    std::size_t *calls;
    bool operator()(glintfx::style::gltfx_gfss_cursor &cursor,
                    glintfx::style::gltfx_gfss_token &out_token) const noexcept {
        ++*calls;
        return glintfx::style::gltfx_gfss_next_token(cursor, out_token);
    }
};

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

// Linear cost, measured as the steps of gltfx_gfss_next_token() the two passes
// take, through the internal seam detail::count_tokens_up_to() and
// detail::fill_token_block() (the passes gltfx_gfss_tokenize() runs). "a "
// repeated m*n times is 2*m*n tokens plus the <EOF-token>. The counting pass
// takes one step per token (the EOF included: the loop stops on it), and the
// filling pass takes one step per token again, so the steps are 2 x tokens.
// Hand-written literals for n = 20000: tokens 2n+1, 4n+1, 8n+1; steps 4n+2,
// 8n+2, 16n+2. Doubling the text doubles the steps, so the cost is linear.
GLINTFX_TEST(gltfx_gfss_tokenize_cost_is_linear_in_the_text) {
    constexpr std::size_t n = 20000;
    constexpr std::size_t multipliers[3] = {1, 2, 4};
    constexpr std::size_t expected_tokens[3] = {2 * n + 1, 4 * n + 1, 8 * n + 1};
    constexpr std::size_t expected_steps[3] = {4 * n + 2, 8 * n + 2, 16 * n + 2};
    std::string base;
    base.reserve(std::size_t{8} * n);
    std::size_t built = 0;
    for (std::size_t i = 0; i < 3; ++i) {
        while (built < multipliers[i] * n) {
            base += "a ";
            ++built;
        }
        std::size_t count_steps = 0;
        const auto counted = glintfx::style::detail::count_tokens_up_to(
            base, glintfx::style::gltfx_gfss_default_max_tokens, counting_step{&count_steps});
        GLINTFX_CHECK(counted.has_value());
        if (!counted.has_value()) {
            continue;
        }
        const std::size_t tokens = *counted;
        std::size_t fill_steps = 0;
        const std::unique_ptr<glintfx::style::gltfx_gfss_token[]> block(
            new glintfx::style::gltfx_gfss_token[tokens]);
        glintfx::style::detail::fill_token_block(base, block.get(), tokens,
                                                 counting_step{&fill_steps});
        GLINTFX_CHECK_EQ(tokens, expected_tokens[i]);
        GLINTFX_CHECK_EQ(count_steps, tokens);
        GLINTFX_CHECK_EQ(fill_steps, tokens);
        GLINTFX_CHECK_EQ(count_steps + fill_steps, 2 * tokens);
        GLINTFX_CHECK_EQ(count_steps + fill_steps, expected_steps[i]);
        const auto public_result = gltfx_gfss_tokenize(base);
        GLINTFX_CHECK(public_result.has_value());
        if (public_result.has_value()) {
            GLINTFX_CHECK_EQ(public_result.value().size(), tokens);
        }
        std::println("tokenize_cost_steps text_pairs={} tokens={} count_steps={} fill_steps={} "
                     "total_steps={} steps_per_token={:.3f}",
                     built, tokens, count_steps, fill_steps, count_steps + fill_steps,
                     static_cast<double>(count_steps + fill_steps) / static_cast<double>(tokens));
    }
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

namespace {

// The value of one named field of the diagnostic as gltfx_err_fields() renders
// it; empty when the field is absent.
[[nodiscard]] std::string field_value(const glintfx::gltfx_err &err, std::string_view name) {
    for (const auto &field : glintfx::gltfx_err_fields(err)) {
        if (field.name == name) {
            return field.value;
        }
    }
    return {};
}

// A text of exactly `tokens` tokens, the <EOF-token> included. "a a a" is five
// tokens plus EOF, so an even count is idents joined by spaces (k idents give
// 2k), and an odd count is "a " pairs with a trailing space (k pairs give 2k
// plus EOF).
[[nodiscard]] std::string text_of_tokens(std::size_t tokens) {
    std::string text;
    if (tokens % 2 == 0) {
        const std::size_t idents = tokens / 2;
        for (std::size_t i = 0; i < idents; ++i) {
            if (i > 0) {
                text += ' ';
            }
            text += 'a';
        }
    } else {
        for (std::size_t i = 0; i < (tokens - 1) / 2; ++i) {
            text += "a ";
        }
    }
    return text;
}

} // namespace

// The DEFAULT token ceiling is the one that binds for dense input, and the
// existing tests only pin its arithmetic. This pins the boundary the public
// default path enforces: the counting pass (no storage) passes exactly the
// ceiling and refuses one token more, as limit_exceeded naming "max_tokens".
GLINTFX_TEST(gltfx_gfss_tokenize_default_token_ceiling_is_exact_on_the_default_path) {
    // The ceiling is written from the decision (256 MiB of tokens), never read from
    // gltfx_gfss_default_max_tokens: a changed constant must not move the bound.
    constexpr std::size_t k_ceiling =
        (static_cast<std::size_t>(256) * 1024 * 1024) / sizeof(glintfx::style::gltfx_gfss_token);
    const std::size_t ceiling = k_ceiling;
    const std::string at_ceiling = text_of_tokens(ceiling);
    const std::string over_ceiling = text_of_tokens(ceiling + 1);
    GLINTFX_CHECK(over_ceiling.size() <= glintfx::style::gltfx_gfss_default_max_bytes);
    const auto counted = glintfx::style::detail::count_tokens_up_to(at_ceiling, ceiling);
    GLINTFX_CHECK_EQ(counted.value_or(0), ceiling);
    GLINTFX_CHECK(!glintfx::style::detail::count_tokens_up_to(over_ceiling, ceiling).has_value());
    const auto refused = gltfx_gfss_tokenize(over_ceiling);
    GLINTFX_CHECK(!refused.has_value());
    if (!refused.has_value()) {
        GLINTFX_CHECK(refused.err().code() == gltfx_err_code::limit_exceeded);
        GLINTFX_CHECK(field_value(refused.err(), "rejected_value") == "max_tokens");
    }
}

// A text over BOTH ceilings is refused for the byte ceiling first: the byte
// check runs before any token is counted. "a a a a" is 7 bytes and 8 tokens,
// against a 6-byte and a 2-token ceiling; the diagnostic must name "max_bytes".
GLINTFX_TEST(gltfx_gfss_tokenize_text_over_both_ceilings_names_the_byte_ceiling) {
    gltfx_gfss_tokenize_options both;
    both.max_bytes = 6;
    both.max_tokens = 2;
    const auto refused = gltfx_gfss_tokenize("a a a a", both);
    GLINTFX_CHECK(!refused.has_value());
    if (!refused.has_value()) {
        GLINTFX_CHECK(field_value(refused.err(), "code") == "limit_exceeded");
        GLINTFX_CHECK(field_value(refused.err(), "rejected_value") == "max_bytes");
    }
}

// The rendered diagnostic names the token ceiling when only that one is passed,
// so a consumer reading gltfx_err_fields() sees which ceiling refused the text.
GLINTFX_TEST(gltfx_gfss_tokenize_rendered_diagnostic_names_the_token_ceiling) {
    gltfx_gfss_tokenize_options tight;
    tight.max_tokens = 2;
    const auto refused = gltfx_gfss_tokenize("a a a a", tight);
    GLINTFX_CHECK(!refused.has_value());
    if (!refused.has_value()) {
        GLINTFX_CHECK(field_value(refused.err(), "code") == "limit_exceeded");
        GLINTFX_CHECK(field_value(refused.err(), "rejected_value") == "max_tokens");
    }
}
