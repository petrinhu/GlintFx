// SPDX-License-Identifier: AGPL-3.0-or-later

#include "core/printable_escape.hpp"

// RED, SEEN: this skeleton writes nothing, so every escape test fails at run time.

namespace glintfx::core {

printable_escape_result printable_escape(std::string_view /*text*/,
                                         std::span<char> /*out*/) noexcept {
    return {};
}

} // namespace glintfx::core
