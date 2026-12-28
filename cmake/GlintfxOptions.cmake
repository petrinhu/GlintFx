# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# GlintfxOptions.cmake
#
# Single subject: the configuration options that a user of the glintfx
# build can turn on or off. No target logic belongs here.

# Leader's order (FUND-1 service order): shared is the default.
option(BUILD_SHARED_LIBS "Build glintfx as a shared library" ON)

option(GLINTFX_WERROR "Treat glintfx compiler warnings as errors" OFF)

# IMG-FUZZ (D-WP1-0229): libFuzzer targets under tests/fuzz (the PNG reader and the inflate). Off by
# default: it needs clang's libFuzzer runtime and is run only by the `fuzz` job of CI, never on the
# dev machine beyond the one-shot corpus replay (-runs=0). The check that refuses a non-clang or a
# shared build is in tests/fuzz/CMakeLists.txt, next to the targets it protects.
option(GLINTFX_FUZZ "Build the libFuzzer targets under tests/fuzz (clang, static only)" OFF)

# GODS_LAWS.md GL-23 portao 2 ("ASan e UBSan a cada fatia fechada"). Empty
# string means "no sanitizer" (the normal Release/local build); a
# comma-separated sanitizer list (e.g. "address,undefined") turns on
# -fsanitize=<value> on every glintfx target - the library AND every test
# executable, via glintfx_apply_compile_options in
# GlintfxCompileOptions.cmake, because ASan requires its runtime present in
# BOTH the shared library and whatever links it. FUND-4's own CI sanitizer
# job configures with this set and runs only the `unit` label (see
# tests/CMakeLists.txt): the consumption gates below link a plain,
# non-sanitized consumer against the sanitized library on purpose (that is
# what they prove), and ASan's runtime interposition requires coming first
# in a process - the two facts together make those gates fail by
# construction under this option, not by a real defect. Declared downgrade,
# not silently worked around.
set(GLINTFX_SANITIZE "" CACHE STRING
    "Comma-separated sanitizer list for -fsanitize (e.g. address,undefined); empty = none"
)

# FUND-4 achado: CMake's automatic C++ module dependency scanning
# (default-on for Ninja + a compiler that supports it, which GCC 14+ does)
# makes Ninja inject GCC-only flags (-fdeps-format=p1689r5,
# -fmodule-mapper=..., -fmodules-ts) into every compile command in
# compile_commands.json, on EVERY build, even though this project has zero
# C++20 module code (GL-03 is C++23, not modules). clang-tidy's own argument
# parser rejects those three flags outright ("unknown argument"), which
# broke the FUND-4 lint stage against every single translation unit before
# this line existed - measured live building this slice, not theoretical:
# `run-clang-tidy` errored on 3 of 5 project .cpp files with that exact
# message until this option went in. Turning the scanner off costs nothing
# (nothing here uses `import`/`export module`) and unblocks GODS_LAWS.md
# GL-23 portao 3 (clang-tidy) for real.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

option(GLINTFX_BUILD_TESTS
    "Build the glintfx test suite"
    ${PROJECT_IS_TOP_LEVEL}
)

# DEMO-1 (D-W8-87): the consumer examples under examples/. Built by
# default ONLY when glintfx is the top-level project: a consumer that
# embeds glintfx (add_subdirectory/FetchContent) did not ask for our
# example programs to land in its own build tree, and an embedded
# example target must never collide with a target of the consumer's own
# (D-W8-77). Never installed, whatever the value (D-W8-71).
#
# A named function, not inlined, for the same reason as
# glintfx_embedded_runtime_colocate_default() below: option() caches its
# default once per build directory, so tests/examples_option_default/
# CMakeLists.txt can only see both branches by calling the function
# directly. The is_top_level argument takes ${PROJECT_IS_TOP_LEVEL} (or
# any CMake boolean), so the test can hand it either branch.
function(glintfx_examples_default is_top_level out_var)
    if(is_top_level)
        set(${out_var} ON PARENT_SCOPE)
    else()
        set(${out_var} OFF PARENT_SCOPE)
    endif()
endfunction()

glintfx_examples_default(${PROJECT_IS_TOP_LEVEL} GLINTFX_BUILD_EXAMPLES_DEFAULT)

option(GLINTFX_BUILD_EXAMPLES
    "Build the glintfx consumer examples (examples/); never installed"
    ${GLINTFX_BUILD_EXAMPLES_DEFAULT}
)

# FIX-CONSUMO achado A7: when a consumer embeds glintfx via
# add_subdirectory/FetchContent, glintfx's own install() rules must not
# run by default under the consumer's `install` target - the consumer
# did not ask for glintfx's headers or CMake package to appear in its
# own install prefix just because it vendors the source. Same default
# pattern as GLINTFX_BUILD_TESTS above: on by default only when glintfx
# is the top-level project; a consumer that DOES want glintfx installed
# alongside its own artifacts can still opt in explicitly.
option(GLINTFX_INSTALL
    "Install the glintfx target, headers and CMake package"
    ${PROJECT_IS_TOP_LEVEL}
)

# compile_commands.json only makes sense when glintfx is the top-level
# project: a consumer that embeds glintfx via add_subdirectory has its
# own compile_commands.json and must not have it overwritten by ours.
if(PROJECT_IS_TOP_LEVEL)
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE BOOL
        "Export compile_commands.json" FORCE)
endif()

# EMBED-DLL (found live, CI-CONSUME - GODS_LAWS.md GL-27, fact before
# fix): an embedded (add_subdirectory), shared, Windows build configures,
# builds and links cleanly, then the produced executable fails to even
# start - confirmed by the real CI run's raw log (no Windows/pwsh
# available on this machine to reproduce end to end; see the fact-
# gathering in the commit this option ships in). Root cause: the DLL
# lands in glintfx's OWN nested build subdirectory
# (<embed-build>/glintfx-build/src/<Config>/glintfx.dll), while an
# embedding consumer's own executable, un-customized, lands at the
# OUTERMOST project's own runtime directory
# (<embed-build>/<Config>/consumer.exe) - two different directories.
# Windows has no build-tree equivalent of the ELF RPATH the Linux side
# of this problem never needed (CMake auto-embeds a build-tree RPATH
# into a Linux executable, so an embedding Linux consumer never hits
# this), and the default Windows DLL search order does not search the
# rest of the build tree, only the executable's own folder (confirmed
# against learn.microsoft.com/windows/win32/dlls/
# dynamic-link-library-search-order, not assumed).
#
# On by default ONLY in the exact scenario that produces the failure:
# embedded (glintfx is not the top-level project), built shared, on
# Windows. A standalone glintfx build, a static build, and a Linux
# build are left untouched - none of them ever hit this failure mode,
# so none of them need the mechanism (GODS_LAWS.md LEI ZERO: the fix
# is scoped to the actual gap, not applied everywhere out of caution).
#
# A named function, not inlined (GODS_LAWS.md GL-17: "se você consegue
# extrair uma sub-funcao com nome proprio e honesto, ela nao era um
# atomo") - the ONLY reason this is a function and not a plain if/else
# is so tests/embed_dll_colocation/CMakeLists.txt can call it directly,
# once per PROJECT_IS_TOP_LEVEL x WIN32 x BUILD_SHARED_LIBS combination,
# from a SINGLE configure: option() below only computes its default
# ONCE per build directory (it caches), so testing all eight
# combinations without this function would need eight separate `cmake
# -S/-B` processes instead of one.
function(glintfx_embedded_runtime_colocate_default out_var)
    if((NOT PROJECT_IS_TOP_LEVEL) AND WIN32 AND BUILD_SHARED_LIBS)
        set(${out_var} ON PARENT_SCOPE)
    else()
        set(${out_var} OFF PARENT_SCOPE)
    endif()
endfunction()

glintfx_embedded_runtime_colocate_default(GLINTFX_EMBEDDED_RUNTIME_COLOCATE_DEFAULT)

# The escape valve the mechanism needs by design, not bolted on
# afterward: a consumer with an existing, deliberate output layout must
# not have it silently overridden. glintfx_colocate_embedded_runtime_dll()
# (GlintfxLibrary.cmake) additionally never acts at all when the consumer
# has already set CMAKE_RUNTIME_OUTPUT_DIRECTORY (the CMake-blessed
# convention for this exact problem, which glintfx's own default output
# directory already inherits like any other un-customized target) - this
# option is the valve for every OTHER kind of custom layout, e.g. a
# consumer that sets per-target RUNTIME_OUTPUT_DIRECTORY properties by
# hand instead of the shared variable.
option(GLINTFX_EMBEDDED_RUNTIME_COLOCATE
    "When glintfx is embedded and built shared on Windows, place glintfx's own DLL next to the outermost project's default runtime output location, so an embedding consumer's executable finds it without any extra step"
    ${GLINTFX_EMBEDDED_RUNTIME_COLOCATE_DEFAULT}
)

# PKG-VALIDATE (GODS_LAWS.md LEI ZERO): tests/tools/check_pkgconfig.sh
# (PKG-DIST) only proves the layouts OUR OWN CI enumerates. This option
# is the CONFIGURE-time half of the escape hatch for the install(CODE)
# step (cmake/GlintfxPkgConfigValidate.cmake) that validates the
# installed glintfx.pc on every OTHER machine that runs
# `cmake --install`, including layouts nobody here has ever tried -
# a validator that can fail an unknown packager's build has to be
# skippable without a fight, and reconfiguring is sometimes not an
# option (a build directory shared across tooling that only ever
# passes `cmake --install`, never `cmake -S/-B` again). The INSTALL-time
# half of the same hatch - the GLINTFX_SKIP_PKGCONFIG_VALIDATION
# ENVIRONMENT variable, read fresh on every `cmake --install`
# invocation regardless of this cache option - is documented in
# cmake/GlintfxPkgConfigValidateInstalled.cmake.in, where it is
# actually read; both share this exact name on purpose (one name, two
# places to set it, same intent).
option(GLINTFX_SKIP_PKGCONFIG_VALIDATION
    "Skip the post-install validation that confirms the installed glintfx.pc resolves to real, populated directories (GODS_LAWS.md LEI ZERO / PKG-VALIDATE) - glintfx.pc is still installed either way, only the check is skipped"
    OFF
)

# GL-CODEGEN-HOST-TOOL (D-11 of docs/plano-fecho-w7b.md,
# cmake/GlintfxGlCodegenHostTool.cmake): PATH 1 of the four-path
# resolution a CROSS-compiling build uses to find a HOST-native
# gl_registry_codegen binary - empty by default (every OTHER path is
# tried first). Consulted in BOTH native and cross-compiling modes
# (the protobuf dor this whole mechanism exists to avoid: a tool-path
# variable silently ignored in one of the two - see that .cmake
# module's own header for the sources). Never referenced by
# cmake/glintfx-config.cmake.in or cmake/glintfx.pc.in - it is a
# BUILD-time detail of one internal codegen step, never an installed
# package's interface (H-5, tests/tools/check_gl_codegen_host_leak.py
# proves it stays that way).
set(GLINTFX_GL_CODEGEN_EXECUTABLE "" CACHE FILEPATH
    "Path to an already-built, HOST-native gl_registry_codegen binary, used instead of cross-building one (GL-CODEGEN-HOST-TOOL, cross-compiling builds only)"
)

# GL-CODEGEN-HOST-TOOL, PATH 3's own optional knob: the host C++
# compiler cmake/GlintfxGlCodegenHostTool.cmake's nested, native
# ExternalProject build of gl_registry_codegen uses. Empty by default -
# that module's own glintfx_resolve_gl_codegen_host_mode() then looks
# for c++/g++/clang++ on PATH itself (safe under the mingw toolchain
# this project's own D-12 pins for proof, whose
# CMAKE_FIND_ROOT_PATH_MODE_PROGRAM is NEVER - find_program() never
# resolves into the target sysroot there).
set(GLINTFX_HOST_CXX_COMPILER "" CACHE FILEPATH
    "Host C++ compiler for the nested native gl_registry_codegen build when neither GLINTFX_GL_CODEGEN_EXECUTABLE nor CMAKE_CROSSCOMPILING_EMULATOR is set (GL-CODEGEN-HOST-TOOL, cross-compiling builds only)"
)

# LAYERS-GATE-GFSS-GFUI sub-fatia L-5 (docs/plano-layers-l5.md, GODS_LAWS.md
# projeto GL-45, decisao do lider 23/09/2026, reformado por DECISOES_
# AUTONOMAS.md 23/09/2026): liga o oraculo diferencial de tests/tools/
# check_layers_oracle.py, que pergunta ao COMPILADOR DE VERDADE
# (-H/showIncludes) o que cada fixture de check_layers.py de fato puxa. A
# GL-45 e' inequivoca - "o oraculo NAO roda nesta maquina, nem no
# tools/preci.sh, nem em agente, nem 'so' pra testar'" - por isso o default
# e' OFF. tests/CMakeLists.txt passa este valor (ON/OFF, literal) como
# QUINTO argumento de `layers_oracle_test`, e o proprio script PULA
# (SKIP_RETURN_CODE 77, nunca DISABLED - achado do implementador de L-5:
# DISABLED grava o sufixo " (Disabled)" em `ctest -N`, que quebrava
# tests/tools/check_test_parity.py no parse) a menos que `GITHUB_ACTIONS`
# seja "true" **e** este valor seja "ON" ao mesmo tempo - mesmo que
# alguem ligue esta opcao a mao fora do CI real, o oraculo continua
# pulando. `ctest -N` lista `layers_oracle_test` IDENTICO em todo
# sistema, sem sufixo nenhum; `ctest` local mostra "Skipped". O
# layers_oracle_selftest (autoteste, saidas enlatadas, ZERO compilador)
# continua ligado em TODO lugar, opcao ou nao.
option(GLINTFX_LAYERS_ORACLE
    "Liga o oraculo diferencial do portao de camadas (GODS_LAWS.md GL-45) - SO' roda de verdade no CI do servidor, mesmo com esta opcao ON"
    OFF
)
