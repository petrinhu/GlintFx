// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <string_view>

#include <glintfx/export.hpp>

// core/text/utf8.hpp - PUBLIC-UTF8-CHECK (W9): the one public check for UTF-8 validity.
//
// gltfx_utf8_validate() says how far the text is valid and whether it ended in the middle of a
// character. gltfx_utf8_is_valid() is the plain yes/no answer, defined as
// gltfx_utf8_validate(text).valid_up_to == text.size().
//
// What is accepted: the scalar values U+0000 to U+D7FF and U+E000 to U+10FFFF, in one to four
// bytes, in the shortest form (RFC 3629 section 4). The noncharacters U+FFFE, U+FFFF and
// U+FDD0 to U+FDEF are valid (Unicode Corrigendum #9). The embedded NUL is valid and is not
// treated as a terminator.
//
// What is refused: overlong forms (C0 80, E0 80 80), UTF-16 surrogate halves (ED A0 80 and the
// CESU-8 pair), code points past U+10FFFF (F4 90 and up), and the bytes C0, C1 and F5 to FF.
//
// Pure: no allocation, no locale, no exception, linear in the length of the text.

namespace glintfx {

// valid_up_to: the length in bytes of the longest valid prefix. Equal to the text size when the
// whole text is valid. Where the text is invalid, it is the index of the first byte that starts
// the refused sequence.
// truncated: true only when the text is invalid AND the bytes from valid_up_to to the end are a
// proper prefix of a well-formed sequence (for example "E2 82" at the end). A streaming reader
// should then wait for more bytes. When the text is valid, truncated is false.
struct gltfx_utf8_check {
    std::size_t valid_up_to;
    bool truncated;
};

[[nodiscard]] GLINTFX_API bool gltfx_utf8_is_valid(std::string_view text) noexcept;

[[nodiscard]] GLINTFX_API gltfx_utf8_check gltfx_utf8_validate(std::string_view text) noexcept;

} // namespace glintfx
