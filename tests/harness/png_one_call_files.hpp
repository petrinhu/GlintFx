// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>

// png_one_call_files.hpp - the PNG files the one-call tests (png_decode_owned_test and
// png_load_file_test) decode, written out byte by byte so that every test reads the same bytes
// and no test depends on a file in the tree. The bytes come from a generator outside the tree
// (python3 with the standard library only), with the chunk CRCs computed there:
//   k_good_png          1 x 1, RGBA8, one opaque red pixel: decodes.
//   k_bomb_png          IHDR 32768 x 32768 and no image data: refused by the default pixel
//                       limit (2^28) before any memory is asked for.
//   k_damaged_zlib_png  1 x 1, a valid IDAT chunk whose zlib stream is damaged: refused by the
//                       decoder after the sizes are given.
//   k_bad_signature_png the good file with its first byte wrong: refused by the sizes call.

namespace glintfx::test::png_files {

// k_good_png: 70 bytes
inline constexpr std::array<std::byte, 70> k_good_png{
    std::byte{0x89}, std::byte{0x50}, std::byte{0x4e}, std::byte{0x47}, std::byte{0x0d},
    std::byte{0x0a}, std::byte{0x1a}, std::byte{0x0a}, std::byte{0x00}, std::byte{0x00},
    std::byte{0x00}, std::byte{0x0d}, std::byte{0x49}, std::byte{0x48}, std::byte{0x44},
    std::byte{0x52}, std::byte{0x00}, std::byte{0x00}, std::byte{0x00}, std::byte{0x01},
    std::byte{0x00}, std::byte{0x00}, std::byte{0x00}, std::byte{0x01}, std::byte{0x08},
    std::byte{0x06}, std::byte{0x00}, std::byte{0x00}, std::byte{0x00}, std::byte{0x1f},
    std::byte{0x15}, std::byte{0xc4}, std::byte{0x89}, std::byte{0x00}, std::byte{0x00},
    std::byte{0x00}, std::byte{0x0d}, std::byte{0x49}, std::byte{0x44}, std::byte{0x41},
    std::byte{0x54}, std::byte{0x78}, std::byte{0x9c}, std::byte{0x63}, std::byte{0xf8},
    std::byte{0xcf}, std::byte{0xc0}, std::byte{0xf0}, std::byte{0x1f}, std::byte{0x00},
    std::byte{0x05}, std::byte{0x00}, std::byte{0x01}, std::byte{0xff}, std::byte{0x89},
    std::byte{0x99}, std::byte{0x3d}, std::byte{0x1d}, std::byte{0x00}, std::byte{0x00},
    std::byte{0x00}, std::byte{0x00}, std::byte{0x49}, std::byte{0x45}, std::byte{0x4e},
    std::byte{0x44}, std::byte{0xae}, std::byte{0x42}, std::byte{0x60}, std::byte{0x82},
};
// k_bomb_png: 45 bytes
inline constexpr std::array<std::byte, 45> k_bomb_png{
    std::byte{0x89}, std::byte{0x50}, std::byte{0x4e}, std::byte{0x47}, std::byte{0x0d},
    std::byte{0x0a}, std::byte{0x1a}, std::byte{0x0a}, std::byte{0x00}, std::byte{0x00},
    std::byte{0x00}, std::byte{0x0d}, std::byte{0x49}, std::byte{0x48}, std::byte{0x44},
    std::byte{0x52}, std::byte{0x00}, std::byte{0x00}, std::byte{0x80}, std::byte{0x00},
    std::byte{0x00}, std::byte{0x00}, std::byte{0x80}, std::byte{0x00}, std::byte{0x08},
    std::byte{0x06}, std::byte{0x00}, std::byte{0x00}, std::byte{0x00}, std::byte{0xc4},
    std::byte{0x7c}, std::byte{0xa3}, std::byte{0x7f}, std::byte{0x00}, std::byte{0x00},
    std::byte{0x00}, std::byte{0x00}, std::byte{0x49}, std::byte{0x45}, std::byte{0x4e},
    std::byte{0x44}, std::byte{0xae}, std::byte{0x42}, std::byte{0x60}, std::byte{0x82},
};
// k_damaged_zlib_png: 64 bytes
inline constexpr std::array<std::byte, 64> k_damaged_zlib_png{
    std::byte{0x89}, std::byte{0x50}, std::byte{0x4e}, std::byte{0x47}, std::byte{0x0d},
    std::byte{0x0a}, std::byte{0x1a}, std::byte{0x0a}, std::byte{0x00}, std::byte{0x00},
    std::byte{0x00}, std::byte{0x0d}, std::byte{0x49}, std::byte{0x48}, std::byte{0x44},
    std::byte{0x52}, std::byte{0x00}, std::byte{0x00}, std::byte{0x00}, std::byte{0x01},
    std::byte{0x00}, std::byte{0x00}, std::byte{0x00}, std::byte{0x01}, std::byte{0x08},
    std::byte{0x06}, std::byte{0x00}, std::byte{0x00}, std::byte{0x00}, std::byte{0x1f},
    std::byte{0x15}, std::byte{0xc4}, std::byte{0x89}, std::byte{0x00}, std::byte{0x00},
    std::byte{0x00}, std::byte{0x07}, std::byte{0x49}, std::byte{0x44}, std::byte{0x41},
    std::byte{0x54}, std::byte{0x78}, std::byte{0x9c}, std::byte{0xff}, std::byte{0xff},
    std::byte{0xff}, std::byte{0xff}, std::byte{0xff}, std::byte{0xe8}, std::byte{0xaa},
    std::byte{0x74}, std::byte{0x3f}, std::byte{0x00}, std::byte{0x00}, std::byte{0x00},
    std::byte{0x00}, std::byte{0x49}, std::byte{0x45}, std::byte{0x4e}, std::byte{0x44},
    std::byte{0xae}, std::byte{0x42}, std::byte{0x60}, std::byte{0x82},
};
// k_bad_signature_png: 70 bytes
inline constexpr std::array<std::byte, 70> k_bad_signature_png{
    std::byte{0x00}, std::byte{0x50}, std::byte{0x4e}, std::byte{0x47}, std::byte{0x0d},
    std::byte{0x0a}, std::byte{0x1a}, std::byte{0x0a}, std::byte{0x00}, std::byte{0x00},
    std::byte{0x00}, std::byte{0x0d}, std::byte{0x49}, std::byte{0x48}, std::byte{0x44},
    std::byte{0x52}, std::byte{0x00}, std::byte{0x00}, std::byte{0x00}, std::byte{0x01},
    std::byte{0x00}, std::byte{0x00}, std::byte{0x00}, std::byte{0x01}, std::byte{0x08},
    std::byte{0x06}, std::byte{0x00}, std::byte{0x00}, std::byte{0x00}, std::byte{0x1f},
    std::byte{0x15}, std::byte{0xc4}, std::byte{0x89}, std::byte{0x00}, std::byte{0x00},
    std::byte{0x00}, std::byte{0x0d}, std::byte{0x49}, std::byte{0x44}, std::byte{0x41},
    std::byte{0x54}, std::byte{0x78}, std::byte{0x9c}, std::byte{0x63}, std::byte{0xf8},
    std::byte{0xcf}, std::byte{0xc0}, std::byte{0xf0}, std::byte{0x1f}, std::byte{0x00},
    std::byte{0x05}, std::byte{0x00}, std::byte{0x01}, std::byte{0xff}, std::byte{0x89},
    std::byte{0x99}, std::byte{0x3d}, std::byte{0x1d}, std::byte{0x00}, std::byte{0x00},
    std::byte{0x00}, std::byte{0x00}, std::byte{0x49}, std::byte{0x45}, std::byte{0x4e},
    std::byte{0x44}, std::byte{0xae}, std::byte{0x42}, std::byte{0x60}, std::byte{0x82},
};

} // namespace glintfx::test::png_files
