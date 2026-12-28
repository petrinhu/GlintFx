// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <string_view>
#include <vector>

// test_registry.hpp - test case registry of glintfx's own harness
// (FUND-1, GODS_LAWS.md GL-07: no Catch2/GoogleTest).
//
// Each test TU declares a case with GLINTFX_TEST(name); the macro
// creates a static object whose constructor registers it in the
// global list before main() runs (the classic self-registration idiom
// via static init).

namespace glintfx::test {

struct Case {
    std::string_view name;
    void (*fn)() = nullptr;
};

void register_case(Case c);
[[nodiscard]] const std::vector<Case> &all_cases();

// A shard of a case that sweeps a universe of items (png_hostile_sweep_test). Shard `index` of
// `count` sweeps the items whose owner is `index` (owners: harness/png_sweep_shard.hpp). The
// default {0, 1} takes everything (an unsharded run).
struct shard_spec {
    std::size_t index = 0;
    std::size_t count = 1;
};

// Set once by the harness entry point from "--shard=i/N", before any case runs.
void set_shard(shard_spec spec);
[[nodiscard]] shard_spec current_shard();

struct CaseRegistrar {
    CaseRegistrar(std::string_view name, void (*fn)());
};

} // namespace glintfx::test

#define GLINTFX_TEST(name)                                                                         \
    static void glintfx_test_fn_##name();                                                          \
    namespace {                                                                                    \
    const ::glintfx::test::CaseRegistrar glintfx_test_reg_##name(#name, &glintfx_test_fn_##name);  \
    }                                                                                              \
    static void glintfx_test_fn_##name()
