// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdint>

#include "harness/check.hpp"
#include "harness/png_decode_kit.hpp"
#include "harness/test_registry.hpp"

// png_depth_scale_test.cpp - IMG-PNG, the scale of each sample to 8 bits. A 16-bit sample becomes 8
// bits by floor(sample * 255 / 65535 + 0.5) (PNG 3, section 13.12); 1, 2 and 4-bit samples scale
// exactly by 255, 85 and 17. The kit holds the 16-bit records and the small-depth records; each
// digest is the oracle's.

namespace {

using glintfx::test_support::decode_kit_all;
using glintfx::test_support::kit_check_record;

std::size_t check_depth(std::uint8_t depth) {
    std::size_t checked = 0;
    for (const auto *record : decode_kit_all()) {
        if (record->refusal != "ok" || record->bit_depth != depth) {
            continue;
        }
        GLINTFX_CHECK(kit_check_record(*record).empty());
        ++checked;
    }
    return checked;
}

} // namespace

// P-17: every 16-bit sample value, by the rounding of section 13.12, in the kit's 16-bit records.
GLINTFX_TEST(every_16_bit_sample_value_by_section_13_12) { GLINTFX_CHECK(check_depth(16) > 0); }

// P-18: the samples of 1, 2 and 4 bits scale exactly, each depth on its own.
GLINTFX_TEST(small_depth_samples_scale_exactly) {
    GLINTFX_CHECK(check_depth(1) > 0);
    GLINTFX_CHECK(check_depth(2) > 0);
    GLINTFX_CHECK(check_depth(4) > 0);
}
