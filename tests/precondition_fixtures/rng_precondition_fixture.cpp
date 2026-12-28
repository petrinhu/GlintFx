// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>

#if defined(__linux__)
#include <sys/prctl.h>
#endif

#include <glintfx/core/rng.hpp>

// rng_precondition_fixture.cpp - RNG-DIST: the debug-only preconditions of the distributions of
// core/rng.hpp, one case per argv[1], driven by tests/tools/check_rng_precondition.py. Built
// without NDEBUG, a violating case stops at the assert() of the header. Built with NDEBUG, the
// same call returns the value the header names and the process exits 0. The case `live` makes
// valid calls only: it must exit 0 in both builds, so a stop in another case cannot be the fixture
// dying for an unrelated reason.

namespace {

// The process dies on purpose in the debug build; no core dump for the crash pipeline to pick up
// (see precondition_fixture.cpp for why RLIMIT_CORE is not enough).
void suppress_core_dump_for_intentional_crash() {
#if defined(__linux__)
    (void)prctl(PR_SET_DUMPABLE, 0);
#endif
}

int report(bool as_promised) {
    if (as_promised) {
        return 0;
    }
    std::printf("UNEXPECTED: the value is not the one the header names for this violation\n");
    return 1;
}

// -1 when the name is not a case of this group.
int below_cases(const char *name, glintfx::gltfx_pcg32 &pcg, glintfx::gltfx_xoshiro256ss &xoshiro) {
    if (std::strcmp(name, "u32_below_zero") == 0) {
        return report(glintfx::gltfx_rng_u32_below(pcg, 0u) == 0u);
    }
    if (std::strcmp(name, "u32_below_zero_xoshiro") == 0) {
        return report(glintfx::gltfx_rng_u32_below(xoshiro, 0u) == 0u);
    }
    if (std::strcmp(name, "u64_below_zero") == 0) {
        return report(glintfx::gltfx_rng_u64_below(xoshiro, 0u) == 0u);
    }
    if (std::strcmp(name, "u64_below_zero_pcg") == 0) {
        return report(glintfx::gltfx_rng_u64_below(pcg, 0u) == 0u);
    }
    return -1;
}

int bernoulli_cases(const char *name, glintfx::gltfx_pcg32 &pcg,
                    glintfx::gltfx_xoshiro256ss &xoshiro) {
    const float nan = std::numeric_limits<float>::quiet_NaN();
    if (std::strcmp(name, "bernoulli_nan") == 0) {
        return report(!glintfx::gltfx_rng_bernoulli(pcg, nan));
    }
    if (std::strcmp(name, "bernoulli_above_one") == 0) {
        return report(glintfx::gltfx_rng_bernoulli(pcg, 2.0F));
    }
    if (std::strcmp(name, "bernoulli_below_zero") == 0) {
        return report(!glintfx::gltfx_rng_bernoulli(pcg, -1.0F));
    }
    if (std::strcmp(name, "bernoulli_nan_xoshiro") == 0) {
        return report(!glintfx::gltfx_rng_bernoulli(xoshiro, nan));
    }
    if (std::strcmp(name, "bernoulli_above_one_xoshiro") == 0) {
        return report(glintfx::gltfx_rng_bernoulli(xoshiro, 2.0F));
    }
    if (std::strcmp(name, "bernoulli_below_zero_xoshiro") == 0) {
        return report(!glintfx::gltfx_rng_bernoulli(xoshiro, -1.0F));
    }
    return -1;
}

// With NDEBUG a reversed interval returns low.
int reversed_cases(const char *name, glintfx::gltfx_pcg32 &pcg,
                   glintfx::gltfx_xoshiro256ss &xoshiro) {
    if (std::strcmp(name, "i32_between_reversed_pcg") == 0) {
        return report(glintfx::gltfx_rng_i32_between(pcg, 5, 2) == 5);
    }
    if (std::strcmp(name, "i32_between_reversed_xoshiro") == 0) {
        return report(glintfx::gltfx_rng_i32_between(xoshiro, 5, 2) == 5);
    }
    if (std::strcmp(name, "i64_between_reversed_pcg") == 0) {
        return report(glintfx::gltfx_rng_i64_between(pcg, 5, 2) == 5);
    }
    if (std::strcmp(name, "i64_between_reversed_xoshiro") == 0) {
        return report(glintfx::gltfx_rng_i64_between(xoshiro, 5, 2) == 5);
    }
    return -1;
}

// With NDEBUG an interval emptied by the excluded ends returns low too.
int empty_cases(const char *name, glintfx::gltfx_pcg32 &pcg, glintfx::gltfx_xoshiro256ss &xoshiro) {
    using glintfx::gltfx_rng_bounds;
    if (std::strcmp(name, "i32_between_empty_exclude_high_pcg") == 0) {
        return report(glintfx::gltfx_rng_i32_between(pcg, 3, 3, gltfx_rng_bounds::exclude_high) ==
                      3);
    }
    if (std::strcmp(name, "i32_between_empty_exclude_low_pcg") == 0) {
        return report(glintfx::gltfx_rng_i32_between(pcg, 3, 3, gltfx_rng_bounds::exclude_low) ==
                      3);
    }
    if (std::strcmp(name, "i32_between_empty_exclude_both_pcg") == 0) {
        return report(glintfx::gltfx_rng_i32_between(pcg, 3, 4, gltfx_rng_bounds::exclude_both) ==
                      3);
    }
    if (std::strcmp(name, "i64_between_empty_exclude_both_xoshiro") == 0) {
        return report(
            glintfx::gltfx_rng_i64_between(xoshiro, 3, 4, gltfx_rng_bounds::exclude_both) == 3);
    }
    return -1;
}

// With NDEBUG a value outside the enumeration counts as include_both.
int bad_bounds_case(const char *name, glintfx::gltfx_pcg32 &pcg) {
    if (std::strcmp(name, "i32_between_bad_bounds_pcg") != 0) {
        return -1;
    }
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: the violation itself.
    const auto bad = static_cast<glintfx::gltfx_rng_bounds>(7);
    const std::int32_t value = glintfx::gltfx_rng_i32_between(pcg, 2, 4, bad);
    return report(value >= 2 && value <= 4);
}

// One valid call of each guarded function.
bool live_calls_hold(glintfx::gltfx_pcg32 &pcg, glintfx::gltfx_xoshiro256ss &xoshiro) {
    const bool below = glintfx::gltfx_rng_u32_below(pcg, 1u) == 0u &&
                       glintfx::gltfx_rng_u32_below(xoshiro, 1u) == 0u &&
                       glintfx::gltfx_rng_u64_below(pcg, 1u) == 0u &&
                       glintfx::gltfx_rng_u64_below(xoshiro, 1u) == 0u;
    const bool chance =
        !glintfx::gltfx_rng_bernoulli(pcg, 0.0F) && glintfx::gltfx_rng_bernoulli(pcg, 1.0F) &&
        !glintfx::gltfx_rng_bernoulli(xoshiro, 0.0F) && glintfx::gltfx_rng_bernoulli(xoshiro, 1.0F);
    const bool between = glintfx::gltfx_rng_i32_between(pcg, 1, 1) == 1 &&
                         glintfx::gltfx_rng_i32_between(xoshiro, 1, 1) == 1 &&
                         glintfx::gltfx_rng_i64_between(pcg, 1, 1) == 1 &&
                         glintfx::gltfx_rng_i64_between(xoshiro, 1, 1) == 1;
    return below && chance && between;
}

int violation_case(const char *name, glintfx::gltfx_pcg32 &pcg,
                   glintfx::gltfx_xoshiro256ss &xoshiro) {
    int result = below_cases(name, pcg, xoshiro);
    if (result < 0) {
        result = bernoulli_cases(name, pcg, xoshiro);
    }
    if (result < 0) {
        result = reversed_cases(name, pcg, xoshiro);
    }
    if (result < 0) {
        result = empty_cases(name, pcg, xoshiro);
    }
    return result < 0 ? bad_bounds_case(name, pcg) : result;
}

int run_case(const char *name) {
    glintfx::gltfx_pcg32 pcg = glintfx::gltfx_pcg32_seeded(42u, 54u);
    glintfx::gltfx_xoshiro256ss xoshiro = glintfx::gltfx_xoshiro256ss_seeded(42u);
    if (std::strcmp(name, "live") == 0) {
        return report(live_calls_hold(pcg, xoshiro));
    }
    const int result = violation_case(name, pcg, xoshiro);
    if (result < 0) {
        std::fprintf(stderr, "rng_precondition_fixture: unknown case '%s'\n", name);
        return 2;
    }
    return result;
}

} // namespace

int main(int argc, char **argv) {
    suppress_core_dump_for_intentional_crash();
    if (argc != 2) {
        std::fprintf(stderr, "usage: rng_precondition_fixture <case>\n");
        return 2;
    }
    return run_case(argv[1]);
}
