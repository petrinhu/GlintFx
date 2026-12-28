// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "test_registry.hpp"

namespace glintfx::test {

namespace {

std::vector<Case> &mutable_cases() {
    static std::vector<Case> cases;
    return cases;
}

shard_spec &mutable_shard() {
    static shard_spec spec;
    return spec;
}

} // namespace

void set_shard(shard_spec spec) { mutable_shard() = spec; }

shard_spec current_shard() { return mutable_shard(); }

// cppcheck-suppress passedByValue ; reason: Case is trivially copyable
// (string_view + function pointer); clang-tidy's performance-move-const-arg
// independently confirms std::move(c) here would be a no-op, not a real win.
void register_case(Case c) { mutable_cases().push_back(c); }

const std::vector<Case> &all_cases() { return mutable_cases(); }

CaseRegistrar::CaseRegistrar(std::string_view name, void (*fn)()) { register_case(Case{name, fn}); }

} // namespace glintfx::test
