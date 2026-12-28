// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

// core/rng/impl/mode.hpp - the two modes of core/rng.hpp (RNG-COMPILED-FN, GL-20, GL-26). One body,
// two spellings, chosen by one definition on the library target:
//
//   GLINTFX_RNG_COMPILED defined (glintfx_library, and whoever links it through CMake): the
//     functions are declared GLINTFX_API in the public headers and defined once, in the library.
//   GLINTFX_RNG_COMPILED not defined (header-only use, with no link): every body is `inline`,
//     inside `inline namespace rng_header_only`, so its name never equals the compiled one and the
//     linker never sees two definitions of the same symbol.
//
// Each body in core/rng/impl/ and each subject header with inline guards define the function marker
// and the namespace macros for their own text and undefine them at its end (the macro-balance
// gate).

#if defined(GLINTFX_RNG_COMPILED)
#include <glintfx/export.hpp>
#endif
