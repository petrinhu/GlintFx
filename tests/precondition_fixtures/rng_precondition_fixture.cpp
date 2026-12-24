// SPDX-License-Identifier: AGPL-3.0-or-later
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
// same call returns the value the header names (0, 0, false, true, false) and the process exits 0.
// The case `live` makes valid calls only: it must exit 0 in both builds, so a stop in another
// case cannot be the fixture dying for an unrelated reason.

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

int run_case(const char *name) {
    glintfx::gltfx_pcg32 pcg = glintfx::gltfx_pcg32_seeded(42u, 54u);
    glintfx::gltfx_xoshiro256ss xoshiro = glintfx::gltfx_xoshiro256ss_seeded(42u);
    if (std::strcmp(name, "u32_below_zero") == 0) {
        return report(glintfx::gltfx_rng_u32_below(pcg, 0u) == 0u);
    }
    if (std::strcmp(name, "u64_below_zero") == 0) {
        return report(glintfx::gltfx_rng_u64_below(xoshiro, 0u) == 0u);
    }
    if (std::strcmp(name, "bernoulli_nan") == 0) {
        return report(!glintfx::gltfx_rng_bernoulli(pcg, std::numeric_limits<float>::quiet_NaN()));
    }
    if (std::strcmp(name, "bernoulli_above_one") == 0) {
        return report(glintfx::gltfx_rng_bernoulli(pcg, 2.0F));
    }
    if (std::strcmp(name, "bernoulli_below_zero") == 0) {
        return report(!glintfx::gltfx_rng_bernoulli(pcg, -1.0F));
    }
    if (std::strcmp(name, "live") == 0) {
        return report(glintfx::gltfx_rng_u32_below(pcg, 1u) == 0u &&
                      glintfx::gltfx_rng_u64_below(xoshiro, 1u) == 0u &&
                      !glintfx::gltfx_rng_bernoulli(pcg, 0.0F) &&
                      glintfx::gltfx_rng_bernoulli(pcg, 1.0F));
    }
    std::fprintf(stderr, "rng_precondition_fixture: unknown case '%s'\n", name);
    return 2;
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
