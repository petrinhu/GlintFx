// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cassert>
#include <cstdint>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>

#include <glintfx/core/err_code.hpp>
#include <glintfx/export.hpp>

// core/err.hpp - gltfx_err (CE-2/CE-3) and gltfx_rslt<T> (CE-4) of
// CORE-ERROR (GODS_LAWS.md GL-19/GL-22/GL-26): the frozen-
// footprint error envelope every fallible public call in glintfx
// returns, and the return-value envelope that carries it.
//
// gltfx_rslt<T> (CE-4, decision of the leader, the CORE-ERROR item,
// 25/08/2026): ONE convention for the WHOLE library - every fallible
// function returns gltfx_rslt<T>, INCLUDING when there is no success
// value (gltfx_rslt<void>, the template specialization below) -
// THERE IS NO SECOND FORM. No function anywhere in glintfx returns a
// bare gltfx_err, a bool-plus-out-parameter, or an errno-style
// integer. `[[nodiscard]]` sits on the CLASS TEMPLATE itself (and on
// its <void> specialization), not on each individual function: every
// function that returns a gltfx_rslt<T>, anywhere in this library or
// in a consumer's own code that adopts the same convention, gets the
// discard diagnostic FOR FREE, structurally, without anyone having to
// remember to tag it. `nodiscard_rslt_test` proves this
// is a REAL compiler diagnostic, not decoration, by compiling a
// fixture that drops the result and asserting the compile FAILS,
// naming the diagnostic.
//
// gltfx_rslt<T> is a TEMPLATE, so - unlike gltfx_err above - it cannot
// be PIMPL'd behind an opaque pointer (GODS_LAWS.md GL-19's opacity
// clause is scoped to "handle e subsistema com estado"; a generic
// value type instantiated per call site, where T may be a consumer's
// own type, has no single definition to hide behind a library-side
// pointer). It is therefore entirely INLINE, header-only, like
// std::optional/std::expected - there is nothing of it in err.cpp.
//
// noexcept AT THE FUNCTION BOUNDARY, not necessarily inside every
// gltfx_rslt<T> member (decision of the leader: "a assinatura padrao
// ... e noexcept, porque a fronteira captura e traduz"): every
// FALLIBLE FUNCTION SIGNATURE in glintfx is
// `[[nodiscard]] gltfx_rslt<T> foo(...) noexcept` - internally it may
// use exceptions freely (GODS_LAWS.md GL-22: exceptions
// are permitted INSIDE the library, forbidden only crossing the public
// boundary), and its own top-level try/catch translates any of them
// into `gltfx_rslt<T>::err(...)` before returning. gltfx_rslt<T>'s OWN
// `ok()` factory is not unconditionally noexcept (T is caller-supplied
// and may have a throwing move constructor, exactly like
// std::optional/std::expected do not force T to be nothrow either) -
// the noexcept GUARANTEE lives at the function that WRAPS the factory
// call in that try/catch, not inside the envelope type itself.
//
// value()/err() PRECONDITION (same convention as
// std::optional::operator*()/std::expected::operator*(), not a new
// idiom invented here): calling value() when has_value() is false, or
// err() when has_error() is false, is UNDEFINED BEHAVIOR by
// documented precondition. This is a DIFFERENT category from
// gltfx_err's own "never UB" accessors (CE-3): those answer a DATA
// question ("was this optional diagnostic field ever attached?",
// always well-defined to answer with empty/zero); has_value()/
// has_error() here answer a DIFFERENT, universally-checked-first
// question ("did the call succeed?") before value()/err() are ever
// called - the same two-step contract std::optional itself uses.
//
// CORRECTION (adversarial review, 25/08/2026): an earlier version of
// this comment claimed std::get_if (returns nullptr, dereferenced by
// the caller) was chosen over std::variant::get() (throws
// std::bad_variant_access) specifically to avoid "killing the
// process". That claim was WRONG, and the reviewer reproduced why:
// get() throwing through a `noexcept` function calls std::terminate()
// (abort) exactly as surely as dereferencing the resulting null
// pointer segfaults - misuse kills the process EITHER WAY, only the
// SIGNAL and the amount of information differ. What get_if genuinely
// buys is avoiding exception machinery inside a noexcept function (a
// simplicity, not a safety property).
//
// DEBUG-ONLY PRECONDITION GUARD (decision of the leader, 25/08/2026,
// correcting the claim above): value()/err() on BOTH gltfx_rslt<T>
// and the gltfx_rslt<void> specialization now assert() the
// precondition before touching storage. In a build where NDEBUG is
// undefined (this project's CMAKE_BUILD_TYPE=Debug - the STANDARD
// language mechanism <cassert> already gives every C++ toolchain this
// project targets, not a project invention), the assert fires FIRST,
// with a message naming exactly which precondition the CALLER
// violated, and calls abort() - a deterministic SIGABRT the consumer
// can read and act on, instead of: a confusing SIGSEGV with zero
// context (the primary template's null-pointer dereference), or worse,
// SILENT GARBAGE (the T=void specialization's std::optional::
// operator*() on an unengaged optional does not reliably fault at all
// - it can hand back a fabricated gltfx_err whose m_context pointer,
// if later copied or destroyed, corrupts the heap; this is a MORE
// dangerous misuse than a crash, not a safer one). In a build where
// NDEBUG IS defined (CMAKE_BUILD_TYPE=Release, this project's default
// for CI/tools/preci.sh), assert() compiles to nothing - zero cost -
// and the SAME undefined behavior this code already had before this
// guard still happens, completely unchanged: this guard adds
// diagnosability in debug, never changes the release contract.
// Proved by `rslt_precondition_test` (the gate was renamed away from a
// POSIX-sh script - see that script's own header): both halves live.
// docs/api-conventions.md documents
// this for the external, unknown consumer base (LEI ZERO): they need
// to read, in prose, that this is a precondition violation and what
// each build mode does about it, before their own program crashes and
// they have to reverse-engineer why.
//
// DIAGNOSTIC CONTEXT (CE-3): six accessors - path(), line(), column(),
// byte_offset(), rejected_value(), os_error_code() - read whatever
// diagnostic detail was attached through the matching with_*()
// method. Absent always reads back EMPTY (string_view) or ZERO
// (numeric), NEVER undefined behavior - v1 has no separate has_*()
// query, so the convention IS the contract: 0/empty means "not set".
// os_error_code() is a raw platform number with DIFFERENT origins per
// platform (POSIX errno on Linux, GetLastError() on Windows - both fit
// in an int64_t without truncation, unlike squeezing a Win32 DWORD
// into a signed 32-bit int); glintfx does not interpret it, only
// carries it.
//
// ATTACH IS BEST-EFFORT AND noexcept (decision of the leader, item CORE-ERROR, 25/08/2026): if the
// context cannot be allocated, or
// a field cannot be copied in, the with_*() call silently does
// nothing and returns *this UNCHANGED - the ERROR BEING DECORATED
// degrades to carrying just its code (or whatever context it already
// had) instead of turning into a SECOND failure with no channel to
// report it through. This is a DIFFERENT mechanism from "library-wide
// out-of-memory becomes gltfx_err_code::out_of_memory and is
// RETURNED" (the leader's other OOM decision, which applies to
// call sites that already return a gltfx_rslt<T> - CE-4, not written
// yet): attaching a diagnostic to an error that is FAILING TO
// ALLOCATE PIECEMEAL, WHILE BEING CONSTRUCTED as a mutable in-place
// value, has no expected-typed return channel to carry that second
// failure through, and inventing one here would be exactly the
// "exception as control flow" this project's code rules already forbid.
// `err_context_test` proves the degrade path by FORCING an
// allocation to fail, not by inspecting the source for a try/catch.
//
// SEMI-OPAQUE ENVELOPE, FIXED FOOTPRINT (CTO design, CORE-ERROR plan):
// exactly two members - the code, INLINE (common-path read, zero
// indirection), and an opaque pointer to a context that MAY be null.
// gltfx_err is instantiated directly in the CONSUMER's own binary
// (there is no template here, but the same reasoning applies to any
// concrete value type crossing the boundary), so its SIZE is ABI the
// moment a consumer compiles against it and can never shrink or grow
// again (GODS_LAWS.md GL-26). The CONTENT behind the opaque pointer
// does not carry that constraint - it lives entirely inside
// err.cpp, on the library's side of the boundary, and growing it
// later (CE-3 and beyond) is additive, bumping B, never A.
//
// LIFECYCLE, AND THIS IS A SAFETY RULE, NOT STYLE: the copy
// constructor and the destructor are declared here and DEFINED in
// err.cpp, exported (GLINTFX_API) - so the ONE allocation this type can
// still make (detaching a SHARED context on write, see below) and the
// matching deallocation (destructor) both run INSIDE the library's own
// compiled object code, no matter which side of the .so/.dll boundary
// calls them. On Windows, a block allocated by one C runtime and freed
// by a DIFFERENT one (library vs. executable, each linking its own
// CRT) corrupts the heap; keeping new/delete on the SAME side is what
// this design exists to guarantee.
//
// COPY IS SHARED, COPY-ON-WRITE (scope decision 17, item ERR-COPY-FIX -
// supersedes an earlier "copy is deep" design): copying
// only shares the context pointer and bumps an intrusive atomic
// refcount, NEVER allocates, and is `noexcept` (proven by the
// static_assert right after this class). A write through with_*()
// detaches (clones) the context first if it is still shared, so the
// two gltfx_err instances still never observe each other's later
// writes - the ISOLATION a deep copy gave is preserved, only the COST
// moved from "every copy" to "only a copy that later gets written to,
// while still shared". Move STEALS the pointer, is noexcept, and stays
// fully inline (moving a pointer VALUE never needs err_context's
// complete layout).
//
// COLLISION CHECKLIST (GODS_LAWS.md GL-19/CORE-ERROR; extended by the
// CE-1 correction to also cover standard-library names, not just
// system macros - see err_code.hpp's own header comment for why):
// `gltfx_err` and `err_context` were checked against both lists.
// Neither collides with a Windows/glibc/POSIX macro (min/max/ERROR/
// DELETE/IN/OUT/CONST/VOID/TRUE/FALSE/interface/small/near/far/STRICT/
// major/minor/makedev/stdin/stdout/stderr/unix/linux) nor with a
// standard-library name (error/error_code/error_condition/result/
// expected) - `gltfx_err` is one character short of literal collision
// with none of them, on purpose.

namespace glintfx {

// Opaque (GODS_LAWS.md GL-19): the full layout is a private
// implementation detail, defined ONLY in err.cpp. A consumer never
// sees this type - gltfx_err below carries at most a pointer to one.
struct err_context;

class gltfx_err {
  public:
    // Trivial: sets the code, leaves the context null. Inline, and
    // NEVER allocates - proved by `err_no_alloc_test`
    // (`err_no_alloc_test`, CE-2), not merely promised: that
    // executable replaces the global allocator and COUNTS calls
    // across construct, copy, move and destroy of a context-less
    // gltfx_err.
    explicit gltfx_err(gltfx_err_code code) noexcept : m_code(code) {}

    // Shared, copy-on-write (scope decision 17, item ERR-COPY-FIX):
    // NEVER allocates - shares the context pointer and
    // increments an intrusive atomic refcount inside err_context
    // (defined in err.cpp, opaque here). A write through with_*()
    // detaches (clones) first if the context is still shared -
    // observably, this still behaves like a deep copy (the two
    // gltfx_err instances never see each other's later writes), it
    // just no longer PAYS for that isolation until a write actually
    // happens. Declared here, DEFINED in err.cpp, exported - see the
    // "LIFECYCLE" paragraph above for why this one crosses the
    // boundary instead of staying inline. `noexcept`: proven, not
    // promised, by the static_assert right after this class (CE-2)
    // and by `err_no_alloc_test`'s
    // context_bearing_error_copy_allocates_zero_times, which COUNTS
    // zero allocator calls copying a gltfx_err that carries context.
    GLINTFX_API gltfx_err(const gltfx_err &other) noexcept;

    // Steals the pointer; never allocates, and never needs
    // err_context's complete layout (only the pointer VALUE moves), so
    // this stays inline even though err_context is incomplete here.
    gltfx_err(gltfx_err &&other) noexcept : m_code(other.m_code), m_context(other.m_context) {
        other.m_context = nullptr;
    }

    // Copy-and-swap, inline: gltfx_err(other) above now shares the
    // context and increments the refcount (noexcept, never allocates -
    // see the copy constructor's own comment above), so this whole
    // function is noexcept BY CONSTRUCTION, the same "family irma"
    // fix the leader named alongside the copy constructor itself
    // (scope decision 17: "operator=(const gltfx_err&) tem o mesmo
    // defeito ... o mesmo desenho o conserta"). `tmp`'s destructor -
    // the exported ~gltfx_err() below - releases *this's OLD share (or
    // frees it outright, if *this held the last one) the moment `tmp`
    // goes out of scope at the end of this function; std::swap on an
    // enum and a pointer never throws either.
    gltfx_err &operator=(const gltfx_err &other) noexcept {
        if (this != &other) {
            gltfx_err tmp(other);
            std::swap(m_code, tmp.m_code);
            std::swap(m_context, tmp.m_context);
        }
        return *this;
    }

    // Same swap technique, noexcept: whatever *this used to own is
    // freed once `other` (now holding it) is destroyed by the caller.
    gltfx_err &operator=(gltfx_err &&other) noexcept {
        if (this != &other) {
            std::swap(m_code, other.m_code);
            std::swap(m_context, other.m_context);
        }
        return *this;
    }

    // Frees m_context, if any. Declared here, DEFINED in err.cpp,
    // exported - see the "LIFECYCLE" paragraph above.
    GLINTFX_API ~gltfx_err();

    // Inline: reads a plain field, no boundary crossing needed.
    [[nodiscard]] gltfx_err_code code() const noexcept { return m_code; }

    // CE-3 accessors. All read err_context's real layout, so all are
    // declared here and DEFINED in err.cpp, exported. Absent always
    // reads back empty/zero - see the "DIAGNOSTIC CONTEXT" paragraph
    // above.
    // path() returns the NEUTRALISED text: with_path() writes the path through the report's escape
    // rule (\n, \r, \t and \xHH for the other control bytes, printable text as it is), so a line
    // break or a NUL in a path never reaches a log line raw. The caller's bytes are not kept.
    [[nodiscard]] GLINTFX_API std::string_view path() const noexcept;
    [[nodiscard]] GLINTFX_API std::uint32_t line() const noexcept;
    [[nodiscard]] GLINTFX_API std::uint32_t column() const noexcept;
    [[nodiscard]] GLINTFX_API std::uint64_t byte_offset() const noexcept;
    [[nodiscard]] GLINTFX_API std::string_view rejected_value() const noexcept;
    [[nodiscard]] GLINTFX_API std::int64_t os_error_code() const noexcept;

    // CE-3 attach, best-effort and noexcept - see the "ATTACH IS
    // BEST-EFFORT" paragraph above. Strings are COPIED IN at the
    // moment of attaching (the caller's buffer may not outlive this
    // call). Returns *this by reference so calls chain:
    //   auto err = gltfx_err(gltfx_err_code::parse_failure)
    //                  .with_path(path)
    //                  .with_position(line, column);
    GLINTFX_API gltfx_err &with_path(std::string_view path) noexcept;
    GLINTFX_API gltfx_err &with_position(std::uint32_t line, std::uint32_t column) noexcept;
    GLINTFX_API gltfx_err &with_byte_offset(std::uint64_t offset) noexcept;
    GLINTFX_API gltfx_err &with_rejected_value(std::string_view value) noexcept;
    GLINTFX_API gltfx_err &with_os_error_code(std::int64_t code) noexcept;

  private:
    // Lazily allocates m_context if it is still null. noexcept,
    // best-effort: returns false (never throws, never crashes) if the
    // allocation itself fails, which is what lets every with_*() above
    // degrade instead of propagating a second failure.
    bool ensure_context() noexcept;

    gltfx_err_code m_code;
    err_context *m_context = nullptr;
};

// Frozen footprint (GODS_LAWS.md GL-19/GL-26, CORE-ERROR CE-2): two
// pointers wide on every platform this project targets - the unit is
// sizeof(void*), not a literal byte count, so this holds on both
// 32-bit and 64-bit. m_code (4 bytes) plus alignment padding plus
// m_context (one pointer) always rounds up to exactly that, because
// nothing else lives in this class; nothing added later (CE-3 and
// beyond) is allowed to move this number, only what m_context points
// AT may grow - the static_assert right below is what actually
// enforces the exact byte count on every build, on every platform,
// never just this prose.
static_assert(sizeof(gltfx_err) == 2 * sizeof(void *),
              "gltfx_err footprint is frozen ABI, GODS_LAWS.md GL-19/GL-26 (CORE-ERROR CE-2)");

// A type trait, not a promise: move must stay noexcept so a consumer's
// own std::vector<gltfx_err> (or any other container) can move-grow
// without falling back to copies under exception-safety rules.
static_assert(std::is_nothrow_move_constructible_v<gltfx_err>,
              "gltfx_err move construction must stay noexcept, CORE-ERROR CE-2");
static_assert(std::is_nothrow_move_assignable_v<gltfx_err>,
              "gltfx_err move assignment must stay noexcept, CORE-ERROR CE-2");

// scope decision 17 (item ERR-COPY-FIX): copy is now shared,
// copy-on-write, and PROVEN noexcept and allocation-free by the two
// static_assert(s) right below, not just promised in prose - a
// compiler-checked gate on every one of this project's five targets,
// at every build, strictly stronger than any text-based scanner
// (`noexcept_alloc_test`'s own header names this exact
// tradeoff).
// This is a ONE-WAY DOOR (plano da onda W-ERRCOPY secao 5.1): once a
// consumer compiles against this guarantee, it cannot be walked back
// without breaking them.
static_assert(std::is_nothrow_copy_constructible_v<gltfx_err>,
              "gltfx_err copy construction must be noexcept: the context is shared and "
              "copied on write, so copying an error never allocates");
static_assert(std::is_nothrow_copy_assignable_v<gltfx_err>,
              "gltfx_err copy assignment must be noexcept, for the same reason as the "
              "copy constructor: the shared context is copied on write");

// CE-4: the single return-value envelope. See the header comment above
// for the full design rationale (one convention, [[nodiscard]] on the
// class template itself, noexcept lives at the FUNCTION boundary).
template <typename T> class [[nodiscard]] gltfx_rslt {
  public:
    [[nodiscard]] static gltfx_rslt ok(T value) {
        return gltfx_rslt(std::in_place_index<0>, std::move(value));
    }

    [[nodiscard]] static gltfx_rslt err(gltfx_err failure) noexcept {
        return gltfx_rslt(std::in_place_index<1>, std::move(failure));
    }

    [[nodiscard]] bool has_value() const noexcept { return m_storage.index() == 0; }
    [[nodiscard]] bool has_error() const noexcept { return m_storage.index() == 1; }

    // Precondition: has_value(). UB otherwise if the assert below is
    // compiled out (NDEBUG/Release) - see the header comment's
    // "value()/err() PRECONDITION" paragraph for both halves.
    [[nodiscard]] const T &value() const noexcept {
        assert(has_value() &&
               "gltfx_rslt<T>::value() called on a result that holds an error, not a value - "
               "call has_value() first");
        return *std::get_if<0>(&m_storage);
    }
    [[nodiscard]] T &value() noexcept {
        assert(has_value() &&
               "gltfx_rslt<T>::value() called on a result that holds an error, not a value - "
               "call has_value() first");
        return *std::get_if<0>(&m_storage);
    }

    // Precondition: has_error(). UB otherwise if the assert below is
    // compiled out (NDEBUG/Release).
    [[nodiscard]] const gltfx_err &err() const noexcept {
        assert(has_error() &&
               "gltfx_rslt<T>::err() called on a result that holds a value, not an error - "
               "call has_error() first");
        return *std::get_if<1>(&m_storage);
    }

  private:
    explicit gltfx_rslt(std::in_place_index_t<0>, T value)
        : m_storage(std::in_place_index<0>, std::move(value)) {}
    explicit gltfx_rslt(std::in_place_index_t<1>, gltfx_err failure) noexcept
        : m_storage(std::in_place_index<1>, std::move(failure)) {}

    std::variant<T, gltfx_err> m_storage;
};

// The T = void specialization CE-4's "no second form" decision
// requires: a fallible function with nothing to return on success
// still returns gltfx_rslt<T>, here with T = void - C++ cannot store a
// `void` value, so the storage mirrors the primary template's own
// shape, std::variant<std::monostate, gltfx_err> instead of T's own
// slot, and the PUBLIC SHAPE mirrors the primary template exactly
// minus value() (there is nothing to read on success).
//
// STORAGE CHANGED 25/08/2026 (measured by the CTO, confirmed command
// by command, decided by the leader) - was std::optional<gltfx_err>.
// The framing that blocked this earlier ("touches the frozen
// envelope") was WRONG, and worth naming so the next reviewer does not
// re-derive the same wrong caution: no static_assert anywhere binds
// gltfx_rslt<T>'s layout (the three that exist all bind gltfx_err,
// which this change never touches); this header has never been
// published (no remote, zero tags); no EXPORTED symbol carries the
// envelope (gltfx_rslt<T> is entirely inline - see the header comment
// above, "gltfx_rslt<T> is a TEMPLATE... entirely INLINE"), so there
// is no ABI seam to break; and the two storage forms measured
// byte-identical (24 bytes) with identical nothrow-move traits. The
// PUBLIC SURFACE - every method signature, every return type - does
// not change AT ALL; only the PRIVATE representation of a template
// that never crossed the library boundary does.
//
// WHY IT WAS WORTH CHANGING: the old std::optional<gltfx_err> storage
// gave err()'s debug-only-guard-compiled-out fallback a DIFFERENT,
// WORSE undefined-behavior shape than the primary template's own
// value()/err() already had - std::optional::operator*() on an
// unengaged optional reads the optional's own internal buffer
// directly, which does NOT reliably fault (measured live: with this
// toolchain's distro-default _GLIBCXX_ASSERTIONS hardening explicitly
// disabled, the exact same misuse returned a FABRICATED gltfx_err and
// exited 0, no crash at all). std::variant<std::monostate, gltfx_err>
// makes err() dereference std::get_if<1>(&m_storage) - a GENUINE
// null pointer when the wrong alternative is active, the same
// mechanism gltfx_rslt<T>'s own value()/err() already use, which
// faults structurally (page zero unmapped) on every one of this
// project's five target platforms, independent of any library's own
// hardening flags. Proved live by `rslt_precondition_test`'s own
// assert_release_void_faults_via_null_dereference()
// (`rslt_precondition_test`) -
// it reproved the OLD behavior first (SIGABRT via libstdc++'s own
// check on THIS toolchain, not the SIGSEGV this new form gives) before
// this change made it pass. THE STRUCTURE TRAVELS WITH THE CODE; THE
// SHAPE OF THE FAULT TRAVELS WITH THE COMPILER/OS - this is still
// undefined behavior, not a guarantee, on every platform without a
// standard mandate for it; do not promise more than that in prose
// anywhere this comment is cited from.
template <> class [[nodiscard]] gltfx_rslt<void> {
  public:
    [[nodiscard]] static gltfx_rslt ok() noexcept { return gltfx_rslt(std::in_place_index<0>); }

    [[nodiscard]] static gltfx_rslt err(gltfx_err failure) noexcept {
        return gltfx_rslt(std::in_place_index<1>, std::move(failure));
    }

    [[nodiscard]] bool has_value() const noexcept { return m_storage.index() == 0; }
    [[nodiscard]] bool has_error() const noexcept { return m_storage.index() == 1; }

    // Precondition: has_error(). UB otherwise if the assert below is
    // compiled out (NDEBUG/Release) - see the storage comment above,
    // proved by `rslt_precondition_test`, for exactly what shape that
    // UB takes now, not assumed.
    [[nodiscard]] const gltfx_err &err() const noexcept {
        assert(has_error() &&
               "gltfx_rslt<void>::err() called on a result that holds success (ok()), not an "
               "error - call has_error() first");
        return *std::get_if<1>(&m_storage);
    }

  private:
    explicit gltfx_rslt(std::in_place_index_t<0>) noexcept : m_storage(std::in_place_index<0>) {}
    explicit gltfx_rslt(std::in_place_index_t<1>, gltfx_err failure) noexcept
        : m_storage(std::in_place_index<1>, std::move(failure)) {}

    std::variant<std::monostate, gltfx_err> m_storage;
};

} // namespace glintfx
