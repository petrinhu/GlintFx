// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <optional>
#include <string>
#include <string_view>

// core/utf16_to_utf8.hpp - the pure atom that turns UTF-16 text (the form Windows hands the
// command line in) into UTF-8 (the form the library carries). Pure on purpose: no operating
// system call, so the conversion is tested on every machine, and the Windows adapter only
// fetches the UTF-16 and calls this (GL-19: core/ does not touch the system).
//
// A lone surrogate (a high half with no low half after it, or a low half with no high half
// before it) is not a scalar value and has no UTF-8 spelling. It is refused with nullopt, never
// replaced with U+FFFD: a replaced argument would reach the program different from what the user
// typed, which is the very thing criterion 10 of the w9 plan forbids.

namespace glintfx::core {

[[nodiscard]] std::optional<std::string> utf8_from_utf16(std::u16string_view text);

} // namespace glintfx::core
