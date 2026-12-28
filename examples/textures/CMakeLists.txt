# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# examples/textures/CMakeLists.txt
#
# Single subject: the textures example, a plain consumer program. It links glintfx::glintfx and
# nothing else; warnings, sanitizer and the output directory come from the glintfx root when the example
# is built inside the tree (cmake/GlintfxExamples.cmake), and from the caller when it is built against an
# installed glintfx (examples/CMakeLists.txt).
# The PNG of the piece of row 4 (textures.cpp, load_piece) is kept as hex text in embed_textures_png.cmake
# (D-WP1-0205): the script writes its bytes to a header in this build directory, so the example reads the same
# bytes from any folder (no path, no per-system branch). The same custom command serves the build inside the
# tree and the build against an installed glintfx.
set(GLINTFX_TEXTURES_PIECE_HEADER "${CMAKE_CURRENT_BINARY_DIR}/textures_piece_png.hpp")
add_custom_command(
    OUTPUT "${GLINTFX_TEXTURES_PIECE_HEADER}"
    COMMAND "${CMAKE_COMMAND}" "-DOUTPUT=${GLINTFX_TEXTURES_PIECE_HEADER}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/embed_textures_png.cmake"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/embed_textures_png.cmake"
    COMMENT "Embedding the piece of the textures example"
    VERBATIM
)
add_executable(textures textures.cpp "${GLINTFX_TEXTURES_PIECE_HEADER}")
target_include_directories(textures PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(textures PRIVATE glintfx::glintfx)
set_target_properties(textures PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
# Windows: the glintfx DLL (shared builds) goes next to the example, or the example does not start. The
# guard turns an empty list (static builds) into a no-op, the same guard cmake/GlintfxTest.cmake uses; the
# example cannot call that helper, which depends on BUILD_SHARED_LIBS, absent outside the tree.
if(WIN32)
    add_custom_command(TARGET textures POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E
            "$<IF:$<BOOL:$<TARGET_RUNTIME_DLLS:textures>>,copy_if_different,true>"
            "$<TARGET_RUNTIME_DLLS:textures>" "$<TARGET_FILE_DIR:textures>"
        COMMAND_EXPAND_LISTS
    )
endif()
