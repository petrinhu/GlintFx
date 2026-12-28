// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// loading_progress.hpp - the loading rule of the loading_screen example, as pure data. A part of
// the game loads only on a tick whose frame is shown (should_render), so the bar moves with what
// the player sees, and the frame that shows part k shows exactly k parts. The unit test of this
// rule is tests/loading_progress_test.cpp. Nothing here touches the platform.
//
// To load on a time budget instead, the example would call advance() with a bool computed from
// the elapsed time: the rule below does not change. A time budget is not deterministic, so the
// example does not use it, and the capture tests need the frame count.
#pragma once

#include <cstdint>

namespace loading_example {

// The bar is this many pixels wide; the filled part is a whole-pixel share of it.
inline constexpr std::uint32_t k_bar_width_px = 400;

struct loading_progress {
    std::uint32_t parts_total = 0;
    std::uint32_t parts_loaded = 0;

    // With no parts at all there is nothing to load, so the progress starts done.
    constexpr explicit loading_progress(std::uint32_t total) noexcept : parts_total(total) {}

    constexpr bool done() const noexcept { return parts_loaded >= parts_total; }

    // Loads one part, and only on a shown tick, and only while parts remain. Calls after done()
    // change nothing.
    constexpr void advance(bool should_render) noexcept {
        if (should_render && !done()) {
            ++parts_loaded;
        }
    }
};

// The filled width in whole pixels: 400 * parts_loaded / parts_total, truncated. With no parts
// the bar is full (there is nothing left to show as loading).
constexpr std::uint32_t filled_width_px(const loading_progress &progress) noexcept {
    if (progress.parts_total == 0) {
        return k_bar_width_px;
    }
    return k_bar_width_px * progress.parts_loaded / progress.parts_total;
}

} // namespace loading_example
