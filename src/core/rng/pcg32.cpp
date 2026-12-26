// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <glintfx/core/rng/pcg32.hpp>

// pcg32.cpp - the compiled body of PCG-XSH-RR (RNG-COMPILED-FN). The body is the one text shared
// with the header-only mode (core/rng/impl/pcg32_body.hpp); this unit defines it once, in the
// library.

#define GLINTFX_RNG_LIBRARY_UNIT
#include <glintfx/core/rng/impl/pcg32_body.hpp>
