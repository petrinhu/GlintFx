# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# IMG-FUZZ, commit 1 (D-WP1-0227..0231): the libFuzzer targets of the PNG reader and of the inflate.
# Included from tests/CMakeLists.txt only under GLINTFX_FUZZ. Built by the `fuzz` job of CI and never
# run on the dev machine beyond the corpus replay (-runs=0), see TESTES.md T3.

# -fsanitize=fuzzer is clang's runtime (libclang_rt.fuzzer); gcc has no such runtime.
if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    message(FATAL_ERROR "GLINTFX_FUZZ exige clang++ (runtime libFuzzer); compilador: ${CMAKE_CXX_COMPILER_ID}")
endif()

# The PNG target links the static library, so the coverage the fuzzer guides by is in the code it
# reaches. The inflate target compiles its units itself (they are internal, not exported).
if(BUILD_SHARED_LIBS)
    message(FATAL_ERROR "GLINTFX_FUZZ exige BUILD_SHARED_LIBS=OFF")
endif()

# One flag set for both fuzz executables: the fuzzer runtime and the sanitizers, with UBSan fatal.
set(glintfx_fuzz_flags -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=all
    -fno-omit-frame-pointer -g)

# png_fuzz: every public reader of the PNG, over the same bytes (D-WP1-0227 (1)). Public headers
# only, through the library's own PUBLIC include directories.
add_executable(png_fuzz png_fuzz.cpp)
target_compile_options(png_fuzz PRIVATE ${glintfx_fuzz_flags})
target_link_options(png_fuzz PRIVATE ${glintfx_fuzz_flags})
target_link_libraries(png_fuzz PRIVATE glintfx::glintfx)

# inflate_fuzz: the internal inflate, compiled from the same units as inflate_kit_test
# (GLINTFX_INFLATE_UNITS is set by tests/CMakeLists.txt before this directory is added).
add_executable(inflate_fuzz inflate_fuzz.cpp ${GLINTFX_INFLATE_UNITS})
target_compile_options(inflate_fuzz PRIVATE ${glintfx_fuzz_flags})
target_link_options(inflate_fuzz PRIVATE ${glintfx_fuzz_flags})
target_include_directories(inflate_fuzz PRIVATE "${PROJECT_SOURCE_DIR}/src")

# png_fuzz_seed_writer: plain executable (no fuzzer runtime). It writes the committed kits, as
# binary files, into a directory the job creates. Nothing it writes goes into the repository.
add_executable(png_fuzz_seed_writer png_fuzz_seed_writer.cpp)
target_include_directories(png_fuzz_seed_writer PRIVATE "${PROJECT_SOURCE_DIR}/tests")

# C++23 on each fuzz executable (GL-03). The internal headers need it even when the library does not
# reach them through the public target.
foreach(glintfx_fuzz_target IN ITEMS png_fuzz inflate_fuzz png_fuzz_seed_writer)
    target_compile_features(${glintfx_fuzz_target} PRIVATE cxx_std_23)
endforeach()
