// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <print>
#include <span>
#include <string_view>

#include "harness/check.hpp"
#include "harness/hostile_fixture.hpp"
#include "harness/png_chunk_builder.hpp"
#include "harness/test_registry.hpp"

// png_chunk_builder_test.cpp - IMG-PNG-CHUNKS, commit 1, decision D-WP1-0165. Anchors the test-side
// CRC (tests/harness/png_chunk_builder.hpp, bit by bit, no table) to the independent oracle: the
// checksums that the kit's generator wrote with zlib.crc32. Every chunk of every committed PNG
// fixture must have the checksum the builder computes over the same type and data. The count of the
// fixtures comes from the array, never a literal (the test prints it, GL-40).

namespace glintfx::test_support {
#include "fixtures/png/png_fixtures.inc"
} // namespace glintfx::test_support

namespace {

using glintfx::test_support::png_builder_crc_bitwise;

// Reads the big-endian 32-bit value at `at`; the caller has checked the bounds.
std::uint32_t read_be32(std::span<const std::uint8_t> file, std::size_t at) {
    return (static_cast<std::uint32_t>(file[at]) << 24U) |
           (static_cast<std::uint32_t>(file[at + 1]) << 16U) |
           (static_cast<std::uint32_t>(file[at + 2]) << 8U) |
           static_cast<std::uint32_t>(file[at + 3]);
}

// Checks every chunk of one fixture against the builder's CRC. Returns how many chunks it checked;
// a chunk whose checksum does not match fails the case at once.
std::size_t check_fixture_chunks(const glintfx::test_support::png_hostile_fixture &fixture) {
    const auto file = fixture.file;
    std::size_t checked = 0;
    std::size_t at = 8;
    while (at + 12 <= file.size()) {
        const std::size_t length = read_be32(file, at);
        const std::size_t body_end = at + 8 + length;
        GLINTFX_CHECK(body_end + 4 <= file.size());
        const auto type_and_data = std::as_bytes(file.subspan(at + 4, body_end - (at + 4)));
        GLINTFX_CHECK_EQ(png_builder_crc_bitwise(type_and_data), read_be32(file, body_end));
        ++checked;
        const bool is_iend =
            std::string_view(reinterpret_cast<const char *>(&file[at + 4]), 4) == "IEND";
        at = body_end + 4;
        if (is_iend) {
            break;
        }
    }
    return checked;
}

} // namespace

GLINTFX_TEST(builder_crc_matches_every_kit_chunk) {
    std::size_t fixtures = 0;
    std::size_t chunks = 0;
    for (const auto &fixture : glintfx::test_support::k_png_fixtures) {
        chunks += check_fixture_chunks(fixture);
        ++fixtures;
    }
    std::println("builder_crc_matches_every_kit_chunk: fixtures={} chunks={}", fixtures, chunks);
    GLINTFX_CHECK(fixtures > 0);
    GLINTFX_CHECK(chunks > fixtures);
}
