// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <optional>
#include <string_view>
#include <utility>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/export.hpp>
#include <glintfx/gfss/token.hpp>
#include <glintfx/gfss/token_list.hpp>

// gfss/tokenizer.hpp - GFSS-TOKEN (GODS_LAWS.md GL-19/GL-20/
// GL-22/GL-28): scans a gfss style sheet's raw text into the closed
// vocabulary token.hpp declares - the CSS Syntax Module Level 3
// tokenization grammar (see token.hpp's own header comment for the
// source and the per-production algorithms this module implements,
// cited section by section in tokenizer.cpp).
//
// WHY gltfx_gfss_next_token() NEVER RETURNS gltfx_rslt<T> (design decision
// made HERE, GODS_LAWS.md GL-27, marked INFERENCE - R1 of
// docs/api-conventions.md still governs every OTHER fallible signature):
// the CSS grammar this module implements is, BY THE SPEC'S OWN DESIGN
// (token.hpp's header comment, section 2.2), INCAPABLE of the failure
// gltfx_err/gltfx_rslt<T> report - a malformed string or url produces a
// RECOVERY token (bad_string/bad_url) carrying a gltfx_gfss_diagnostic,
// never a library-level error. gltfx_gfss_next_token() is as "cannot fail"
// as glintfx::gltfx_rgba_from_srgb8() (core/color.hpp): no allocation
// happens inside it (every field of gltfx_gfss_token is a std::string_view
// or a scalar - see token.hpp's own comment).
//
// WHY gltfx_gfss_tokenize() DOES, AND WHAT IT RETURNS (GFSS-TOKENIZE-TETO,
// leader's approval of the ceilings, 23/12/2026): it stores every
// token in ONE block of exactly the number the text needs, owned by a
// gltfx_gfss_token_list (token_list.hpp). That block is what the ceilings
// bound. A text is therefore never allocated beyond its own token count, and
// no growing container can overshoot it. The two ceilings are declared by the
// caller in gltfx_gfss_tokenize_options, both with a generous default:
// gltfx_gfss_default_max_bytes (16 MiB of text) and
// gltfx_gfss_default_max_tokens (the number of tokens that fits in 256 MiB
// of gltfx_gfss_token, computed from sizeof on this build; a 16 MiB text of
// one bracket per byte would otherwise need about 1 GiB of block).
// A text above a ceiling is REFUSED as gltfx_err_code::limit_exceeded,
// rejected_value() "max_bytes" or "max_tokens" (docs/api-conventions.md R4),
// and is never truncated: the caller gets no partial token list. The
// byte ceiling is checked before any token is produced, and the token
// ceiling is checked by a COUNTING pass that stores nothing, so a refused
// text costs no token storage. The token ceiling counts the trailing
// <EOF-token>. Exceeding the ceilings is a limit, not a malformed input, so
// it is limit_exceeded and not parse_failure (GL-22: the refusal goes out as
// a value, never as an exception).
//
// THE COST OF TWO PASSES (measured, not argued): the text is scanned twice,
// once to count and once to fill (Proved by:
// `gltfx_gfss_tokenize_cost_is_linear_in_the_text`). Each pass takes one
// gltfx_gfss_next_token() step per token, the <EOF-token> included, so the
// total is 2 x tokens steps.
// The cost stays linear in the text: the test
// gltfx_gfss_tokenize_cost_is_linear_in_the_text counts those steps through
// the seam (detail::count_tokens_up_to / detail::fill_token_block) and
// checks the exact numbers at n, 2n and 4n.
//
// TWO-LAYER API, THE SAME "R5(b)" TECHNIQUE err_format.hpp ALREADY
// ESTABLISHED for gltfx_err_fields() (docs/api-conventions.md R5):
// gltfx_gfss_next_token() is the EXPORTED, ABI-crossing primitive - it
// takes/returns everything BY REFERENCE or as a plain, non-owning
// value, so nothing it touches is a container allocated on one side
// of the .so/.dll boundary and freed on the other. gltfx_gfss_tokenize()
// below is the convenience wrapper. It is ENTIRELY inline and noexcept, so
// the block's allocation and release happen on the CALLER's compiled side,
// both ends, never crossing the boundary. Its allocation is nothrow, and a
// refusal or a failed allocation goes out as a gltfx_rslt value, so no
// exception leaves the function (GODS_LAWS.md GL-22).
//
// LIMIT THAT STAYS (declared, not hidden): a refusal carries context
// (with_rejected_value), and that context may allocate. On the Windows Debug
// STL this can still end the process, the same declared limit that
// png_decode_owned.hpp:41-46 already records for its own refusals (ESCOPO
// decisions 13 and 15). The move to a gltfx_gfss_token_list does not change it.
//
// INTERNAL DEFECT SIGNAL, READ THIS BEFORE BLAMING YOUR OWN gfss FILE
// (GODS_LAWS.md GL-40, fix for the CRITICO that reproved commit
// 95c0f20 - the internal token-progress recovery atom has the full rationale): if
// gltfx_gfss_next_token() ever returns an <EOF-token>
// carrying diagnostic.expected == "internal_tokenizer_defect" BEFORE
// your own source is exhausted, YOUR FILE IS NOT AT FAULT. This
// library detected that it had broken its own internal contract (a
// token production that consumed zero code points) and stopped rather
// than risk handing you more tokens it could no longer trust - the
// SAME recovery-token convention token.hpp's own header comment
// documents for <bad-string-token>/<bad-url-token> covers a MALFORMED
// INPUT of yours; this one covers a DEFECT IN GLINTFX ITSELF. Every
// subsequent call on the same cursor keeps returning <EOF-token>/
// false - this is a hard stop, not a resumable parse error: do not
// retry, do not treat it as a syntax error in your own gfss source,
// report it upstream to glintfx. gltfx_gfss_diagnostic is not yet
// ABI-frozen (token.hpp's own header comment) - this specific
// identifier freezes together with the rest of the type at GFSS-API's
// dedicated review (wave W10).

// EXPERIMENTAL. This header is installed and usable, but it is outside
// the compatibility contracts described in README.md ("Versioning and
// compatibility"): its functions and types may change, or be removed,
// in any later release, without a MAJOR version bump. See README.md,
// "Status".

namespace glintfx::style {

// Scanning position, PUBLIC because gltfx_gfss_next_token() takes one
// by reference (a consumer resumes scanning by keeping this value
// between calls) - plain aggregate, same ABI-safety shape as
// gltfx_gfss_token (see that type's own comment): `source` is a
// non-owning view into the CALLER's buffer, which must outlive every
// cursor and token derived from it, exactly the lifetime rule
// std::string_view itself already carries.
struct gltfx_gfss_cursor {
    std::string_view source;
    std::size_t byte_offset = 0;
    std::uint32_t line = 1;
    std::uint32_t column = 1;
};

// Scans exactly ONE token starting at `cursor`'s current position,
// writes it to `out_token`, and advances `cursor` past it. Comments
// (CSS Syntax Module Level 3 section 4.3.2, "Consume comments") are
// skipped silently before the token that follows them, exactly as the
// spec's own "consume a token" algorithm does - never returned as a
// token of their own kind, because the grammar this file implements
// has no <comment-token>.
//
// Returns true while there is more to scan; false the moment
// `out_token` IS the <EOF-token> - a caller loops
// `while (gltfx_gfss_next_token(cursor, token)) { ... }` and always
// still needs to consume the final `token` the loop condition read (see
// gltfx_gfss_tokenize() below for that exact loop, done once so no
// caller has to get the off-by-one right themselves).
[[nodiscard]] GLINTFX_API bool gltfx_gfss_next_token(gltfx_gfss_cursor &cursor,
                                                     gltfx_gfss_token &out_token) noexcept;

// Default ceiling on the text's size, in bytes: 16 MiB (leader's approval,
// 23/12/2026, GFSS-TOKENIZE-TETO). A text of exactly this size passes.
inline constexpr std::size_t gltfx_gfss_default_max_bytes =
    static_cast<std::size_t>(16) * 1024 * 1024;

// Default ceiling on the number of tokens, the trailing <EOF-token>
// included: the number of gltfx_gfss_token that fits in 256 MiB on this
// build (leader's decision of 23/12/2026, which replaced the 64 MiB first
// proposed). The token ceiling is the one that binds for dense input: a
// text whose token count exceeds it is refused even when it is under the
// 16 MiB byte ceiling, so the effective limit for dense sheets is below
// 16 MiB of text. The game may raise it later.
inline constexpr std::size_t gltfx_gfss_default_max_tokens =
    (static_cast<std::size_t>(256) * 1024 * 1024) / sizeof(gltfx_gfss_token);

// The caller's ceilings for one gltfx_gfss_tokenize() call. Defaults are the
// constants above; a caller may raise or lower either one, per call.
struct gltfx_gfss_tokenize_options {
    std::size_t max_bytes = gltfx_gfss_default_max_bytes;
    std::size_t max_tokens = gltfx_gfss_default_max_tokens;
};

namespace detail {

// The step both passes take per token: the exported gltfx_gfss_next_token().
// `step_fn` is a template parameter ONLY so the test gfss_tokenize_ceiling_test
// can count the steps the passes take (the seam). Nothing else passes another
// callable, and it is never part of the public API.
struct gfss_next_token_step {
    bool operator()(gltfx_gfss_cursor &cursor, gltfx_gfss_token &out_token) const noexcept {
        return gltfx_gfss_next_token(cursor, out_token);
    }
};

// Counting pass: the number of tokens of `source`, the <EOF-token> included, or
// nullopt when that number would exceed `max_tokens`. Stores nothing, so a
// refusal here costs no token storage. It takes one step per token it counts.
template <typename step_fn = gfss_next_token_step>
[[nodiscard]] inline std::optional<std::size_t>
count_tokens_up_to(std::string_view source, std::size_t max_tokens, step_fn step = {}) noexcept {
    gltfx_gfss_cursor cursor{.source = source};
    gltfx_gfss_token scratch;
    std::size_t count = 0;
    bool more = true;
    while (more) {
        // The loop continues only after a non-EOF token, so one more token
        // is still to come: the text needs more than max_tokens.
        if (count >= max_tokens) {
            return std::nullopt;
        }
        more = step(cursor, scratch);
        ++count;
    }
    return count;
}

// Filling pass: writes exactly `count` tokens into `block`, which the counting
// pass sized. The scan is deterministic, so it produces the same sequence. It
// takes one step per token, so the two passes together take 2 x tokens steps.
template <typename step_fn = gfss_next_token_step>
inline void fill_token_block(std::string_view source, gltfx_gfss_token *block, std::size_t count,
                             step_fn step = {}) noexcept {
    gltfx_gfss_cursor cursor{.source = source};
    for (std::size_t index = 0; index < count; ++index) {
        // NOLINTNEXTLINE(clang-analyzer-security.ArrayBound) reason: sized by the count pass
        (void)step(cursor, block[index]);
    }
}

// The limit_exceeded refusal for one ceiling, with the ceiling's name as the
// rejected value (docs/api-conventions.md R4). Never truncates.
[[nodiscard]] inline glintfx::gltfx_rslt<gltfx_gfss_token_list>
refuse_tokenize(std::string_view ceiling) noexcept {
    glintfx::gltfx_err failure(glintfx::gltfx_err_code::limit_exceeded);
    failure.with_rejected_value(ceiling);
    return glintfx::gltfx_rslt<gltfx_gfss_token_list>::err(std::move(failure));
}

} // namespace detail

// Every token of `source`, including the trailing <EOF-token>, owned by the
// returned list, or a limit_exceeded refusal naming the ceiling that was passed
// (see the header comment above for why this one returns gltfx_rslt<T>). No
// partial result is ever returned. The list must not outlive `source`.
[[nodiscard]] inline glintfx::gltfx_rslt<gltfx_gfss_token_list>
gltfx_gfss_tokenize(std::string_view source,
                    const gltfx_gfss_tokenize_options &options = {}) noexcept {
    using result_t = glintfx::gltfx_rslt<gltfx_gfss_token_list>;
    if (source.size() > options.max_bytes) {
        return detail::refuse_tokenize("max_bytes");
    }
    const std::optional<std::size_t> count = detail::count_tokens_up_to(source, options.max_tokens);
    if (!count.has_value()) {
        return detail::refuse_tokenize("max_tokens");
    }
    std::unique_ptr<gltfx_gfss_token[]> block(new (std::nothrow) gltfx_gfss_token[*count]);
    if (!block) {
        return result_t::err(glintfx::gltfx_err(glintfx::gltfx_err_code::out_of_memory));
    }
    detail::fill_token_block(source, block.get(), *count);
    return result_t::ok(detail::gfss_token_list_builder::adopt(std::move(block), *count));
}

} // namespace glintfx::style
