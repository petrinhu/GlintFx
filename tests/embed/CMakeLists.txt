# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# tests/embed/CMakeLists.txt
#
# Single subject: standalone CMake project that proves glintfx works
# embedded via add_subdirectory (FIX-CONSUMO, achado A7). Is NOT included
# by the main build via add_subdirectory; runs as an independent
# configure/build, passing GLINTFX_SOURCE_DIR at the command line so it
# never depends on the tree it lives in.

cmake_minimum_required(VERSION 3.28)

project(glintfx_embed_consumer LANGUAGES CXX)

if(NOT DEFINED GLINTFX_SOURCE_DIR)
    message(FATAL_ERROR
        "GLINTFX_SOURCE_DIR must be set to the glintfx source tree "
        "(-DGLINTFX_SOURCE_DIR=<path>)")
endif()

# The embedding case under test: a consumer that vendors glintfx by
# source, the same way FetchContent would after populating the tree.
# The second argument names the binary subdirectory explicitly so the
# test can assert on it below, mirroring what FetchContent itself does.
add_subdirectory("${GLINTFX_SOURCE_DIR}" glintfx-build)

# Target name collision (FIX-CONSUMO-2, achado QA-3): a consumer that
# embeds glintfx can name its OWN target exactly `glintfx`. CMake target
# names share one global namespace, and glintfx's internal target used to
# have this bare name; if it takes the name back, this add_library() stops
# the configure with `CMake Error ... policy CMP0002`. The embed gate turns
# it ON in one of its two builds, so both shapes of consumer are proved.
option(EMBED_OWN_GLINTFX_TARGET "Declare a consumer target named glintfx" OFF)
if(EMBED_OWN_GLINTFX_TARGET)
    add_library(glintfx STATIC own_glintfx_target.cpp)
endif()

add_executable(embed_consumer main.cpp)
target_link_libraries(embed_consumer PRIVATE glintfx::glintfx)
set_target_properties(embed_consumer PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
