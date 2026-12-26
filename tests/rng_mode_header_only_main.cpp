// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "rng_mode_probe.hpp"

// rng_mode_header_only_main.cpp - RNG-COMPILED-FN, subject of the header-only symbol gate (GL-20,
// GL-40). This executable links rng_mode_header_only.cpp and nothing else: no glintfx library, so
// no compiled definition can reach it from the archive. Its main only keeps every header-only
// copy alive; check_rng_exports.py --header-only then counts the 21 copies and fails on any
// compiled name.

int main() {
    rng_mode_probe::keep_every_header_only_copy();
    return 0;
}
