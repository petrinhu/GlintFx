// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "image/png_idat_source.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// png_idat_source_unit_test.cpp - IMG-PNG, the byte source of the inflate: the data of the IDAT
// chunks in file order, with their headers skipped, an empty IDAT skipped, and the others ignored.

namespace {

using glintfx::image::detail::png_idat_source;

// 8 signature bytes, then: IDAT(3, "abc"), IDAT(0), tEXt(2, "xy"), IDAT(2, "de"), IEND(0).
constexpr std::array<std::byte, 8 + 15 + 12 + 14 + 14 + 12> k_file = [] {
    std::array<std::byte, 8 + 15 + 12 + 14 + 14 + 12> bytes{};
    std::size_t at = 8;
    const auto chunk = [&](char a, char b, char c, char d, std::uint32_t length, const char *data) {
        bytes[at + 3] = std::byte{static_cast<std::uint8_t>(length)};
        bytes[at + 4] = std::byte{static_cast<std::uint8_t>(a)};
        bytes[at + 5] = std::byte{static_cast<std::uint8_t>(b)};
        bytes[at + 6] = std::byte{static_cast<std::uint8_t>(c)};
        bytes[at + 7] = std::byte{static_cast<std::uint8_t>(d)};
        for (std::uint32_t i = 0; i < length; ++i) {
            bytes[at + 8 + i] = std::byte{static_cast<std::uint8_t>(data[i])};
        }
        at += 12 + length;
    };
    chunk('I', 'D', 'A', 'T', 3, "abc");
    chunk('I', 'D', 'A', 'T', 0, "");
    chunk('t', 'E', 'X', 't', 2, "xy");
    chunk('I', 'D', 'A', 'T', 2, "de");
    chunk('I', 'E', 'N', 'D', 0, "");
    return bytes;
}();

} // namespace

// The source yields "abc", then skips the empty IDAT and the tEXt, then yields "de", and ends.
GLINTFX_TEST(idat_source_yields_data_skips_headers_and_empty_chunks) {
    const std::span<const std::byte> file(k_file.data(), k_file.size());
    png_idat_source source(file, 8);
    const auto first = source.peek();
    GLINTFX_CHECK(first.size() == 3 && first[0] == std::byte{'a'});
    source.advance(3);
    const auto second = source.peek();
    GLINTFX_CHECK(second.size() == 2 && second[0] == std::byte{'d'} && second[1] == std::byte{'e'});
    source.advance(2);
    GLINTFX_CHECK(source.peek().empty());
}
