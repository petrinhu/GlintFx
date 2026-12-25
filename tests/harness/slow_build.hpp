// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

// The slow build of the test suite (Emenda 34): the one predicate the polygon sweeps read. A build
// with AddressSanitizer, or a build without NDEBUG (Debug on every compiler, MSVC with
// _ITERATOR_DEBUG_LEVEL 2 included), is slow and runs the subset of the sweeps. The Release build
// (NDEBUG defined) runs every case. MSVC defines __SANITIZE_ADDRESS__ under /fsanitize=address, as
// GCC and Clang do under -fsanitize=address.
//
// k_build_is_slow is the build's own fact: the floors and the claims read it. k_slow_build_subset
// is the subset in use: the sweeps read it. They are equal here; the sabotages SZ4 and SZ5 force
// the second one, and the floors, which read the fact, must still fail.

#include <print>
#include <string_view>

namespace glintfx::test {

#if defined(__SANITIZE_ADDRESS__) || !defined(NDEBUG)
inline constexpr bool k_build_is_slow = true;
#else
inline constexpr bool k_build_is_slow = false;
#endif

inline constexpr bool k_slow_build_subset = k_build_is_slow;

#if defined(__SANITIZE_ADDRESS__)
inline constexpr std::string_view k_build_label = "asan";
#elif !defined(NDEBUG)
inline constexpr std::string_view k_build_label = "debug";
#else
inline constexpr std::string_view k_build_label = "release";
#endif

// The first line of a test that runs the sweeps. The slow leg declares its subset; the full leg
// prints the whole floor, so the Release log of every system shows the full run (Emenda 34).
inline void announce_mode(bool subset_in_use, std::string_view on_subset,
                          std::string_view on_full) {
    if (subset_in_use) {
        std::println("modo lento ({}): subconjunto declarado, {}", k_build_label, on_subset);
    } else {
        std::println("modo completo ({}): piso cheio, {}", k_build_label, on_full);
    }
}

} // namespace glintfx::test
