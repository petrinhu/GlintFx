// SPDX-License-Identifier: AGPL-3.0-or-later
#include "check.hpp"

#include <cstdio>
#include <format>
#include <print>
#include <string>
#include <utility>

namespace glintfx::test {

namespace {

int g_failure_count = 0;
std::FILE *g_sink = stderr;
std::string g_last_failure;

} // namespace

namespace {

void emit_failure(std::string &&line) {
    g_last_failure = std::move(line);
    if (g_sink != nullptr) {
        std::println(g_sink, "{}", g_last_failure);
    }
    ++g_failure_count;
}

} // namespace

void record_check_failure(std::string_view file, int line, std::string_view expr) {
    emit_failure(std::format("{}:{}: failed: {}", file, line, expr));
}

void record_check_eq_failure_text(std::string_view file, int line, std::string_view expr,
                                  const std::string &lhs_text, const std::string &rhs_text) {
    emit_failure(std::format("{}:{}: failed: {} [lhs = {}, rhs = {}]", file, line, expr, lhs_text,
                             rhs_text));
}

int failure_count() { return g_failure_count; }

void reset_failure_count() { g_failure_count = 0; }

void set_check_sink(std::FILE *sink) { g_sink = sink; }

std::string_view last_check_failure() { return g_last_failure; }

void ensure_check_failure_was_recorded() {
    if (failure_count() == 0) {
        record_check_failure(
            __FILE__, __LINE__,
            "case_check_failed reached a catch clause without record_check_failure() "
            "having run first (harness invariant violated)");
    }
}

} // namespace glintfx::test
