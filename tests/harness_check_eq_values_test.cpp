// SPDX-License-Identifier: AGPL-3.0-or-later
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

#include <cstdint>
#include <format>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

// harness_check_eq_values_test.cpp - proves GLINTFX_CHECK_EQ (harness/check.hpp) prints the two
// values it compared, next to file:line, when it fails (TODO.md CHECK-EQ-VALUES).
//
// WHY: GLINTFX_CHECK_EQ used to be GLINTFX_CHECK((a) == (b)), which records only the expression
// text. A red comparison then said "failed: (a) == (b)" and nothing about what a and b were.
//
// HOW THE CASES OBSERVE A FAILURE WITHOUT PRINTING IT: each failing comparison runs inside
// run_expecting_failure(), which mutes the sink, catches the case_check_failed unwind and reads
// the line the harness recorded (last_check_failure()). The counter is reset and the sink
// restored before any assertion, so the probe never forges this case's own PASS/FAIL.

namespace {

// No operator<<, no std::formatter: must still compile and print the marker.
enum class opaque_code : unsigned char { alpha, beta };

struct opaque_point {
    int x = 0;
    bool operator==(const opaque_point &) const = default;
};

// Has a formatter, but the formatter throws: the failure path must not let that escape.
struct throwing_value {
    bool operator==(const throwing_value &) const { return false; }
};

// "[lhs = <marker>, rhs = <marker>]": the text a failing comparison of two unprintable values
// records.
std::string unprintable_pair() {
    const std::string marker(glintfx::test::k_unprintable_value);
    return std::format("[lhs = {0}, rhs = {0}]", marker);
}

struct recorded_failure {
    bool threw = false;
    int count = 0;
    std::string line;
};

template <class Body> recorded_failure run_expecting_failure(Body body) {
    glintfx::test::set_check_sink(nullptr);
    glintfx::test::reset_failure_count();
    recorded_failure out;
    try {
        body();
    } catch (const glintfx::test::case_check_failed &) {
        out.threw = true;
    }
    out.count = glintfx::test::failure_count();
    out.line = std::string(glintfx::test::last_check_failure());
    glintfx::test::reset_failure_count();
    glintfx::test::set_check_sink(stderr);
    return out;
}

} // namespace

template <> struct std::formatter<throwing_value> {
    constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); }
    template <class Context>
    auto format(const throwing_value &, Context &) const -> typename Context::iterator {
        throw std::format_error("refused on purpose by harness_check_eq_values_test");
    }
};

// Guard against a vacuous case: if std::formattable were false here, the throwing formatter would
// never run and the case below would pass without touching the path it names.
static_assert(std::formattable<throwing_value, char>,
              "throwing_value must be formattable, or the no-escape case proves nothing");

// An enum class WITH a formatter: the harness still prints the marker for it, by rule (the enum
// gate in check_value_text), so the gate itself is what this case proves.
namespace {
enum class formatted_code : std::uint8_t { one, two };
} // namespace

template <> struct std::formatter<formatted_code> {
    constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); }
    template <class Context>
    auto format(formatted_code, Context &ctx) const -> typename Context::iterator {
        return std::format_to(ctx.out(), "formatted-code");
    }
};

static_assert(std::formattable<formatted_code, char>,
              "formatted_code must be formattable, or the enum-gate case proves nothing");

GLINTFX_TEST(check_eq_failure_prints_both_values_expression_and_file_line) {
    const int at = __LINE__ + 1;
    const recorded_failure r = run_expecting_failure([] { GLINTFX_CHECK_EQ(41 + 0, 42 + 0); });

    GLINTFX_CHECK(r.threw);
    GLINTFX_CHECK(r.count == 1);
    const std::string prefix = std::string(__FILE__) + ":" + std::to_string(at) + ": failed: ";
    GLINTFX_CHECK(r.line.starts_with(prefix));
    GLINTFX_CHECK(r.line.find("(41 + 0) == (42 + 0)") != std::string::npos);
    GLINTFX_CHECK(r.line.find("[lhs = 41, rhs = 42]") != std::string::npos);
}

GLINTFX_TEST(check_eq_prints_string_operands_by_value) {
    const recorded_failure r =
        run_expecting_failure([] { GLINTFX_CHECK_EQ(std::string("abc"), std::string("abd")); });

    GLINTFX_CHECK(r.threw);
    GLINTFX_CHECK(r.line.find("[lhs = abc, rhs = abd]") != std::string::npos);
}

GLINTFX_TEST(check_eq_evaluates_each_operand_exactly_once) {
    int left_calls = 0;
    int right_calls = 0;
    const auto left = [&left_calls] {
        ++left_calls;
        return 7;
    };
    const auto right = [&right_calls] {
        ++right_calls;
        return 7;
    };
    GLINTFX_CHECK_EQ(left(), right());
    GLINTFX_CHECK(left_calls == 1);
    GLINTFX_CHECK(right_calls == 1);

    // The same once-only rule must hold on the failing path, where the values are also printed.
    left_calls = 0;
    right_calls = 0;
    const auto other_right = [&right_calls] {
        ++right_calls;
        return 8;
    };
    const recorded_failure r =
        run_expecting_failure([&] { GLINTFX_CHECK_EQ(left(), other_right()); });
    GLINTFX_CHECK(r.threw);
    GLINTFX_CHECK(left_calls == 1);
    GLINTFX_CHECK(right_calls == 1);
    GLINTFX_CHECK(r.line.find("[lhs = 7, rhs = 8]") != std::string::npos);
}

GLINTFX_TEST(check_eq_compiles_and_marks_types_without_a_formatter) {
    GLINTFX_CHECK_EQ(opaque_code::alpha, opaque_code::alpha);
    GLINTFX_CHECK_EQ(opaque_point{3}, opaque_point{3});

    const recorded_failure e =
        run_expecting_failure([] { GLINTFX_CHECK_EQ(opaque_code::alpha, opaque_code::beta); });
    GLINTFX_CHECK(e.threw);
    GLINTFX_CHECK(e.line.find(unprintable_pair()) != std::string::npos);

    const recorded_failure p =
        run_expecting_failure([] { GLINTFX_CHECK_EQ(opaque_point{3}, opaque_point{4}); });
    GLINTFX_CHECK(p.threw);
    GLINTFX_CHECK(p.line.find(unprintable_pair()) != std::string::npos);
}

GLINTFX_TEST(check_eq_marks_an_enum_class_even_when_it_has_a_formatter) {
    const recorded_failure r =
        run_expecting_failure([] { GLINTFX_CHECK_EQ(formatted_code::one, formatted_code::two); });
    GLINTFX_CHECK(r.threw);
    GLINTFX_CHECK(r.line.find(unprintable_pair()) != std::string::npos);
    GLINTFX_CHECK(r.line.find("formatted-code") == std::string::npos);
}

GLINTFX_TEST(check_eq_failure_path_never_lets_a_formatter_exception_escape) {
    bool escaped = false;
    recorded_failure r;
    try {
        r = run_expecting_failure([] { GLINTFX_CHECK_EQ(throwing_value{}, throwing_value{}); });
    } catch (const std::exception &) {
        escaped = true;
    }
    GLINTFX_CHECK(!escaped);
    GLINTFX_CHECK(r.threw);
    GLINTFX_CHECK(r.count == 1);
    GLINTFX_CHECK(r.line.find(unprintable_pair()) != std::string::npos);
}

// Round 2 (CHECK-EQ-VALUES): the operands of GLINTFX_CHECK_EQ must accept what the old
// GLINTFX_CHECK((a) == (b)) accepted. Two shapes broke the first version: a bit-field lvalue
// (no reference can bind to it) and an operator== with a ref-qualifier (&& needs an rvalue).

namespace {

struct bit_holder {
    unsigned a : 3;
    int b : 4;
};

// The right operand is another type on purpose: with the same type on both sides, C++20 rewrites
// `rhs == lhs` into the && member and warns that the candidates are ambiguous
// (-Wambiguous-reversed- operator, an error under GLINTFX_WERROR). The && qualifier is what this
// fixture must keep covering.
struct rvalue_key {};

struct rvalue_only_eq {
    bool operator==(const rvalue_key &) && { return true; }
};

struct const_lvalue_eq {
    bool operator==(const const_lvalue_eq &) const & { return true; }
};

// Move-only: no copy constructor, so any path that copies the operand stops compiling.
struct move_only_eq {
    std::unique_ptr<int> p;
    bool operator==(const move_only_eq &o) const { return *p == *o.p; }
};

move_only_eq make_move_only(int v) { return move_only_eq{std::make_unique<int>(v)}; }

// Non-movable (move ctor deleted, copy ctor deleted): only guaranteed copy elision from a prvalue
// can build one, so the operand must reach the comparison without ever being moved or copied.
struct nonmovable_eq {
    int v = 0;
    nonmovable_eq() = default;
    explicit nonmovable_eq(int value) : v(value) {}
    nonmovable_eq(const nonmovable_eq &) = delete;
    nonmovable_eq(nonmovable_eq &&) = delete;
    bool operator==(const nonmovable_eq &o) const { return v == o.v; }
};

// Copy-only: the move ctor is deleted, so a move that overload resolution would prefer fails.
struct copy_only_eq {
    int v = 0;
    copy_only_eq() = default;
    explicit copy_only_eq(int value) : v(value) {}
    copy_only_eq(const copy_only_eq &) = default;
    copy_only_eq(copy_only_eq &&) = delete;
    bool operator==(const copy_only_eq &o) const { return v == o.v; }
};

nonmovable_eq make_nonmovable(int v) { return nonmovable_eq{v}; }
copy_only_eq make_copy_only(int v) { return copy_only_eq{v}; }

} // namespace

GLINTFX_TEST(check_eq_accepts_bit_field_operands_on_either_side) {
    bit_holder s{};
    s.a = 2;
    s.b = -3;
    GLINTFX_CHECK_EQ(s.a, 2u);
    GLINTFX_CHECK_EQ(2u, s.a);
    GLINTFX_CHECK_EQ(s.b, -3);
    GLINTFX_CHECK_EQ(-3, s.b);
    GLINTFX_CHECK_EQ(s.a, s.a);
}

GLINTFX_TEST(check_eq_prints_bit_field_values_when_it_fails) {
    bit_holder s{};
    s.a = 2;
    const recorded_failure r = run_expecting_failure([&] { GLINTFX_CHECK_EQ(s.a, 3u); });
    GLINTFX_CHECK(r.threw);
    GLINTFX_CHECK(r.count == 1);
    GLINTFX_CHECK(r.line.find("[lhs = 2, rhs = 3]") != std::string::npos);
}

GLINTFX_TEST(check_eq_accepts_an_operator_eq_with_rvalue_ref_qualifier) {
    GLINTFX_CHECK_EQ(rvalue_only_eq{}, rvalue_key{});
}

GLINTFX_TEST(check_eq_accepts_a_non_movable_prvalue_operand_on_either_side) {
    GLINTFX_CHECK_EQ(make_nonmovable(7), make_nonmovable(7));
    const nonmovable_eq fixed(8);
    GLINTFX_CHECK_EQ(fixed, make_nonmovable(8));
    GLINTFX_CHECK_EQ(make_nonmovable(9).v, 9);
}

GLINTFX_TEST(check_eq_accepts_a_copy_only_prvalue_operand_with_move_deleted) {
    GLINTFX_CHECK_EQ(make_copy_only(3), make_copy_only(3));
}

GLINTFX_TEST(check_eq_prints_a_non_movable_prvalue_pair_when_it_fails) {
    int left_calls = 0;
    const auto make_counted = [&left_calls](int v) {
        ++left_calls;
        return nonmovable_eq{v};
    };
    const recorded_failure r =
        run_expecting_failure([&] { GLINTFX_CHECK_EQ(make_counted(1), make_counted(2)); });
    GLINTFX_CHECK(r.threw);
    GLINTFX_CHECK(r.count == 1);
    GLINTFX_CHECK(left_calls == 2);
    GLINTFX_CHECK(r.line.find(unprintable_pair()) != std::string::npos);
}

GLINTFX_TEST(check_eq_accepts_an_operator_eq_with_const_lvalue_ref_qualifier) {
    const_lvalue_eq left;
    GLINTFX_CHECK_EQ(left, const_lvalue_eq{});
    GLINTFX_CHECK_EQ(const_lvalue_eq{}, left);
    GLINTFX_CHECK_EQ(const_lvalue_eq{}, const_lvalue_eq{});
}

GLINTFX_TEST(check_eq_keeps_move_only_and_const_operands_working) {
    GLINTFX_CHECK_EQ(make_move_only(7), make_move_only(7));
    const move_only_eq fixed = make_move_only(8);
    GLINTFX_CHECK_EQ(fixed, make_move_only(8));
    const int ci = 5;
    GLINTFX_CHECK_EQ(ci, 5);
    int *null_ptr = nullptr;
    GLINTFX_CHECK_EQ(null_ptr, nullptr);
}
