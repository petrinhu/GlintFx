// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include "compression/zlib_envelope.hpp"

#include "compression/adler32.hpp"
#include "compression/inflate_field.hpp"

// zlib_envelope.cpp - the rules of RFC 1950 section 2.2, in the order zlib checks them.

namespace glintfx::compression::detail {

namespace {

constexpr std::uint32_t k_fdict_bit = 0x20U;
constexpr std::uint32_t k_byte_mask = 0xFFU;

} // namespace

void check_zlib_cmf(inflate_state &state) noexcept {
    const std::uint32_t cmf = state.field_value & k_byte_mask;
    if ((cmf & 0x0FU) != k_zlib_cm_deflate) {
        refuse(state, inflate_refusal::zlib_compression_method);
        return;
    }
    if ((cmf >> 4U) > k_zlib_max_cinfo) {
        refuse(state, inflate_refusal::zlib_window_size);
        return;
    }
    state.zlib_cmf = cmf;
    start_field(state, 8, inflate_phase::zlib_flg_check);
}

void check_zlib_flag(inflate_state &state) noexcept {
    const std::uint32_t flg = state.field_value & k_byte_mask;
    const std::uint32_t header = (state.zlib_cmf << 8U) | flg;
    if (header % k_zlib_header_check_modulus != 0) {
        refuse(state, inflate_refusal::zlib_header_check);
        return;
    }
    if ((flg & k_fdict_bit) != 0) {
        refuse(state, inflate_refusal::zlib_preset_dictionary);
        return;
    }
    start_field(state, 3, inflate_phase::block_header);
}

void check_zlib_adler(inflate_state &state) noexcept {
    const std::uint32_t wire = state.field_value;
    const std::uint32_t big_endian = ((wire & k_byte_mask) << 24U) |
                                     (((wire >> 8U) & k_byte_mask) << 16U) |
                                     (((wire >> 16U) & k_byte_mask) << 8U) | (wire >> 24U);
    if (state.verify_adler && big_endian != adler32_value(state.adler)) {
        refuse(state, inflate_refusal::adler32_mismatch);
        return;
    }
    state.adler_checked = state.verify_adler;
    state.phase = inflate_phase::done;
}

} // namespace glintfx::compression::detail
