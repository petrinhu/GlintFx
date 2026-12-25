// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

#include "compression/adler32.hpp"
#include "compression/inflate_begin.hpp"
#include "compression/inflate_state.hpp"
#include "compression/zlib_envelope.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// inflate_zlib_test.cpp - IMG-INFLATE, commit 3 (TODO.md; GODS_LAWS.md GL-20 red first). The RFC
// 1950 envelope, one refusal per rule of section 2.2: CM, CINFO, FCHECK, FDICT, and the Adler-32
// trailer read big-endian and compared only when the caller asks for it.

using glintfx::compression::detail::check_zlib_adler;
using glintfx::compression::detail::check_zlib_cmf;
using glintfx::compression::detail::check_zlib_flag;
using glintfx::compression::detail::inflate_begin;
using glintfx::compression::detail::inflate_phase;
using glintfx::compression::detail::inflate_refusal;
using glintfx::compression::detail::inflate_state;

namespace {

inflate_state zlib_state(bool verify) {
    inflate_state state;
    inflate_begin(state, true, verify);
    return state;
}

} // namespace

// RFC 1950 2.2: CM = 8 is deflate; 7 is refused. CMF 0x77 has CM 7.
GLINTFX_TEST(zlib_cm_other_than_8_is_refused) {
    inflate_state state = zlib_state(true);
    state.field_value = 0x77;
    check_zlib_cmf(state);
    GLINTFX_CHECK(state.phase == inflate_phase::refused);
    GLINTFX_CHECK(state.refusal == inflate_refusal::zlib_compression_method);
}

// RFC 1950 2.2: CINFO above 7 is not allowed. CMF 0x88 has CM 8 and CINFO 8.
GLINTFX_TEST(zlib_cinfo_above_7_is_refused) {
    inflate_state state = zlib_state(true);
    state.field_value = 0x88;
    check_zlib_cmf(state);
    GLINTFX_CHECK(state.refusal == inflate_refusal::zlib_window_size);
}

// 0x78 is CM 8, CINFO 7: accepted, and the next field is FLG.
GLINTFX_TEST(zlib_valid_cmf_moves_on_to_the_flag_byte) {
    inflate_state state = zlib_state(true);
    state.field_value = 0x78;
    check_zlib_cmf(state);
    GLINTFX_CHECK(state.phase == inflate_phase::read_field);
    GLINTFX_CHECK(state.field_next == inflate_phase::zlib_flg_check);
}

// 0x789C is the usual header (FCHECK passes). 0x789E is off by one: 30878 is not a multiple of 31.
GLINTFX_TEST(zlib_fcheck_must_make_the_header_a_multiple_of_31) {
    inflate_state good = zlib_state(true);
    good.zlib_cmf = 0x78;
    good.field_value = 0x9C;
    check_zlib_flag(good);
    GLINTFX_CHECK(good.field_next == inflate_phase::block_header);
    GLINTFX_CHECK(good.refusal == inflate_refusal::none);

    inflate_state bad = zlib_state(true);
    bad.zlib_cmf = 0x78;
    bad.field_value = 0x9E;
    check_zlib_flag(bad);
    GLINTFX_CHECK(bad.refusal == inflate_refusal::zlib_header_check);
}

// FDICT is bit 5 of FLG. 0x78BB is a multiple of 31 with FDICT set, so it is refused as a preset
// dictionary.
GLINTFX_TEST(zlib_fdict_is_refused_as_a_preset_dictionary) {
    inflate_state state = zlib_state(true);
    state.zlib_cmf = 0x78;
    state.field_value = 0xBB;
    check_zlib_flag(state);
    GLINTFX_CHECK(state.refusal == inflate_refusal::zlib_preset_dictionary);
}

// The trailer is the Adler-32 of "Wikipedia", 0x11E60398, stored big-endian: the bytes 11 E6 03 98
// read least significant first into the field give 0x9803E611.
GLINTFX_TEST(zlib_trailer_is_read_big_endian_and_matches_the_sum) {
    inflate_state state = zlib_state(true);
    const std::string_view text = "Wikipedia";
    for (const char symbol : text) {
        glintfx::compression::detail::adler32_update_byte(state.adler,
                                                          static_cast<std::uint8_t>(symbol));
    }
    state.field_value = 0x9803E611U;
    check_zlib_adler(state);
    GLINTFX_CHECK(state.refusal == inflate_refusal::none);
    GLINTFX_CHECK(state.phase == inflate_phase::done);
    GLINTFX_CHECK(state.adler_checked);
}

// A wrong trailer is refused when the caller asks for the check.
GLINTFX_TEST(zlib_adler_mismatch_is_refused_when_verification_is_requested) {
    inflate_state state = zlib_state(true);
    state.field_value = 0x12345678U;
    check_zlib_adler(state);
    GLINTFX_CHECK(state.refusal == inflate_refusal::adler32_mismatch);
}

// Without the request the trailer is read and not compared: the stream ends, and adler_checked says
// so.
GLINTFX_TEST(zlib_adler_is_not_compared_when_verification_is_not_requested) {
    inflate_state state = zlib_state(false);
    state.field_value = 0x12345678U;
    check_zlib_adler(state);
    GLINTFX_CHECK(state.refusal == inflate_refusal::none);
    GLINTFX_CHECK(state.phase == inflate_phase::done);
    GLINTFX_CHECK(!state.adler_checked);
}
