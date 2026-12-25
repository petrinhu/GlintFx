// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "platform/window/utf8_validation.hpp"

#include <glintfx/platform/asset/file.hpp>

namespace glintfx::platform {

// The logic lives in glintfx::asset::detail (FILE-UTF8, CTO decision of 14/12/2026): this file only
// forwards, so there is one atom for both the window and the file loader (GL-17).
bool is_valid_utf8(std::string_view text) noexcept {
    return glintfx::asset::detail::is_valid_utf8(text);
}

} // namespace glintfx::platform
