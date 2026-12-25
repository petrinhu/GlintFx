# SPDX-License-Identifier: AGPL-3.0-or-later
# Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#
# examples/textures/embed_textures_png.cmake
#
# Single subject: the bytes of the piece P of the textures example, and the C++ header that carries them.
# The PNG is kept here as hex text, so that no binary file is tracked in the repository (D-WP1-0205): the
# script turns the hex into the header at build time, in the build directory of the example.
#
# THE IMAGE, decided and written before any probe (GODS_LAWS.md L-43, D-WP1-0203): a PNG of 2 by 2 texels,
# RGBA, 8 bits per channel, opaque, filter type 0 on every row, 77 bytes. The four source samples:
#   top row:    texel (0, 0) red    (255,   0,   0, 255), texel (1, 0) green  (  0, 255,   0, 255)
#   bottom row: texel (0, 1) blue   (  0,   0, 255, 255), texel (1, 1) yellow (255, 255,   0, 255)
# The probes of textures_probes.txt (section P) are read from these four samples, never from a capture.
#
# Run in script mode by the custom command of examples/textures/CMakeLists.txt:
#   cmake -DOUTPUT=<header.hpp> -P embed_textures_png.cmake
# Only CMake does the work (GL-07: no tool to install), and no branch depends on the system.

if(NOT DEFINED OUTPUT)
    message(FATAL_ERROR "embed_textures_png.cmake: OUTPUT is required")
endif()

set(textures_piece_png_hex
    "89504e470d0a1a0a0000000d494844520000000200000002080600000072b60d24000000144944415478da63f8cfc0f01f0c81341030fc070047ca08f85b9aa4be0000000049454e44ae426082")

string(LENGTH "${textures_piece_png_hex}" hex_length)
if(hex_length EQUAL 0)
    message(FATAL_ERROR "embed_textures_png.cmake: the hex of the piece is empty")
endif()
math(EXPR byte_count "${hex_length} / 2")

string(REGEX REPLACE "([0-9a-f][0-9a-f])" "std::byte{0x\\1}," byte_list "${textures_piece_png_hex}")

file(WRITE "${OUTPUT}"
"// Generated at build time by embed_textures_png.cmake. Do not edit.
#pragma once

#include <array>
#include <cstddef>

namespace textures_piece_bytes {

// The PNG of the piece P of the textures example, ${byte_count} bytes (2 by 2, RGBA8, opaque).
inline constexpr std::array<std::byte, ${byte_count}> k_png{${byte_list}};

} // namespace textures_piece_bytes
")
