// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <new>
#include <string_view>
#include <utility>
#include <vector>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/export.hpp>
#include <glintfx/gfss/token.hpp>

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
// WHY gltfx_gfss_tokenize() DOES (GFSS-TOKENIZE-TETO, TODO.md; leader's
// approval of the ceilings, 23/12/2026): it collects every token into a
// std::vector, so a hostile text would become an allocation as large as the
// text itself. It therefore carries two CEILINGS, both declared by the
// caller in gltfx_gfss_tokenize_options, both with a generous default:
// gltfx_gfss_default_max_bytes (16 MiB of text) and
// gltfx_gfss_default_max_tokens (the number of tokens that fits in 64 MiB
// of gltfx_gfss_token, computed from sizeof on this build - the default
// that bounds the vector's memory, and so the real work of the ceiling; a
// 16 MiB text of one bracket per byte would otherwise need about 1 GiB).
// A text above a ceiling is REFUSED as gltfx_err_code::limit_exceeded,
// rejected_value() "max_bytes" or "max_tokens" (docs/api-conventions.md R4),
// and is never truncated: the caller gets no partial token list. The
// byte ceiling is checked before any token is produced, so a refused text
// costs no allocation. The token ceiling counts the trailing <EOF-token>.
// Exceeding the ceilings is a limit, not a malformed input, so it is
// limit_exceeded and not parse_failure (GL-22: the refusal goes out as a
// value, never as an exception).
//
// TWO-LAYER API, THE SAME "R5(b)" TECHNIQUE err_format.hpp ALREADY
// ESTABLISHED for gltfx_err_fields() (docs/api-conventions.md R5):
// gltfx_gfss_next_token() is the EXPORTED, ABI-crossing primitive - it
// takes/returns everything BY REFERENCE or as a plain, non-owning
// value, so nothing it touches is a container allocated on one side
// of the .so/.dll boundary and freed on the other. gltfx_gfss_tokenize()
// below is the convenience wrapper that builds a std::vector one call
// at a time - like gltfx_err_fields(), it is ENTIRELY inline, so the
// vector's own allocation happens on the CALLER's compiled side, both
// ends, never crossing the boundary. Its own std::bad_alloc is caught
// inside it and returned as gltfx_err_code::out_of_memory, so no
// exception leaves the function (GODS_LAWS.md GL-22).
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

// Convenience: every token of `source`, including the trailing
// <EOF-token>, in one call - see this header's own comment above for
// why this stays entirely inline (docs/api-conventions.md R5(b)) and
// is not noexcept (unlike gltfx_gfss_next_token() above, which is).
// Default ceiling on the text's size, in bytes: 16 MiB (leader's approval,
// 23/12/2026, TODO.md GFSS-TOKENIZE-TETO). A text of exactly this size passes.
inline constexpr std::size_t gltfx_gfss_default_max_bytes =
    static_cast<std::size_t>(16) * 1024 * 1024;

// Default ceiling on the number of tokens, the trailing <EOF-token>
// included: the number of gltfx_gfss_token that fits in 64 MiB on this
// build. The value is a PROPOSAL of the CTO (TODO.md GFSS-TOKENIZE-TETO),
// not yet confirmed by the leader: the approval of 23/12/2026 names the
// byte ceiling and the rule count of the style sheet, not this one.
inline constexpr std::size_t gltfx_gfss_default_max_tokens =
    (static_cast<std::size_t>(64) * 1024 * 1024) / sizeof(gltfx_gfss_token);

// The caller's ceilings for one gltfx_gfss_tokenize() call. Defaults are the
// constants above; a caller may raise or lower either one, per call.
struct gltfx_gfss_tokenize_options {
    std::size_t max_bytes = gltfx_gfss_default_max_bytes;
    std::size_t max_tokens = gltfx_gfss_default_max_tokens;
};

// Every token of `source`, including the trailing <EOF-token>, or a
// limit_exceeded refusal naming the ceiling that was passed (see the header
// comment above for why this one returns gltfx_rslt<T> and why it is not
// noexcept). No partial result is ever returned.
[[nodiscard]] inline glintfx::gltfx_rslt<std::vector<gltfx_gfss_token>>
gltfx_gfss_tokenize(std::string_view source, const gltfx_gfss_tokenize_options &options = {}) {
    using result_t = glintfx::gltfx_rslt<std::vector<gltfx_gfss_token>>;
    if (source.size() > options.max_bytes) {
        glintfx::gltfx_err failure(glintfx::gltfx_err_code::limit_exceeded);
        failure.with_rejected_value("max_bytes");
        return result_t::err(std::move(failure));
    }
    try {
        std::vector<gltfx_gfss_token> tokens;
        gltfx_gfss_cursor cursor{.source = source};
        gltfx_gfss_token token;
        bool more = true;
        while (more) {
            if (tokens.size() >= options.max_tokens) {
                // The loop continues only after a non-EOF token, so one more
                // token is still to come: the text needs more than max_tokens.
                glintfx::gltfx_err failure(glintfx::gltfx_err_code::limit_exceeded);
                failure.with_rejected_value("max_tokens");
                return result_t::err(std::move(failure));
            }
            more = gltfx_gfss_next_token(cursor, token);
            tokens.push_back(token);
        }
        return result_t::ok(std::move(tokens));
    } catch (const std::bad_alloc &) {
        return result_t::err(glintfx::gltfx_err(glintfx::gltfx_err_code::out_of_memory));
    }
}

} // namespace glintfx::style
