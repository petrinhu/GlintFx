// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <cstdlib>

// checked_stdio.hpp - LOOP-OPEN-VALIDATION-GAP (TODO.md): .clang-tidy
// enables cert-* project-wide, and cert-err33-c requires the return of
// std::fprintf() and std::setvbuf() to be checked (both are on CERT's
// "checked function" list). A parity fixture that drops a failed write
// can silently lose a line of the comparison, so every write here is
// checked and a failed write ends the process with EXIT_FAILURE, which
// the fixture runner reads from its exit code.
//
// The same helper exists for the container fixtures, in
// tests/container/checked_stdio.hpp (LINT-CONTAINER-SMOKES). It is
// repeated here, not included, because the Windows build compiles the
// parity tests with MSVC and /WX (cmake/GlintfxCompileOptions.cmake):
// the GNU attribute used below is only applied where the compiler knows
// it, so MSVC never sees an unknown attribute.
#if defined(__GNUC__) || defined(__clang__)
#define GLINTFX_CHECKED_PRINTF_ATTR __attribute__((format(printf, 2, 3)))
#else
#define GLINTFX_CHECKED_PRINTF_ATTR
#endif

namespace glintfx::test {

// A genuine C-style variadic function, so the format string of each call
// site is still checked against its arguments where the compiler supports it.
// printf-style varargs are the only form that forwards a format string to std::vfprintf() with
// the compiler's own format check (a template cannot carry the GNU attribute); the same wrapper
// in tests/container/checked_stdio.hpp has this finding.
// NOLINTNEXTLINE(cert-dcl50-cpp) reason: see the comment above, a C-style variadic by design.
GLINTFX_CHECKED_PRINTF_ATTR inline void checked_fprintf(std::FILE *stream, const char *format,
                                                        ...) {
    std::va_list args;
    va_start(args, format);
    const int result = std::vfprintf(stream, format, args);
    va_end(args);
    if (result < 0) {
        std::exit(EXIT_FAILURE);
    }
}

inline void checked_setvbuf(std::FILE *stream, char *buffer, int mode, std::size_t size) {
    if (std::setvbuf(stream, buffer, mode, size) != 0) {
        std::exit(EXIT_FAILURE);
    }
}

} // namespace glintfx::test
