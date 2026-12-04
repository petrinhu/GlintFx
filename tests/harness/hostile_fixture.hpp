// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

// hostile_fixture.hpp - the two record types that the generated fixture headers fill
// (tests/fixtures/png/png_fixtures.inc and tests/fixtures/inflate/inflate_fixtures.inc,
// written by tests/tools/hostile_kit_generate.py). IMG-HOSTILE-KIT.
//
// The records hold only data: the bytes of each fixture, and the source values the
// decoder has to reproduce. For PNG the source is the sample grid itself, never the output
// of a decoder: `samples` holds one value per channel per pixel, in PNG order (the palette
// index for colour type 3), as std::uint16_t. `palette` is the RGB table (empty when the
// type has none) and `trns` is the transparency data (palette alpha per entry, or the
// transparent sample for grey and RGB), empty where there is none.
//
// For inflate, `zlib_wrapped` selects the RFC 1950 envelope (false = raw RFC 1951 deflate),
// `accepted` is the verdict of the zlib oracle that generated the file (true when zlib
// inflated it to the end), and `expected` is the output of an accepted stream (empty when
// it is refused, or when the valid stream really is empty).

namespace glintfx::test_support {

struct png_hostile_fixture {
    std::string_view name;
    std::span<const std::uint8_t> file;
    std::uint32_t width{};
    std::uint32_t height{};
    std::uint8_t color_type{};
    std::uint8_t bit_depth{};
    std::span<const std::uint16_t> samples;
    std::span<const std::uint8_t> palette;
    std::span<const std::uint16_t> trns;
};

struct inflate_hostile_fixture {
    std::string_view name;
    std::span<const std::uint8_t> stream;
    bool zlib_wrapped{};
    bool accepted{};
    std::span<const std::uint8_t> expected;
};

} // namespace glintfx::test_support
