// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <span>

// image/png_text_keyword.hpp - the keyword rule of the text chunks and of the iCCP profile name
// (PNG 3 section 11.3.3.2): 1 to 79 Latin-1 bytes, each printable (0x20 to 0x7E or 0xA1 to 0xFF),
// with no space at either end and no two spaces in a row. Internal to the library.

namespace glintfx::image::detail {

[[nodiscard]] bool png_keyword_is_valid(std::span<const std::byte> keyword) noexcept;

} // namespace glintfx::image::detail
