// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// Unit test of loading_example::loading_progress (examples/loading_screen/loading_progress.hpp).
// No window and no input: the rule is pure. Every expected value below is written from the rule
// (order of service APP-EXAMPLES, L1), never copied from the implementation.
//
// Rule: a part loads only on a tick whose frame is shown (should_render). After k such ticks,
// parts_loaded == min(k, K). done() only when all K parts are loaded, and calls after done()
// change nothing. With K == 0 the progress starts done. The bar is 400 px wide, filled by
// 400 * parts_loaded / K in whole pixels.

#include <cstdint>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

#include "../examples/loading_screen/loading_progress.hpp"

namespace {

using loading_example::loading_progress;

constexpr std::uint32_t k_parts = 8;

std::uint32_t min_of(std::uint32_t a, std::uint32_t b) noexcept { return a < b ? a : b; }

} // namespace

// L1 (a): with should_render false, nothing advances, in any number of calls.
GLINTFX_TEST(hidden_ticks_never_advance_the_progress) {
    loading_progress progress(k_parts);
    GLINTFX_CHECK_EQ(progress.parts_loaded, static_cast<std::uint32_t>(0));
    for (int call = 0; call < 100; ++call) {
        progress.advance(false);
    }
    GLINTFX_CHECK_EQ(progress.parts_loaded, static_cast<std::uint32_t>(0));

    // Three shown ticks, then a hidden stretch: the hidden ones must not move it past three.
    for (int call = 0; call < 3; ++call) {
        progress.advance(true);
    }
    for (int call = 0; call < 100; ++call) {
        progress.advance(false);
    }
    GLINTFX_CHECK_EQ(progress.parts_loaded, static_cast<std::uint32_t>(3));
    GLINTFX_CHECK(!progress.done());
}

// L1 (b): after k shown ticks, parts_loaded == min(k, K), for every k past K too.
GLINTFX_TEST(each_shown_tick_loads_one_part_until_all_are_loaded) {
    loading_progress progress(k_parts);
    for (std::uint32_t k = 1; k <= k_parts + 4; ++k) {
        progress.advance(true);
        GLINTFX_CHECK_EQ(progress.parts_loaded, min_of(k, k_parts));
    }
}

// L1 (c): done() is true only with all K parts, and it stays true after more calls.
GLINTFX_TEST(done_only_when_every_part_is_loaded_and_calls_after_it_change_nothing) {
    loading_progress progress(k_parts);
    for (std::uint32_t k = 1; k < k_parts; ++k) {
        progress.advance(true);
        GLINTFX_CHECK(!progress.done());
    }
    progress.advance(true);
    GLINTFX_CHECK(progress.done());
    GLINTFX_CHECK_EQ(progress.parts_loaded, k_parts);

    for (int call = 0; call < 5; ++call) {
        progress.advance(true);
        progress.advance(false);
    }
    GLINTFX_CHECK(progress.done());
    GLINTFX_CHECK_EQ(progress.parts_loaded, k_parts);
}

// L1 (d): with K == 0 the progress starts already done, and nothing can load.
GLINTFX_TEST(zero_parts_start_done) {
    loading_progress progress(0);
    GLINTFX_CHECK(progress.done());
    progress.advance(true);
    GLINTFX_CHECK_EQ(progress.parts_loaded, static_cast<std::uint32_t>(0));
    GLINTFX_CHECK(progress.done());
}

// L1 (e): the filled width is 400 * parts_loaded / K in whole pixels. With K = 8, 50 px per part,
// with no remainder. With K = 3 and two parts, 800 / 3 truncates to 266.
GLINTFX_TEST(filled_width_is_whole_pixels_of_the_400_px_bar) {
    loading_progress progress(k_parts);
    GLINTFX_CHECK_EQ(loading_example::filled_width_px(progress), static_cast<std::uint32_t>(0));
    for (std::uint32_t k = 1; k <= k_parts; ++k) {
        progress.advance(true);
        GLINTFX_CHECK_EQ(loading_example::filled_width_px(progress), 50 * k);
    }

    loading_progress thirds(3);
    thirds.advance(true);
    thirds.advance(true);
    GLINTFX_CHECK_EQ(loading_example::filled_width_px(thirds), static_cast<std::uint32_t>(266));
}

// L1 (f): a mixed sequence. Only the shown ticks count, in order.
GLINTFX_TEST(only_shown_ticks_count_in_an_alternating_sequence) {
    loading_progress progress(k_parts);
    std::uint32_t shown = 0;
    for (int tick = 0; tick < 10; ++tick) {
        const bool should_render = (tick % 2) == 1;
        progress.advance(should_render);
        if (should_render) {
            ++shown;
        }
        GLINTFX_CHECK_EQ(progress.parts_loaded, min_of(shown, k_parts));
    }
    GLINTFX_CHECK_EQ(progress.parts_loaded, static_cast<std::uint32_t>(5));
}
