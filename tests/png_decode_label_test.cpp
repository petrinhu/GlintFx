// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <string_view>
#include <vector>

#include "harness/check.hpp"
#include "harness/png_decode_kit.hpp"
#include "harness/test_registry.hpp"

// png_decode_label_test.cpp - IMG-PNG, the label of an rgba8 decode: what the deciding colour
// declaration says of its colour bytes. Linear light only when the deciding chunk declares it; sRGB
// in every other case, a file that declares nothing included. The kit has both labels, and each is
// checked against the kit's own label, which the generator took from the colour chunk of the file.

namespace {

using glintfx::test_support::decode_kit_all;
using glintfx::test_support::kit_check_record;
using glintfx::test_support::kit_decode;
using glintfx::test_support::kit_file;
using glintfx::test_support::kit_options;

std::size_t check_label(std::string_view label) {
    std::size_t checked = 0;
    for (const auto *record : decode_kit_all()) {
        if (record->refusal != "ok" || record->label != label) {
            continue;
        }
        GLINTFX_CHECK(kit_check_record(*record).empty());
        std::vector<std::byte> pixels;
        const auto decoded = kit_decode(kit_file(*record), kit_options(*record), pixels);
        GLINTFX_CHECK(decoded.has_value());
        GLINTFX_CHECK(decoded.value().pixel_format ==
                      (label == "linear" ? glintfx::gltfx_pixel_format::rgba8_linear_straight
                                         : glintfx::gltfx_pixel_format::rgba8_srgb_straight));
        ++checked;
    }
    return checked;
}

} // namespace

// P-26: each interpretation of the deciding colour declaration gives its label: linear light for a
// declared linear image, sRGB for every other. Both labels must be exercised by the kit.
GLINTFX_TEST(label_of_each_interpretation) {
    GLINTFX_CHECK(check_label("linear") > 0);
    GLINTFX_CHECK(check_label("srgb") > 0);
}
