// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "compression/crc32.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// crc32_test.cpp - IMG-PNG-CHUNKS, commit 1 (GODS_LAWS.md GL-20: red before green). Proves the
// CRC-32 of PNG 3 section 5.5 (the reflected polynomial 0xEDB88320) against values the
// specification and the zlib reference give. The expected values are written here, never read back
// from the implementation.

namespace {

std::span<const std::byte> as_bytes_of(std::string_view text) {
    return std::as_bytes(std::span<const char>(text.data(), text.size()));
}

} // namespace

// The check value of CRC-32 (ISO 3309 / PNG 3 section 5.5): "123456789" gives 0xCBF43926.
GLINTFX_TEST(crc32_check_value) {
    GLINTFX_CHECK_EQ(glintfx::compression::crc32(as_bytes_of("123456789")), 0xCBF43926U);
}

// The CRC of no bytes is zero: the final XOR of 0xFFFFFFFF cancels the initial value.
GLINTFX_TEST(crc32_empty_is_zero) {
    GLINTFX_CHECK_EQ(glintfx::compression::crc32(std::span<const std::byte>{}), 0U);
}

// Feeding the bytes in pieces gives the same CRC as feeding them at once: the state carries over.
GLINTFX_TEST(crc32_split_equals_whole) {
    const auto whole = glintfx::compression::crc32(as_bytes_of("IEND and more bytes"));
    auto state = glintfx::compression::crc32_initial;
    state = glintfx::compression::crc32_feed(state, as_bytes_of("IEND and "));
    state = glintfx::compression::crc32_feed(state, as_bytes_of("more bytes"));
    GLINTFX_CHECK_EQ(glintfx::compression::crc32_finish(state), whole);
}

// The CRC of an IEND chunk with no data, the 12-byte trailer every PNG ends with, is 0xAE426082.
GLINTFX_TEST(crc32_iend_block) {
    GLINTFX_CHECK_EQ(glintfx::compression::crc32(as_bytes_of("IEND")), 0xAE426082U);
}
