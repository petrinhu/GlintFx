// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "compression/crc32.hpp"

#include <array>

namespace glintfx::compression {
namespace {

// The reflected polynomial of PNG 3 section 5.5 (ISO 3309 CRC-32).
inline constexpr std::uint32_t k_crc32_polynomial = 0xEDB88320U;

// One table entry: the CRC of the byte `index` after eight shifts, built at compile time.
constexpr std::uint32_t crc32_table_entry(std::uint32_t index) noexcept {
    std::uint32_t value = index;
    for (int bit = 0; bit < 8; ++bit) {
        value = (value & 1U) != 0U ? (value >> 1U) ^ k_crc32_polynomial : value >> 1U;
    }
    return value;
}

constexpr std::array<std::uint32_t, 256> make_crc32_table() noexcept {
    std::array<std::uint32_t, 256> table{};
    for (std::uint32_t index = 0; index < table.size(); ++index) {
        table[index] = crc32_table_entry(index);
    }
    return table;
}

inline constexpr std::array<std::uint32_t, 256> k_crc32_table = make_crc32_table();

} // namespace

std::uint32_t crc32_feed(std::uint32_t state, std::span<const std::byte> bytes) noexcept {
    for (const std::byte byte : bytes) {
        const auto index =
            static_cast<std::uint32_t>((state ^ std::to_integer<std::uint32_t>(byte)) & 0xFFU);
        state = k_crc32_table[index] ^ (state >> 8U);
    }
    return state;
}

std::uint32_t crc32(std::span<const std::byte> bytes) noexcept {
    return crc32_finish(crc32_feed(crc32_initial, bytes));
}

} // namespace glintfx::compression
