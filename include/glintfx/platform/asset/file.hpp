// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <string_view>
#include <system_error>
#include <vector>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>

// Path encoding (FILE-UTF8): the path text is UTF-8 on every system. On Windows it is checked as
// UTF-8 and refused (invalid_argument) when it is not, then converted to UTF-16 for the
// wide-character open, so an accented name opens; on Linux the bytes are used as they are.
// Proved by: asset_load_test, F1 utf8_accented_path_reads_exact_bytes, F2
// utf8_accented_missing_path_is_not_found_with_same_path, F3
// non_utf8_bytes_open_the_file_with_those_bytes (POSIX only), F4
// invalid_utf8_path_is_invalid_argument (Windows only).
//
// platform/asset/file.hpp - ASSET-LOAD (TODO.md W3, GODS_LAWS.md
// GL-19/GL-20/GL-22/GL-40, ESCOPO.md SS2 decisions 4 and 8): the "path to
// bytes" atom. gltfx_load_file_bytes() does exactly the three things
// ESCOPO.md's own decision 4 names, and NOTHING else: reads the file,
// resolves/classifies the path, and reports failure through
// gltfx_rslt<T> - "a parte publica de carregamento faz tres coisas...
// nao guarda o que ja leu". No cache, on purpose (ESCOPO.md, verbatim:
// "escolher COMO guardar seria impor a nossa politica a todo
// consumidor").
//
// UNDER include/glintfx/platform/, BY THE LIDER'S OWN RULING (28/08/2026,
// adversarial review of ASSET-LOAD): the first version of this header
// lived at include/glintfx/asset/, arguing that std::filesystem/
// std::ifstream are portable stdlib (GODS_LAWS.md GL-07) and need no
// port+concept+adapter, so the reasoning that puts Wayland/GL behind
// that machinery ("the API genuinely differs per operating system, and
// a test needs to swap in a fake") does not hold here. That reasoning
// stands ON ITS OWN TERMS - it is why this file carries no adapter, no
// concept, no fake to swap - but it answered a QUESTION GL-19 never
// asked. GL-19's own text names "arquivo" alongside Wayland/GL/audio/
// gamepad as living in the one layer that touches the OS, full stop;
// it does not condition that on the adapter machinery being needed.
// The question went to the lider, who chose to obey the letter of
// GL-19: THIS FILE MOVES, unconditionally. This is not reopened here,
// nor argued against - a future editor who wants a different answer
// asks the lider again, does not read this comment as license to move
// it back (GODS_LAWS.md GL-27).
//
// STILL HEADER-ONLY, STILL NO PORT/ADAPTER (that half of the original
// reasoning is untouched by the move above): a unit test still
// exercises the real filesystem directly (a scratch temp directory,
// not a fake adapter) without touching keyboard/mouse/screen - the
// surface GODS_LAWS.md GL-09's container isolation actually guards -
// and src/platform/CMakeLists.txt's UNIX/WIN32/unsupported branch
// (ARCH-PORTS) never has to gate this file, because it needs no
// per-platform backend directory to select.
//
// HEADER-ONLY, DELIBERATELY (docs/api-conventions.md R5(b), the SAME
// reason glintfx::core::gltfx_err_fields() and
// glintfx::style::gltfx_gfss_tokenize() stay inline instead of
// GLINTFX_API): the return type is std::vector<std::byte> BY VALUE. An
// EXPORTED function returning a container by value across the .so/.dll
// boundary would allocate the vector's buffer inside the library and
// free it in the CONSUMER's own compiled code when their local
// variable goes out of scope - on Windows, mixing CRTs across that
// boundary corrupts the heap (err.hpp's own "LIFECYCLE" paragraph
// exists to forbid exactly this for gltfx_err). Staying entirely
// inline means every allocation this file ever performs happens on ONE
// side of the boundary, the consumer's, both ends, no crossing at all.
// ASSET-LOAD's own TODO.md row is explicitly NOT a one-way door
// ("Deixa de ser porta de mao unica"), so this shape can still be
// revisited without an API-freeze review if a future slice needs to.
//
// ERROR CODES, REUSED ON PURPOSE, NOT INVENTED: err_code.hpp reserves
// 1000..1999 for "resource/asset domain (TODO.md ASSET-LOAD)", but this
// v1 slice maps every failure onto the three GENERIC codes that already
// carry the exact right meaning - not_found (the path names nothing),
// invalid_argument (the path names something that is not a regular
// file), io_failure (anything else: permission denied, a raw
// std::filesystem::status() failure, or a read that failed mid-stream)
// - with os_error_code() carrying the raw errno/status code where one
// exists. Adding a domain-specific code later is compatible (bumps B,
// GODS_LAWS.md GL-26/CE-1's own append-only contract); reusing the
// generic ones today is not a placeholder for that, it is the honest
// v1 answer - none of the six scenarios this file's own test proves
// needs a MORE specific code to be actionable.
//
// noexcept AT THE PUBLIC BOUNDARY (docs/api-conventions.md R3): every
// std::filesystem call below uses the (path, error_code&) overload, on
// purpose, so it reports failure through a value instead of throwing
// std::filesystem_error - the only exception genuinely reachable from
// this file's own code is std::bad_alloc, from std::filesystem::path's
// own internal storage or std::vector<std::byte>'s growth while
// reading. gltfx_load_file_bytes() wraps its whole body in one
// top-level try/catch that translates ANY escaping exception into
// gltfx_err_code::out_of_memory (ESCOPO.md SS2, CORE-ERROR decision 1:
// "a lib NUNCA aborta o processo do consumidor") - the shape
// docs/api-conventions.md R3 itself documents as the general pattern,
// applied here for the first time by a call site outside CORE-ERROR.

// EXPERIMENTAL. This header is installed and usable, but it is outside
// the compatibility contracts described in README.md ("Versioning and
// compatibility"): its functions and types may change, or be removed,
// in any later release, without a MAJOR version bump. See README.md,
// "Status".

namespace glintfx::asset {

namespace detail {

// Systems where the path text must be valid UTF-8 before it is converted (FILE-UTF8). Decided here,
// at namespace scope, so no #if sits inside a function body.
#if defined(_WIN32)
inline constexpr bool k_path_must_be_utf8 = true;
#else
inline constexpr bool k_path_must_be_utf8 = false;
#endif

// The shape of a UTF-8 sequence, decided by its lead byte alone (RFC 3629). valid_lead is false for
// a byte that starts no sequence; the other fields are then meaningless.
struct utf8_sequence_shape {
    std::size_t continuation_count = 0;
    std::uint32_t code_point = 0;
    std::uint32_t min_code_point = 0;
    bool valid_lead = false;
};

[[nodiscard]] inline bool is_continuation_byte(unsigned char byte) noexcept {
    return (byte & 0xC0) == 0x80;
}

// Lead bytes with the high bit set; an ASCII byte is handled by the caller.
[[nodiscard]] inline utf8_sequence_shape utf8_shape_of_lead(unsigned char lead) noexcept {
    if ((lead & 0xE0) == 0xC0) {
        return {1, lead & 0x1Fu, 0x80, true};
    }
    if ((lead & 0xF0) == 0xE0) {
        return {2, lead & 0x0Fu, 0x800, true};
    }
    if ((lead & 0xF8) == 0xF0) {
        return {3, lead & 0x07u, 0x10000, true};
    }
    return {};
}

// Reads the continuation bytes after the lead byte at lead_index into shape.code_point. False when
// the text ends early (truncated) or one of those bytes is not a continuation byte.
[[nodiscard]] inline bool append_continuations(std::string_view text, std::size_t lead_index,
                                               utf8_sequence_shape &shape) noexcept {
    if (lead_index + shape.continuation_count >= text.size()) {
        return false;
    }
    for (std::size_t k = 1; k <= shape.continuation_count; ++k) {
        const auto byte = static_cast<unsigned char>(text[lead_index + k]);
        if (!is_continuation_byte(byte)) {
            return false;
        }
        shape.code_point = (shape.code_point << 6) | (byte & 0x3Fu);
    }
    return true;
}

// A decoded value is refused when it is overlong, a UTF-16 surrogate half, or past U+10FFFF.
[[nodiscard]] inline bool is_scalar_value(const utf8_sequence_shape &shape) noexcept {
    if (shape.code_point < shape.min_code_point) {
        return false;
    }
    if (shape.code_point >= 0xD800 && shape.code_point <= 0xDFFF) {
        return false;
    }
    return shape.code_point <= 0x10FFFF;
}

// Length in bytes of the valid UTF-8 sequence starting at lead_index, or 0 when it is not valid.
[[nodiscard]] inline std::size_t utf8_sequence_length(std::string_view text,
                                                      std::size_t lead_index) noexcept {
    const auto lead = static_cast<unsigned char>(text[lead_index]);
    if ((lead & 0x80) == 0x00) {
        return 1;
    }
    utf8_sequence_shape shape = utf8_shape_of_lead(lead);
    if (!shape.valid_lead || !append_continuations(text, lead_index, shape) ||
        !is_scalar_value(shape)) {
        return 0;
    }
    return shape.continuation_count + 1;
}

// Pure check: no allocation, no locale. True when the whole text is valid UTF-8. Lives here
// provisionally, until the keyboard track moves it to core/ (see
// platform/window/utf8_validation.hpp).
[[nodiscard]] inline bool is_valid_utf8(std::string_view text) noexcept {
    std::size_t i = 0;
    while (i < text.size()) {
        const std::size_t length = utf8_sequence_length(text, i);
        if (length == 0) {
            return false;
        }
        i += length;
    }
    return true;
}

// Refuses a path whose text is not UTF-8 on the systems that convert it, before any conversion, so
// the standard library never receives bytes it would reject by throwing. Not noexcept: the err copy
// can allocate, the same reason as require_regular_file() below; the caller's try covers it.
[[nodiscard]] inline gltfx_rslt<void> check_path_encoding(std::string_view path_view) {
    if constexpr (k_path_must_be_utf8) {
        if (!is_valid_utf8(path_view)) {
            return gltfx_rslt<void>::err(
                gltfx_err(gltfx_err_code::invalid_argument).with_rejected_value("path"));
        }
    }
    return gltfx_rslt<void>::ok();
}

// The path from UTF-8 text. char8_t is the type C++20 defines as UTF-8, so the bytes are read as
// UTF-8 on every system: on Windows the path is converted to UTF-16 for the wide-character API that
// opens the file; on Linux the bytes are kept as they are. std::filesystem::u8path is not used: it
// is obsolete since C++20.
[[nodiscard]] inline std::filesystem::path path_from_utf8(std::string_view text) {
    const auto *first = reinterpret_cast<const char8_t *>(text.data());
    return std::filesystem::path(std::u8string_view(first, text.size()));
}

// ERR-COPY-TWINS (TODO.md W-ERRCOPY F5, GODS_LAWS.md L-17 "avisar o
// gemeo") - DECISAO REGISTRADA, NAO OMISSAO: os dois auxiliares abaixo,
// require_regular_file() e read_stream_bytes(), NAO sao noexcept e NAO
// tem try/catch proprio. Toda a protecao contra std::bad_alloc escapando
// (de std::filesystem::path, std::ifstream ou std::vector<std::byte>::
// insert() crescendo) vem INTEIRAMENTE do UNICO chamador real hoje,
// gltfx_load_file_bytes() (fim deste arquivo), que envolve as duas
// chamadas num so' try{...}catch(...) - a cobertura vem do CHAMADOR, nao
// do SITIO. Isto e' fragil POR DESENHO se um segundo chamador `noexcept`
// aparecer sem repetir esse try/catch ao redor: ele mataria o processo
// do consumidor exatamente como os 129 sitios de gltfx_err matavam antes
// de ERR-COPY-FIX (ESCOPO.md Decisao 17).
//
// FICOU COMO ESTA', por decisao desta fatia, com dois argumentos
// medidos, nao presumidos:
// (1) hoje ha' UM UNICO chamador de cada funcao (grep contra a arvore
//     inteira, tests/ incluido), e esse chamador ja' protege - acrescentar
//     noexcept+try DENTRO destas duas funcoes tambem seria duplicar uma
//     protecao que ja existe, exatamente o excesso que GODS_LAWS.md
//     GL-17 tambem proibe (fragmentacao/ruido sem ganho);
// (2) a fragilidade NAO fica sem vigilancia: tests/tools/
//     check_noexcept_alloc.py JA' pega mecanicamente um segundo chamador
//     `noexcept` desprotegido, por propagacao transitiva por NOME - PROVADO
//     ao vivo nesta fatia (nao suposto, GODS_LAWS.md L-44): um chamador
//     `noexcept` fabricado, sem try, chamando read_stream_bytes() daqui,
//     fez o portao ir de `familia_B_achados=0`/APROVADO para
//     `familia_B_achados=2`/REPROVADO, acusando `arquivo:linha` tanto do
//     novo chamador quanto de gltfx_load_file_bytes() (propagacao "via
//     read_stream_bytes"). O experimento foi revertido sem deixar
//     residuo (git diff limpo depois).
// Se um dia um SEGUNDO chamador legitimo precisar existir, ele repete o
// idioma de gltfx_load_file_bytes() (try{...}catch(...) envolvendo a
// chamada), nunca assume a protecao do primeiro chamador.

// require_regular_file - the "resolve o caminho" half of ESCOPO.md's
// three-step pipeline: classifies `path` BEFORE any attempt to open it,
// so a caller gets not_found/invalid_argument instead of a generic
// platform failure code for the two cases std::filesystem can already
// tell apart cheaply. Deliberately does NOT check read permission -
// std::filesystem::status() can succeed on a file this process cannot
// actually read (permission denies reading the FILE's own bytes, not
// stat-ing it), so that case is left to the real open() attempt in
// gltfx_load_file_bytes() below, which is the only place that failure
// is genuinely observable.
[[nodiscard]] inline gltfx_rslt<void> require_regular_file(const std::filesystem::path &fs_path,
                                                           std::string_view path_view) {
    std::error_code status_ec;
    const std::filesystem::file_status status = std::filesystem::status(fs_path, status_ec);

    // ORDER CORRECTED BY A RED TEST, NOT BY READING THE STANDARD FIRST
    // (GODS_LAWS.md GL-42/GL-43 - "o que a documentacao garante, e o que
    // apenas parece garantir"): the type() check below runs BEFORE the
    // status_ec check on purpose, even though most prose describing
    // std::filesystem::status() says a nonexistent path is "not an
    // error" and ec "is cleared". Found live on this toolchain
    // (libstdc++, GCC 16): for a genuinely nonexistent path, status()
    // correctly sets type() to file_type::not_found AND STILL sets
    // status_ec to ENOENT - checking status_ec first, as an initial cut
    // of this function did, misreported every not_found case as a raw
    // io_failure. Trusting type() == not_found first, regardless of
    // status_ec, matches what this function actually needs to promise
    // (docs/api-conventions.md R6/CE-1 lineage: never trust a claim
    // about behavior this project has not watched fail and pass) -
    // see `asset_load_test`'s own nonexistent_relative_path_is_not_found.
    if (status.type() == std::filesystem::file_type::not_found) {
        return gltfx_rslt<void>::err(gltfx_err(gltfx_err_code::not_found).with_path(path_view));
    }
    if (status_ec) {
        return gltfx_rslt<void>::err(gltfx_err(gltfx_err_code::io_failure)
                                         .with_path(path_view)
                                         .with_os_error_code(status_ec.value()));
    }
    if (status.type() != std::filesystem::file_type::regular) {
        return gltfx_rslt<void>::err(
            gltfx_err(gltfx_err_code::invalid_argument).with_path(path_view));
    }
    return gltfx_rslt<void>::ok();
}

// read_stream_bytes - the "le o arquivo" half: `stream` is ALREADY open,
// in binary mode. Reads it to the end in fixed-size chunks (never one
// std::filesystem::file_size() guess trusted blindly - a file can grow,
// shrink or be a non-seekable special file between stat and read), and
// treats reaching end-of-file as success, including for a zero-length
// file (the byte-copy step below is simply skipped, since gcount() is
// 0 - `contents` stays empty).
//
// TWO DIFFERENT SIGNALS FOR "this short read was a REAL I/O failure,
// not merely end-of-file", one per platform - GODS_LAWS.md GL-04 (TODO.md
// ASSET-PARITY-WIN, 04/09/2026): mecanismo pode diferir por sistema,
// comportamento observavel e cobertura, nao. On POSIX, stream.bad() is
// that signal (libstdc++'s own read() sets badbit for a genuine failure,
// proved by `asset_load_test`'s own mid_stream_read_failure_is_io_
// failure_not_silent_partial_success, via /proc/self/mem). On
// _WIN32, stream.bad() is NOT that signal, and this is not a hunch -
// it is measured against microsoft/STL's own public source
// (github.com/microsoft/STL, fetched 04/09/2026):
//   - stl/inc/istream, basic_istream::read(): on a short read, only
//     `_State |= ios_base::eofbit | ios_base::failbit;` - NEVER badbit,
//     unless the call underneath THROWS (it never does for a plain I/O
//     failure).
//   - stl/inc/__msvc_filebuf.hpp, basic_filebuf::xsgetn()/_Fgetc(): both
//     call fread()/fgetc() on the CRT FILE* and look ONLY at the item
//     count those return - neither calls ferror(), so a genuine mid-read
//     OS failure (a locked byte range, a device error, anything) and an
//     ordinary end-of-file come back IDENTICAL at the stream level.
// Before this fix, that meant a real Windows read failure here returned
// gltfx_rslt<T>::ok() with fewer bytes than the file actually has - the
// exact shape CORE-ERROR already named the risk of: "pior que travar:
// travar e ruidoso, dado errado em silencio faz o consumidor decidir
// sobre uma mentira". errno IS still the signal that survives on
// _WIN32: it is a CRT global that _read() (which fread()/fgetc() call
// under the hood) sets on a REAL failure and leaves UNTOUCHED on
// ordinary EOF - documented at learn.microsoft.com/cpp/c-runtime-library/
// errno-doserrno-sys-errlist-and-sys-nerr ("errno is set on an error...
// run-time library calls that set errno on error don't clear errno on
// success... always clear errno immediately before a call that may set
// it, and check it immediately after"). Cleared right before the ONE
// stream.read() call below and read right back after it returns -
// nothing else runs in between that could touch it, and a single
// stream.read() of k_chunk_size bytes never spans more than one real
// OS-level failure (xsgetn's own internal fread() loop returns the
// instant one of its own sub-reads comes up short, so at most one
// failure is ever live per outer read() call).
//
// LOOP RESTRUCTURED FROM A `while` INTO THIS `for (;;)` (same fatia):
// the old `while (stream.read(...) || stream.gcount() > 0)` shape ran
// one extra, genuinely no-op iteration after every short read (a
// stream.read() call on an already-failed stream never reaches
// rdbuf()->sgetn() at all - the sentry gate blocks it, per the
// standard - so it neither performs I/O nor touches errno); this shape
// breaks out of the loop the instant that same short read is seen,
// with the SAME bytes collected and the SAME final stream state -
// proved by `asset_load_test` (ASSET-PARITY-WIN report), re-run
// unchanged before and after this restructuring.
//
// LOCAL VARIABLE NAMED "contents", NOT "bytes" (docs/api-conventions.md
// R6, tests/tools/check_public_name_collision.sh's own mechanical gate,
// GODS_LAWS.md GL-40): the gate's enumerate_names.awk flags a bare
// "TYPE name;" line even inside an INLINE function body, on purpose -
// this whole file is header-only (see this file's own "HEADER-ONLY,
// DELIBERATELY" comment above), so its body text is parsed inside
// WHATEVER macros a consumer's translation unit already has active,
// exactly the same risk a real data member has. The gate caught this
// live: `bytes` collides with a function-like macro Linux's own
// linux/netfilter/xt_sctp.h defines (measured against the real
// compiler search path, not a curated list).
[[nodiscard]] inline gltfx_rslt<std::vector<std::byte>>
read_stream_bytes(std::ifstream &stream, std::string_view path_view) {
    std::vector<std::byte> contents;
    constexpr std::size_t k_chunk_size = 1U << 16U;
    char chunk[k_chunk_size];

    for (;;) {
#if defined(_WIN32)
        // See this function's own "TWO DIFFERENT SIGNALS" comment above.
        errno = 0;
#endif
        const bool read_ok =
            static_cast<bool>(stream.read(chunk, static_cast<std::streamsize>(k_chunk_size)));
        const auto got = static_cast<std::size_t>(stream.gcount());
#if defined(_WIN32)
        const int read_errno = errno;
#endif

        if (got > 0) {
            const auto *begin = reinterpret_cast<const std::byte *>(chunk);
            contents.insert(contents.end(), begin, begin + got);
        }

        if (read_ok) {
            continue;
        }

#if defined(_WIN32)
        if (read_errno != 0) {
            return gltfx_rslt<std::vector<std::byte>>::err(gltfx_err(gltfx_err_code::io_failure)
                                                               .with_path(path_view)
                                                               .with_os_error_code(read_errno));
        }
#endif
        break;
    }

    if (stream.bad()) {
        return gltfx_rslt<std::vector<std::byte>>::err(
            gltfx_err(gltfx_err_code::io_failure).with_path(path_view));
    }
    return gltfx_rslt<std::vector<std::byte>>::ok(std::move(contents));
}

} // namespace detail

// gltfx_load_file_bytes - the public entry point. Orchestrates the
// three atoms above (classify, open, read) - allowed to orchestrate
// because it DELEGATES each step rather than doing the work itself
// (GODS_LAWS.md GL-17: this is the same shape
// platform::display_connection<A>::connect() already uses to wrap
// adapter.open()).
[[nodiscard]] inline gltfx_rslt<std::vector<std::byte>>
gltfx_load_file_bytes(std::string_view path) noexcept {
    try {
        const gltfx_rslt<void> encoding = detail::check_path_encoding(path);
        if (encoding.has_error()) {
            return gltfx_rslt<std::vector<std::byte>>::err(encoding.err());
        }

        const std::filesystem::path fs_path = detail::path_from_utf8(path);

        const gltfx_rslt<void> precheck = detail::require_regular_file(fs_path, path);
        if (precheck.has_error()) {
            return gltfx_rslt<std::vector<std::byte>>::err(precheck.err());
        }

        std::ifstream stream(fs_path, std::ios::binary);
        if (!stream.is_open()) {
            return gltfx_rslt<std::vector<std::byte>>::err(
                gltfx_err(gltfx_err_code::io_failure).with_path(path).with_os_error_code(errno));
        }

        return detail::read_stream_bytes(stream, path);
    } catch (...) {
        // ESCOPO.md SS2, CORE-ERROR decision 1: "a lib NUNCA aborta o
        // processo do consumidor" - the only exception genuinely
        // reachable above is an allocation failure (see this header's
        // own "noexcept AT THE PUBLIC BOUNDARY" comment), so that is
        // the one translation this catch-all performs; it is not a
        // general "swallow and guess" handler. On Windows, text that is
        // not UTF-8 is refused by check_path_encoding() BEFORE the
        // conversion, so the standard library's conversion never throws
        // here: bad_alloc is still the only exception this block expects.
        return gltfx_rslt<std::vector<std::byte>>::err(gltfx_err(gltfx_err_code::out_of_memory));
    }
}

} // namespace glintfx::asset
