// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

// png_decode_fixture.hpp - the record that the generated fixture kit
// tests/fixtures/png_decode/png_decode_fixtures.inc fills (written by
// tests/tools/hostile_kit_generate.py, IMG-PNG commit 1). IMG-PNG kit.
//
// The records hold only data, and the expected values never come from a decoder:
//   - `samples`, `palette` and `trns` are the SOURCE values the generator chose, in PNG order
//     (the palette index for colour type 3), as std::uint16_t; empty where the record has none.
//   - `rgba8_fnv1a64` is the FNV-1a 64-bit digest of the expected rgba8 bytes (PNG 3 section
//     13.12 for 16 bits, exact 1/2/4-bit scaling); 0 when the record has no expected output.
//   - `refusal` names the refusal the decoder must give: "ok" for success, "<code>:<ficha>"
//     for a refusal by the walk or the decoder, or "internal:<rule>" for a refusal inside the
//     inflate, which the decoder maps to a ficha in its own table.
//   - `offset` is the declared byte_offset() of that refusal (0 when the ficha has none).
//   - `verify_checksums` is the real option value (the API default is true).
//   - `options` names the limits in force: "default" (2^24 per side, 2^28 pixels) or
//     "max_2_31_1" (the widest limits).
//   - `label` is the declared interpretation label: "srgb", "linear", or "-" when none applies.
//   - `zlib_verdict` is the oracle verdict on the exact IDAT bytes: "ok", "error",
//     "incomplete", or "-" when the record has no stream. A verdict of "ok" followed by
//     " unused=<n>" says the stream ends <n> bytes before the IDAT bytes do.

namespace glintfx::test_support {

struct png_decode_fixture {
    std::string_view name;
    std::span<const std::uint8_t> file;
    std::uint32_t width{};
    std::uint32_t height{};
    std::uint8_t color_type{};
    std::uint8_t bit_depth{};
    std::span<const std::uint16_t> samples;
    std::span<const std::uint8_t> palette;
    std::span<const std::uint16_t> trns;
    std::uint64_t rgba8_fnv1a64{};
    std::string_view group;
    std::string_view refusal;
    std::size_t offset{};
    bool verify_checksums{};
    std::string_view options;
    std::string_view label;
    std::string_view zlib_verdict;
};

// The legacy digests: one entry per fixture of png_fixtures.inc, with the FNV-1a 64-bit digest of
// its expected rgba8 bytes (the same value the manifest carries as a `digest` row).
struct png_legacy_digest {
    std::string_view name;
    std::uint64_t rgba8_fnv1a64{};
};

} // namespace glintfx::test_support
