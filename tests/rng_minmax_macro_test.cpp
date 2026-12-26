// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <limits>
#include <optional>
#include <ranges>
#include <span>
#include <type_traits>

// rng_minmax_macro_test.cpp - a program that includes <windows.h> without NOMINMAX before
// core/rng.hpp must still compile. <windows.h> defines the function-like macros min and max; other
// systems define the same two here, after the standard headers, so the defect is caught there too.
// Header-only on purpose (no library linked): that form compiles every body in the program.
#if defined(_WIN32)
#include <windows.h>
#else
#define max(a, b) (((a) > (b)) ? (a) : (b))
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif

#if !defined(max) || !defined(min)
#error "this test proves nothing without the min and max macros"
#endif

#include <glintfx/core/rng.hpp>

int main() {
    auto gen = glintfx::gltfx_pcg32_seeded(42u, 54u);
    const std::array<float, 2> weights{0.0F, 1.0F};
    const auto index = glintfx::gltfx_rng_weighted_index(gen, std::span<const float>(weights));
    if (!index.has_value() || *index != 1u) {
        (void)std::fputs("rng_minmax_macro_test: wrong index\n", stderr);
        return 1;
    }
    return 0;
}
