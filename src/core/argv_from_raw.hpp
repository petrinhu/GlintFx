// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <string>
#include <vector>

// core/argv_from_raw.hpp - the Linux half of criterion 10 of the w9 plan: the arguments reach the
// library exactly as the shell gave them. The bytes are the contract, so nothing is converted
// here. Pure: it reads the array it is given and touches no system call.

namespace glintfx::core {

// Copies argv[0 .. argc) into owned strings. argc <= 0 or a null argv gives an empty list.
[[nodiscard]] std::vector<std::string> argv_from_raw(int argc, const char *const *argv);

} // namespace glintfx::core
