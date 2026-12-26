// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <cstddef>
#include <span>
#include <string_view>

// core/printable_escape.hpp - one rule for writing text from outside that carries bytes which do
// not print. Every report line that shows such text goes through this function: the failure
// report today, the image_without_owner event later, so no second copy of the rule exists.
// Pure: no system call, no allocation, no exception (GODS_LAWS.md GL-19 and GL-22).
//
// The rule. Printable ASCII (0x20 to 0x7E, the backslash included) passes as it is, and so does
// every well-formed UTF-8 character that is not in the list below. Everything else is written
// out in full:
//   - \n, \r and \t for LF, CR and TAB;
//   - \xHH, two lowercase hex digits, one per byte, for every other byte: bytes 0x00 to 0x1F, 0x7F,
//     the characters U+0080 to U+009F (their UTF-8 bytes, one escape each), every byte that does
//     not form well-formed UTF-8 (Table 3-7 of the Unicode standard), and the characters U+061C,
//     U+200E, U+200F, U+202A to U+202E, U+2066 to U+2069, U+2028 and U+2029 (byte by byte).
// The backslash is never doubled. A written "\x1b" can therefore be an escape or the literal text
// of the same four characters; the rule accepts that. Text that is already escaped (the path an
// error carries, see gltfx_err::with_path) passes through unchanged: each \n, \r, \t and \xHH with
// lowercase hex is one unit, so it is neither doubled nor cut in two.
//
// Output is always well-formed UTF-8 without any byte below 0x20 and without 0x7F.
//
// Cut. The budget counts OUTPUT bytes, because an escape is up to four times its input. A unit is
// written whole or not at all: one escape (2 or 4 bytes) or one character that passes as it is
// (1 to 4 bytes). A cut never splits a unit.

namespace glintfx::core {

struct printable_escape_result {
    std::size_t written = 0; // bytes written at the start of the output span
    bool consumed = false;   // true when the whole input was written
};

// Writes the escaped form of text into out, as far as whole units fit. Never writes past the end
// of out. When consumed is false, the input goes on after the written bytes.
[[nodiscard]] printable_escape_result printable_escape(std::string_view text,
                                                       std::span<char> out) noexcept;

} // namespace glintfx::core
