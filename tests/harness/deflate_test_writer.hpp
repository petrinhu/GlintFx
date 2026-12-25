// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

// deflate_test_writer.hpp - a bit writer for the inflate tests (IMG-INFLATE, TESTES.md). It builds
// the streams that the committed kit does not carry (distance 32768, stored 65535, malformed
// tables). The RFC rules it needs are written again here from RFC 1951, so the expected values come
// from the norm and the test's own arithmetic, never from the decoder under test.

namespace glintfx::test_support {

class deflate_test_writer {
  public:
    // Writes `count` bits of `value`, least significant bit first (RFC 1951 section 3.1.1).
    void bits(std::uint32_t value, unsigned count) {
        for (unsigned index = 0; index < count; ++index) {
            push_bit((value >> index) & 1U);
        }
    }

    // Writes a Huffman code of `length` bits, most significant bit first (RFC 1951 section 3.1.1).
    void code(std::uint32_t value, unsigned length) {
        for (unsigned index = length; index-- > 0;) {
            push_bit((value >> index) & 1U);
        }
    }

    // Pads with zero bits to the next byte boundary (stored blocks start aligned).
    void align() {
        while (used_ != 0) {
            push_bit(0);
        }
    }

    [[nodiscard]] const std::vector<std::uint8_t> &bytes() const { return bytes_; }

  private:
    void push_bit(std::uint32_t bit) {
        if (used_ == 0) {
            bytes_.push_back(0);
        }
        if (bit != 0) {
            bytes_.back() = static_cast<std::uint8_t>(bytes_.back() | (1U << used_));
        }
        used_ = (used_ + 1) % 8;
    }

    std::vector<std::uint8_t> bytes_;
    unsigned used_ = 0; // bits used in the last byte; 0 when the last byte is full or none exists
};

// RFC 1951 section 3.2.2: canonical codes from the lengths alone, in symbol order.
inline std::vector<std::uint32_t> canonical_codes(const std::vector<std::uint8_t> &lengths) {
    std::array<std::uint32_t, 16> count{};
    for (const std::uint8_t length : lengths) {
        if (length != 0) {
            ++count[length];
        }
    }
    std::array<std::uint32_t, 16> next{};
    std::uint32_t code = 0;
    for (std::size_t bits = 1; bits < 16; ++bits) {
        code = (code + count[bits - 1]) << 1U;
        next[bits] = code;
    }
    std::vector<std::uint32_t> codes(lengths.size(), 0);
    for (std::size_t symbol = 0; symbol < lengths.size(); ++symbol) {
        if (lengths[symbol] != 0) {
            codes[symbol] = next[lengths[symbol]]++;
        }
    }
    return codes;
}

// RFC 1951 section 3.2.6: the fixed literal/length code, written from its ranges.
inline void write_fixed_literal(deflate_test_writer &writer, std::uint32_t symbol) {
    if (symbol <= 143) {
        writer.code(0x30U + symbol, 8);
    } else if (symbol <= 255) {
        writer.code(0x190U + (symbol - 144U), 9);
    } else if (symbol <= 279) {
        writer.code(symbol - 256U, 7);
    } else {
        writer.code(0xC0U + (symbol - 280U), 8);
    }
}

// RFC 1951 section 3.2.6: the fixed distance code is the symbol itself, five bits.
inline void write_fixed_distance(deflate_test_writer &writer, std::uint32_t symbol) {
    writer.code(symbol, 5);
}

// One code-length alphabet item of a dynamic header: a symbol, then its extra bits (RFC
// 1951 3.2.7).
struct codelength_item {
    std::uint8_t symbol;
    std::uint32_t extra;
    unsigned extra_bits;
};

// RFC 1951 section 3.2.7: the order in which the code length code lengths are sent.
inline constexpr std::array<std::uint8_t, 19> k_test_codelength_order = {
    16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};

// Writes HLIT, HDIST, HCLEN (all 19 code length code lengths sent), then the items. The caller
// writes BFINAL and BTYPE first. `codelength_lengths` is indexed by symbol and has 19 entries.
inline void write_dynamic_header(deflate_test_writer &writer, unsigned hlit, unsigned hdist,
                                 const std::vector<std::uint8_t> &codelength_lengths,
                                 const std::vector<codelength_item> &items) {
    writer.bits(hlit - 257U, 5);
    writer.bits(hdist - 1U, 5);
    writer.bits(15U, 4); // HCLEN - 4 = 15: all 19 entries follow
    for (const std::uint8_t symbol : k_test_codelength_order) {
        writer.bits(codelength_lengths[symbol], 3);
    }
    const std::vector<std::uint32_t> codes = canonical_codes(codelength_lengths);
    for (const codelength_item &item : items) {
        writer.code(codes[item.symbol], codelength_lengths[item.symbol]);
        writer.bits(item.extra, item.extra_bits);
    }
}

} // namespace glintfx::test_support
