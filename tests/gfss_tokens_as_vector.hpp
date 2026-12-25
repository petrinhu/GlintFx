// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <string_view>
#include <vector>

#include <glintfx/gfss/tokenizer.hpp>

// gfss_tokens_as_vector.hpp - test helper (GODS_LAWS.md GL-17: tests are
// organized by the criterion of who writes them; this one only copies).
//
// gltfx_gfss_tokenize() returns a move-only gltfx_gfss_token_list. Many tests
// feed the tokens to a helper that takes a std::vector, or keep them in a
// local for several checks. This helper copies the tokens into a vector the
// test owns, so the expression `gltfx_gfss_tokenize(s).value()` becomes
// `gfss_tokens_as_vector(s)` and never leaves a reference to a temporary
// (the dangling form: `const auto &x = gltfx_gfss_tokenize(s).value();`).
//
// The copy is made by the test, outside the code under measurement, so it does
// not change any allocation count an OOM test takes around the tokenizer.
// A refusal yields an empty vector; a test that expects tokens then fails on
// its size, so a refusal is never silently accepted.
namespace glintfx::style::test_support {

[[nodiscard]] inline std::vector<gltfx_gfss_token> gfss_tokens_as_vector(std::string_view source) {
    const auto listed = gltfx_gfss_tokenize(source);
    if (!listed.has_value()) {
        return {};
    }
    const gltfx_gfss_token_list &tokens = listed.value();
    std::vector<gltfx_gfss_token> copied;
    copied.reserve(tokens.size());
    for (const gltfx_gfss_token &token : tokens) {
        copied.push_back(token);
    }
    return copied;
}

} // namespace glintfx::style::test_support
