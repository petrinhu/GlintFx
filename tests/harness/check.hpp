// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdio>
#include <format>
#include <string>
#include <string_view>
#include <type_traits>

// check.hpp - assertions of the in-house harness (FUND-1).
//
// CASE-FATAL SINCE QA-HARNESS-ABORT (27/08/2026) - this REPLACES an
// earlier "never unwind, only count" design that crashed the whole
// process, by signal, five separate times in one day. GLINTFX_CHECK
// records the failure (record_check_failure() below prints WHERE and
// WHAT), THEN throws case_check_failed to unwind the current case
// immediately.
//
// WHY: a case that writes "assert precondition P holds, THEN act as
// if it does" - e.g. GLINTFX_CHECK(r.has_error());
// GLINTFX_CHECK(r.err().code() == ...); - is not being careless. It
// is following the SAME precondition convention core/err.hpp's own
// gltfx_rslt<T>::value()/err() document for their callers: calling
// err() when has_value() is true is UNDEFINED BEHAVIOR, guarded only
// by an assert() that the RELEASE build (the only build
// tools/preci.sh's gates ever run, ESCOPO.md SS2) compiles OUT. Under
// the OLD "never unwind" design, a failing GLINTFX_CHECK(r.has_error())
// did not stop the case: execution walked straight into the next
// line's now-unguarded err(), which dereferenced a null
// std::get_if<...>(&m_storage) and the process died by signal
// (SIGSEGV) - no [FAIL] line, no failure count, nothing but a crash
// that looked, from the outside, like the harness itself was broken.
//
// WHAT THIS PRESERVES: case_check_failed unwinds ONLY the one case
// that threw it - harness_main.cpp's run_single_case() catches it (and
// any OTHER exception a case body lets escape) right there and moves
// on to the next case, so the suite-wide property this harness exists
// to give - see every case's own PASS/FAIL in one run, never stop the
// whole suite at the first red - is UNCHANGED. A second, unrelated
// GLINTFX_CHECK failure in a DIFFERENT case is still reported on its
// own, independently.
//
// WHAT THIS COSTS, NAMED SO NOBODY REDISCOVERS IT BY SURPRISE: a case
// that piles up SEVERAL independent GLINTFX_CHECK calls in a row (four
// field comparisons, or a loop asserting the same shape over many
// items) used to report every failing one in a single run; now the
// FIRST failure in that case stops the rest of ITS OWN body - a second
// failing check three lines later in the SAME case never gets a
// chance to run. Accepted on purpose: a case that only ever fails
// harmlessly-independent checks pays a strictly cheaper cost (rerun,
// see the next one) than a case that ever crashes the process pays
// (Section "GL-40" of GODS_LAWS.md: a portal/gate that dies instead of
// reporting is worse than one that is merely less convenient).

namespace glintfx::test {

// Thrown by GLINTFX_CHECK on failure, to unwind ONLY the current test
// case. Deliberately NOT derived from std::exception: this is a
// control-flow signal internal to this harness, not a runtime error a
// caller might reasonably want to inspect or recover from by catching
// std::exception - keeping it a distinct type means a future
// std::exception-catching helper elsewhere in a test file cannot
// swallow it by accident and mask the very failure it exists to
// report.
struct case_check_failed {};

void record_check_failure(std::string_view file, int line, std::string_view expr);
[[nodiscard]] int failure_count();
void reset_failure_count();

// Test hooks for the harness's own cases (harness_check_eq_values_test.cpp). The sink is where
// record_check_failure() prints; nullptr silences it. Default: stderr. last_check_failure() is the
// whole line the most recent failure recorded, kept so a case can inspect it without a pipe.
void set_check_sink(std::FILE *sink);
[[nodiscard]] std::string_view last_check_failure();

// Printed in place of a value whose type has no std::formatter (or whose formatter throws).
inline constexpr std::string_view k_unprintable_value = "<unprintable>";

// Invariant guard called from the catch clause that unwinds
// case_check_failed (harness_main.cpp's invoke_case_body): the whole
// contract GLINTFX_CHECK promises is "record, THEN throw" - a
// case_check_failed should therefore never reach that catch clause
// with failure_count() still at zero. Assuming that silently (an
// empty catch body) is exactly what clang-tidy's bugprone-empty-catch
// reproved, and for a real reason, not just style: if the assumption
// were ever wrong (a case body throws case_check_failed directly,
// bypassing GLINTFX_CHECK, or a future edit to the macro reorders
// record/throw), invoke_case_body's caller would read failure_count()
// == 0 after a case that just unwound via an exception and report it
// as PASS - a silently wrong verdict, worse than the CASE-FATAL crash
// this whole design change exists to replace (see this file's own
// header comment). This function checks the invariant instead of
// assuming it: a no-op when it already holds, and a recorded failure
// (so the case is correctly reported as FAIL) when it does not.
void ensure_check_failure_was_recorded();

// Text of one operand for a failing GLINTFX_CHECK_EQ. Never throws: a type without a usable
// formatter (enum class included) gets the marker, and so does a formatter that throws.
template <class T> [[nodiscard]] std::string check_value_text(const T &value) {
    if constexpr (std::formattable<T, char> && !std::is_enum_v<T>) {
        try {
            return std::format("{}", value);
        } catch (...) {
            return std::string(k_unprintable_value);
        }
    } else {
        return std::string(k_unprintable_value);
    }
}

// Records a failed GLINTFX_CHECK_EQ with both values. Defined in check.cpp.
void record_check_eq_failure_text(std::string_view file, int line, std::string_view expr,
                                  const std::string &lhs_text, const std::string &rhs_text);

// Binds one operand of GLINTFX_CHECK_EQ. A class-type operand comes back as a reference when it is
// an lvalue and by value (a move) when it is an rvalue, so the macro's auto&& binding never
// dangles. A scalar operand is copied, lvalue or rvalue: a bit-field lvalue cannot bind to any
// reference (GCC picks the T&& overload for it and then fails), and a scalar's copy is free and
// compares by value exactly as the operand did. Limit: a class-type rvalue operand must be movable,
// since it is returned by value (move-only types are fine; a non-movable prvalue is not accepted).
template <class T>
    requires(!std::is_scalar_v<std::remove_cvref_t<T>>)
constexpr T check_operand(T &&value) {
    return static_cast<T &&>(value);
}

template <class T>
    requires std::is_scalar_v<T>
constexpr std::remove_cv_t<T> check_operand(const T &value) {
    return value;
}

// Re-forwards a bound operand to the comparison with the category it was bound with: an lvalue
// stays an lvalue, an rvalue stays an rvalue (what an operator== with a && qualifier needs).
template <class T> constexpr T &&check_forward(std::remove_reference_t<T> &value) noexcept {
    return static_cast<T &&>(value);
}

template <class A, class B>
void record_check_eq_values(std::string_view file, int line, std::string_view expr, const A &lhs,
                            const B &rhs) {
    record_check_eq_failure_text(file, line, expr, check_value_text(lhs), check_value_text(rhs));
}

} // namespace glintfx::test

// NOLINTBEGIN(bugprone-std-exception-baseclass) reason: harness signal by design, see above
#define GLINTFX_CHECK(cond)                                                                        \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            ::glintfx::test::record_check_failure(__FILE__, __LINE__, #cond);                      \
            throw ::glintfx::test::case_check_failed{};                                            \
        }                                                                                          \
    } while (false)

// Each operand is evaluated ONCE, then compared with its value category kept (an rvalue reaches
// an operator== with a && qualifier as an rvalue); on failure both values are printed next to the
// expression (file:line: failed: (a) == (b) [lhs = .., rhs = ..]).
#define GLINTFX_CHECK_EQ(a, b)                                                                     \
    do {                                                                                           \
        auto &&glintfx_check_lhs = ::glintfx::test::check_operand((a));                            \
        auto &&glintfx_check_rhs = ::glintfx::test::check_operand((b));                            \
        if (!(::glintfx::test::check_forward<decltype(glintfx_check_lhs)>(glintfx_check_lhs) ==    \
              ::glintfx::test::check_forward<decltype(glintfx_check_rhs)>(glintfx_check_rhs))) {   \
            ::glintfx::test::record_check_eq_values(__FILE__, __LINE__, "(" #a ") == (" #b ")",    \
                                                    glintfx_check_lhs, glintfx_check_rhs);         \
            throw ::glintfx::test::case_check_failed{};                                            \
        }                                                                                          \
    } while (false)
// NOLINTEND(bugprone-std-exception-baseclass) reason: same region
