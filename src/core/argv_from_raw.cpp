// SPDX-License-Identifier: AGPL-3.0-or-later
#include "core/argv_from_raw.hpp"

#include <cstddef>

namespace glintfx::core {

std::vector<std::string> argv_from_raw(int argc, const char *const *argv) {
    std::vector<std::string> out;
    if (argc <= 0 || argv == nullptr) {
        return out;
    }
    out.reserve(static_cast<std::size_t>(argc));
    for (int index = 0; index < argc; ++index) {
        const char *const arg = argv[index];
        out.emplace_back(arg != nullptr ? arg : "");
    }
    return out;
}

} // namespace glintfx::core
