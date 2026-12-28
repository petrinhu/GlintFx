// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <print>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "compression/inflate_begin.hpp"
#include "compression/inflate_machine.hpp"
#include "compression/inflate_state.hpp"

#include "harness/check.hpp"
#include "harness/deflate_test_writer.hpp"
#include "harness/hostile_fixture.hpp"
#include "harness/inflate_declared_divergences.hpp"
#include "harness/test_registry.hpp"

// inflate_blocks_test.cpp - IMG-INFLATE, commit 2 (TODO.md; GODS_LAWS.md GL-20 red first). The
// three block types, the copy with overlap, the window (distance 32768 only after 32768 bytes), the
// 284 with extra 31 (D-WP1-0059), the refusals of the table builds, and the cut of the kit in every
// byte, every bit and every split of the input. Streams not in the kit come from
// deflate_test_writer, and their expected output is computed here by definition.

namespace glintfx::test_support {
#include "fixtures/inflate/inflate_fixtures.inc"
} // namespace glintfx::test_support

namespace {

using glintfx::compression::detail::inflate_refusal;
using glintfx::compression::detail::inflate_result;
using glintfx::compression::detail::inflate_run;
using glintfx::compression::detail::inflate_state;
using glintfx::compression::detail::inflate_status;
using glintfx::compression::detail::inflate_work;
using glintfx::compression::detail::k_inflate_table_work_max;
using glintfx::test_support::codelength_item;
using glintfx::test_support::deflate_test_writer;

// The input of the tests: a fixed byte span whose unread part is peek(); advance() moves it.
struct span_source {
    std::span<const std::byte> data;
    std::size_t taken = 0;

    [[nodiscard]] std::span<const std::byte> peek() const noexcept { return data.subspan(taken); }
    void advance(std::size_t count) noexcept { taken += count; }
};

// The input revealed in pieces: only [0, visible) is available until reveal() is called.
struct chunked_source {
    std::span<const std::byte> data;
    std::size_t visible = 0;
    std::size_t taken = 0;

    [[nodiscard]] std::span<const std::byte> peek() const noexcept {
        return data.first(visible).subspan(taken);
    }
    void advance(std::size_t count) noexcept { taken += count; }
};

struct decoded {
    inflate_status status{};
    inflate_refusal refusal{};
    std::vector<std::uint8_t> output;
};

std::span<const std::byte> as_input(const std::vector<std::uint8_t> &bytes) {
    return std::as_bytes(std::span<const std::uint8_t>(bytes));
}

// Oracle dump (ajuste-284 §3): when GLINTFX_ORACLE_DUMP_DIR is set, each stream built by this file
// is written to <dir>/<case>.bin, so the zlib oracle judges the very bytes that the case decodes.
// Unset (the normal run), nothing is written.
// The std::getenv() call itself is compiled out on Windows: the oracle dump runs only on the
// Linux CI server (GL-45), so a Windows build never takes this path. MSVC flags std::getenv()
// as C4996 under /W4, which -DGLINTFX_WERROR=ON escalates to a build failure.
void dump_for_oracle(std::string_view name, const std::vector<std::uint8_t> &stream) {
#if defined(_WIN32)
    static_cast<void>(name);
    static_cast<void>(stream);
#else
    const char *dir = std::getenv("GLINTFX_ORACLE_DUMP_DIR");
    if (dir == nullptr) {
        return;
    }
    std::ofstream file(std::string(dir) + "/" + std::string(name) + ".bin", std::ios::binary);
    file.write(reinterpret_cast<const char *>(stream.data()),
               static_cast<std::streamsize>(stream.size()));
#endif
}

// Decodes a raw deflate stream in one call with a large output span.
decoded decode_raw(std::string_view name, const std::vector<std::uint8_t> &stream) {
    dump_for_oracle(name, stream);
    const auto state = std::make_unique<inflate_state>();
    span_source source{as_input(stream)};
    std::vector<std::byte> out(200000);
    const inflate_result result = inflate_run(*state, source, out);
    decoded done{result.status, state->refusal, {}};
    for (std::size_t index = 0; index < result.written; ++index) {
        done.output.push_back(std::to_integer<std::uint8_t>(out[index]));
    }
    return done;
}

std::vector<std::uint8_t> pattern(std::size_t length, std::uint32_t seed) {
    std::vector<std::uint8_t> bytes(length);
    for (std::size_t index = 0; index < length; ++index) {
        bytes[index] = static_cast<std::uint8_t>((index * 31U + seed) & 0xFFU);
    }
    return bytes;
}

// Writes a stored block of `data` (aligned LEN and NLEN, then the bytes), with BFINAL as given.
void write_stored(deflate_test_writer &writer, bool final_block,
                  const std::vector<std::uint8_t> &data) {
    writer.bits(final_block ? 1U : 0U, 1);
    writer.bits(0, 2);
    writer.align();
    writer.bits(static_cast<std::uint32_t>(data.size()), 16);
    writer.bits(static_cast<std::uint32_t>(~data.size() & 0xFFFFU), 16);
    for (const std::uint8_t value : data) {
        writer.bits(value, 8);
    }
}

// Starts a fixed block (BTYPE 01); the caller writes its symbols and the end of block (256).
void begin_fixed(deflate_test_writer &writer, bool final_block) {
    writer.bits(final_block ? 1U : 0U, 1);
    writer.bits(1, 2);
}

void end_fixed(deflate_test_writer &writer) {
    glintfx::test_support::write_fixed_literal(writer, 256);
}

// The fixed length symbol 257 (length 3) and 285 (length 258): no extra bits.
void write_match_three(deflate_test_writer &writer) {
    glintfx::test_support::write_fixed_literal(writer, 257);
}

} // namespace

// RFC 1951 3.2.4: a stored block of length 0 that is final gives done and no output.
// oracle: sha256=f067985d352d2da6dfaef4844a66d06c5371ecbd9530a4d195ac599fef8b3427
// zlib=1.3.1.zlib-ng verdict=ok 0; ours=done
GLINTFX_TEST(stored_empty_final_block_is_done_with_no_output) {
    deflate_test_writer writer;
    write_stored(writer, true, {});
    const decoded result =
        decode_raw("stored_empty_final_block_is_done_with_no_output", writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::done);
    GLINTFX_CHECK(result.output.empty());
}

// RFC 1951 2: a stored block holds up to 65,535 bytes; every byte is copied.
// oracle: sha256=9eb03c647965b2e62a24540112437b5446e7d4d102024dd98f34a9dc080d890b
// zlib=1.3.1.zlib-ng verdict=ok 65535; ours=done
GLINTFX_TEST(stored_block_of_65535_bytes_is_copied_in_full) {
    const std::vector<std::uint8_t> data = pattern(65535, 7);
    deflate_test_writer writer;
    write_stored(writer, true, data);
    const decoded result =
        decode_raw("stored_block_of_65535_bytes_is_copied_in_full", writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::done);
    GLINTFX_CHECK(result.output == data);
}

// RFC 1951 3.2.4: NLEN must be the one's complement of LEN; a mismatch is refused.
// oracle: sha256=c97e2dab746300ce2a6ae608f24a68f04e2faf4a92a9b100f7d70daf4ed80637
// zlib=1.3.1.zlib-ng verdict=error error: invalid stored block lengths; ours=refused stored_length_
GLINTFX_TEST(stored_length_that_is_not_the_complement_of_nlen_is_refused) {
    deflate_test_writer writer;
    writer.bits(1, 1);
    writer.bits(0, 2);
    writer.align();
    writer.bits(3, 16);
    writer.bits(3, 16);
    const decoded result =
        decode_raw("stored_length_that_is_not_the_complement_of_nlen_is_refused", writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::stored_length_mismatch);
}

// RFC 1951 3.2.3: BTYPE 11 is reserved and refused.
// oracle: sha256=ca358758f6d27e6cf45272937977a748fd88391db679ceda7dc7bf1f005ee879
// zlib=1.3.1.zlib-ng verdict=error error: invalid block type; ours=refused block_type_reserved
GLINTFX_TEST(block_type_three_is_refused_as_reserved) {
    deflate_test_writer writer;
    writer.bits(1, 1);
    writer.bits(3, 2);
    const decoded result = decode_raw("block_type_three_is_refused_as_reserved", writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::block_type_reserved);
}

// RFC 1951 3.2.6: fixed block with three literals, then the end of block.
// oracle: sha256=7ce573d21753aedbe7d6d1f5893e3f1265a35b9b51e42a154174a4ce9602ae39
// zlib=1.3.1.zlib-ng verdict=ok 3; ours=done
GLINTFX_TEST(fixed_literals_decode_to_their_bytes) {
    deflate_test_writer writer;
    begin_fixed(writer, true);
    for (const std::uint32_t value : {0x61U, 0x62U, 0x63U}) {
        glintfx::test_support::write_fixed_literal(writer, value);
    }
    end_fixed(writer);
    const decoded result = decode_raw("fixed_literals_decode_to_their_bytes", writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::done);
    GLINTFX_CHECK(result.output == (std::vector<std::uint8_t>{0x61, 0x62, 0x63}));
}

// RFC 1951 3.2.3: a match of length 258 at distance 1 copies the previous byte with overlap.
// oracle: sha256=ca7a71186c792efe930afa46a6784304f3132dc94aedef316ab9282cca9cc4c8
// zlib=1.3.1.zlib-ng verdict=ok 259; ours=done
GLINTFX_TEST(fixed_match_length_258_at_distance_1_overlaps_the_output) {
    deflate_test_writer writer;
    begin_fixed(writer, true);
    glintfx::test_support::write_fixed_literal(writer, 0x61);
    glintfx::test_support::write_fixed_literal(writer, 285); // length 258, no extra bits
    glintfx::test_support::write_fixed_distance(writer, 0);  // distance 1
    end_fixed(writer);
    const decoded result =
        decode_raw("fixed_match_length_258_at_distance_1_overlaps_the_output", writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::done);
    GLINTFX_CHECK_EQ(result.output.size(), std::size_t{259});
    GLINTFX_CHECK(result.output == std::vector<std::uint8_t>(259, 0x61));
}

// Length 3 at distance 3: "abc" followed by its own copy.
// oracle: sha256=3cb9113e626857e54739239e28b93eb487b4d899a87f5506448e185258f4ee2d
// zlib=1.3.1.zlib-ng verdict=ok 6; ours=done
GLINTFX_TEST(fixed_match_length_3_at_distance_3_repeats_the_three_bytes) {
    deflate_test_writer writer;
    begin_fixed(writer, true);
    for (const std::uint32_t value : {0x61U, 0x62U, 0x63U}) {
        glintfx::test_support::write_fixed_literal(writer, value);
    }
    write_match_three(writer);
    glintfx::test_support::write_fixed_distance(writer, 2); // distance 3
    end_fixed(writer);
    const decoded result =
        decode_raw("fixed_match_length_3_at_distance_3_repeats_the_three_bytes", writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::done);
    GLINTFX_CHECK(result.output == (std::vector<std::uint8_t>{0x61, 0x62, 0x63, 0x61, 0x62, 0x63}));
}

// RFC 1951 3.2.5: distance 32768 is valid once 32768 bytes have been produced. Symbol 29 has base
// 24577 and 13 extra bits; 32768 - 24577 = 8191.
// oracle: sha256=3621d6326f211b28006139d70057372fe11f74d958ccdf26ac1c2f2676b26d23
// zlib=1.3.1.zlib-ng verdict=ok 32771; ours=done
GLINTFX_TEST(distance_32768_is_valid_after_32768_bytes) {
    const std::vector<std::uint8_t> data = pattern(32768, 3);
    deflate_test_writer writer;
    write_stored(writer, false, data);
    begin_fixed(writer, true);
    write_match_three(writer);
    glintfx::test_support::write_fixed_distance(writer, 29);
    writer.bits(8191U, 13);
    end_fixed(writer);
    const decoded result = decode_raw("distance_32768_is_valid_after_32768_bytes", writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::done);
    GLINTFX_CHECK_EQ(result.output.size(), std::size_t{32768 + 3});
    GLINTFX_CHECK(std::vector<std::uint8_t>(result.output.begin() + 32768, result.output.end()) ==
                  std::vector<std::uint8_t>(data.begin(), data.begin() + 3));
}

// The same distance with one byte less produced is refused: it reaches before the start.
// oracle: sha256=3919dff29848ba09acb571aa0c54d331ebb25851141e8996ee08f0f262d1234e
// zlib=1.3.1.zlib-ng verdict=error error: invalid distance too far back; ours=refused distance_too_
GLINTFX_TEST(distance_32768_with_only_32767_bytes_is_refused_too_far_back) {
    deflate_test_writer writer;
    write_stored(writer, false, pattern(32767, 3));
    begin_fixed(writer, true);
    write_match_three(writer);
    glintfx::test_support::write_fixed_distance(writer, 29);
    writer.bits(8191U, 13);
    end_fixed(writer);
    const decoded result =
        decode_raw("distance_32768_with_only_32767_bytes_is_refused_too_far_back", writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::distance_too_far_back);
}

// RFC 1951 3.2.6: distance symbols 30 and 31 never occur; symbol 30 is refused.
// oracle: sha256=4e29f8c4d0ed5c85ede06ef8c2b36d59394976aa0449cf46ba86b6f08e049318
// zlib=1.3.1.zlib-ng verdict=error error: invalid distance code; ours=refused distance_symbol_undef
GLINTFX_TEST(distance_symbol_30_is_refused) {
    deflate_test_writer writer;
    begin_fixed(writer, true);
    glintfx::test_support::write_fixed_literal(writer, 0x61);
    write_match_three(writer);
    glintfx::test_support::write_fixed_distance(writer, 30);
    const decoded result = decode_raw("distance_symbol_30_is_refused", writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::distance_symbol_undefined);
}

// RFC 1951 3.2.5: length symbols 286 and 287 are not lengths; 286 is refused.
// oracle: sha256=ba3f41a0f9a89d07b7bfb26e3ffd82f84e55de1ebf7f06b851ff7a52be3711b1
// zlib=1.3.1.zlib-ng verdict=error error: invalid literal/length code; ours=refused length_symbol_u
GLINTFX_TEST(length_symbol_286_is_refused) {
    deflate_test_writer writer;
    begin_fixed(writer, true);
    glintfx::test_support::write_fixed_literal(writer, 286);
    const decoded result = decode_raw("length_symbol_286_is_refused", writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::length_symbol_undefined);
}

// The leader's decision of 04/12/26 ("Recusar, pelo texto estrito"; D-WP1-0069): symbol 284 with
// extra 31 is 227 + 31 = 258, and only the symbol 285 gives length 258. The oracle (zlib) accepts
// this stream, which is the declared divergence of the kit (inflate_declared_divergences.hpp).
// oracle: sha256=d1c9f83eda015eb130d706622f28c7f5342e583d631ef9b5055aaf65cf1390c4
// zlib=1.3.1.zlib-ng verdict=ok 259; ours=refused length_symbol_undefined (declared)
GLINTFX_TEST(symbol_284_with_extra_31_is_refused_as_an_undefined_length) {
    deflate_test_writer writer;
    begin_fixed(writer, true);
    glintfx::test_support::write_fixed_literal(writer, 0x61);
    glintfx::test_support::write_fixed_literal(writer, 284);
    writer.bits(31U, 5);
    glintfx::test_support::write_fixed_distance(writer, 0);
    end_fixed(writer);
    const decoded result =
        decode_raw("symbol_284_with_extra_31_is_refused_as_an_undefined_length", writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::length_symbol_undefined);
}

// Boundary of the refusal above: symbol 284 with extra 30 is 227 + 30 = 257, still accepted. The
// output is one literal and 257 copies of it, computed here by definition.
// oracle: sha256=e2b6389fbaa5032de495ba55bf8f77222e758afb65b55b5bd959452ed9e5ba94
// zlib=1.3.1.zlib-ng verdict=ok 258; ours=done
GLINTFX_TEST(symbol_284_with_extra_30_is_accepted_as_length_257) {
    deflate_test_writer writer;
    begin_fixed(writer, true);
    glintfx::test_support::write_fixed_literal(writer, 0x61);
    glintfx::test_support::write_fixed_literal(writer, 284);
    writer.bits(30U, 5);
    glintfx::test_support::write_fixed_distance(writer, 0);
    end_fixed(writer);
    const decoded result =
        decode_raw("symbol_284_with_extra_30_is_accepted_as_length_257", writer.bytes());
    GLINTFX_CHECK(result.status == inflate_status::done);
    GLINTFX_CHECK(result.output == std::vector<std::uint8_t>(258, 0x61));
}

// Criterion (h): the state fits the ceiling and its size and alignment are the exported constants.
// The values are printed for the report of the slice.
GLINTFX_TEST(inflate_state_size_and_alignment_are_within_the_ceiling) {
    std::println("sizeof_inflate_state={} alignof_inflate_state={}",
                 glintfx::compression::detail::k_inflate_state_size,
                 glintfx::compression::detail::k_inflate_state_align);
    GLINTFX_CHECK(glintfx::compression::detail::k_inflate_state_size <=
                  glintfx::compression::detail::k_inflate_state_ceiling);
    GLINTFX_CHECK(glintfx::compression::detail::k_inflate_state_align == alignof(inflate_state));
}

// Dynamic blocks. Literal 0 and end of block (256) get one-bit codes, so the literal table is
// complete; the code length alphabet has symbols 0 and 1 of one bit each, also complete.
namespace {

// hlit = 257 with lengths[0] = 1, lengths[256] = 1 and zeros between: 257 code length symbols.
std::vector<codelength_item> literal_pair_items() {
    std::vector<codelength_item> items;
    items.push_back({1, 0, 0});
    for (int index = 1; index < 256; ++index) {
        items.push_back({0, 0, 0});
    }
    items.push_back({1, 0, 0});
    return items;
}

std::vector<std::uint8_t> one_bit_codelength_lengths() {
    std::vector<std::uint8_t> lengths(19, 0);
    lengths[0] = 1;
    lengths[1] = 1;
    return lengths;
}

decoded decode_dynamic(std::string_view name, const deflate_test_writer &writer) {
    return decode_raw(name, writer.bytes());
}

} // namespace

// RFC 1951 3.2.7: a one-bit distance code alone is the one incomplete set a stream may use. Two
// literal-0 symbols and the end of block decode from the one-bit literal codes.
// oracle: sha256=44a199fce0cd8db7f8ff787617baa254f4462b4b232b6d08c786ba46834dcf01
// zlib=1.3.1.zlib-ng verdict=ok 2; ours=done
GLINTFX_TEST(dynamic_block_with_single_one_bit_distance_code_is_accepted) {
    deflate_test_writer writer;
    writer.bits(1, 1);
    writer.bits(2, 2);
    auto items = literal_pair_items();
    items.push_back({1, 0, 0}); // distance: one code of length 1
    glintfx::test_support::write_dynamic_header(writer, 257, 1, one_bit_codelength_lengths(),
                                                items);
    writer.bits(0, 1); // literal 0
    writer.bits(0, 1); // literal 0
    writer.bits(1, 1); // end of block
    const decoded result =
        decode_dynamic("dynamic_block_with_single_one_bit_distance_code_is_accepted", writer);
    GLINTFX_CHECK(result.status == inflate_status::done);
    GLINTFX_CHECK(result.output == (std::vector<std::uint8_t>{0, 0}));
}

// RFC 1951 3.2.7 and zlib: three 2-bit distance codes leave a quarter unused, which is refused.
// oracle: sha256=4119b34227c2ecf41e4c34cdc67727d3230ae00cce6f996dc4f2445f78dd0958
// zlib=1.3.1.zlib-ng verdict=error error: invalid distances set; ours=refused code_incomplete
GLINTFX_TEST(distance_table_incomplete_outside_the_exception_is_refused) {
    deflate_test_writer writer;
    writer.bits(1, 1);
    writer.bits(2, 2);
    std::vector<std::uint8_t> codelength(19, 0);
    codelength[0] = 1; // symbol 0: 1 bit
    codelength[1] = 2; // symbol 1: 2 bits
    codelength[2] = 2; // symbol 2: 2 bits (1/2 + 1/4 + 1/4 = complete for the code length code)
    std::vector<codelength_item> items = literal_pair_items();
    items.push_back({2, 0, 0});
    items.push_back({2, 0, 0});
    items.push_back({2, 0, 0});
    glintfx::test_support::write_dynamic_header(writer, 257, 3, codelength, items);
    const decoded result =
        decode_dynamic("distance_table_incomplete_outside_the_exception_is_refused", writer);
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::code_incomplete);
}

// oracle: sha256=b19c955e49f35df6500d27da7799a18c77dee41752e43c7144e220feaedc3403
// zlib=1.3.1.zlib-ng verdict=error error: invalid distances set; ours=refused code_oversubscribed
GLINTFX_TEST(distance_table_oversubscribed_is_refused) {
    deflate_test_writer writer;
    writer.bits(1, 1);
    writer.bits(2, 2);
    auto items = literal_pair_items();
    items.push_back({1, 0, 0});
    items.push_back({1, 0, 0});
    items.push_back({1, 0, 0});
    glintfx::test_support::write_dynamic_header(writer, 257, 3, one_bit_codelength_lengths(),
                                                items);
    const decoded result = decode_dynamic("distance_table_oversubscribed_is_refused", writer);
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::code_oversubscribed);
}

// A literal table without symbol 256 cannot end its block.
// oracle: sha256=aba0395317db926bbe0f232e40c1c915c9f185568bf30dd54fc2133b4febebdc
// zlib=1.3.1.zlib-ng verdict=error error: invalid code -- missing end-of-block; ours=refused end_of
GLINTFX_TEST(literal_table_without_end_of_block_is_refused) {
    deflate_test_writer writer;
    writer.bits(1, 1);
    writer.bits(2, 2);
    std::vector<codelength_item> items = {{1, 0, 0}, {1, 0, 0}};
    for (int index = 2; index < 257; ++index) { // indices 2..256: 257 lengths in all
        items.push_back({0, 0, 0});
    }
    glintfx::test_support::write_dynamic_header(writer, 257, 1, one_bit_codelength_lengths(),
                                                items);
    const decoded result = decode_dynamic("literal_table_without_end_of_block_is_refused", writer);
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::end_of_block_missing);
}

// Code length symbol 16 repeats the previous length; with no previous length it is refused.
// oracle: sha256=a3fbcb914cb3e3759e5bf5b23c147864ce070d1ed90172004a13242d676077db
// zlib=1.3.1.zlib-ng verdict=error error: invalid bit length repeat; ours=refused repeat_without_pr
GLINTFX_TEST(repeat_16_without_previous_length_is_refused) {
    deflate_test_writer writer;
    writer.bits(1, 1);
    writer.bits(2, 2);
    std::vector<std::uint8_t> codelength(19, 0);
    codelength[0] = 2;
    codelength[1] = 2;
    codelength[16] = 2;
    codelength[18] = 2;
    const std::vector<codelength_item> items = {{16, 0, 2}};
    glintfx::test_support::write_dynamic_header(writer, 257, 1, codelength, items);
    const decoded result = decode_dynamic("repeat_16_without_previous_length_is_refused", writer);
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::repeat_without_previous);
}

// Code length symbol 18 repeats zeros 11 to 138 times (7 extra bits). Two of 138 pass the 258
// slots.
// oracle: sha256=4537526716951c4279fb199572dd3784166dfcd8f2d3c11eb2732d77d1266e45
// zlib=1.3.1.zlib-ng verdict=error error: invalid bit length repeat; ours=refused repeat_past_end
GLINTFX_TEST(repeat_18_past_the_end_of_the_lengths_is_refused) {
    deflate_test_writer writer;
    writer.bits(1, 1);
    writer.bits(2, 2);
    std::vector<std::uint8_t> codelength(19, 0);
    codelength[0] = 2;
    codelength[1] = 2;
    codelength[16] = 2;
    codelength[18] = 2;
    const std::vector<codelength_item> items = {{18, 127, 7}, {18, 127, 7}};
    glintfx::test_support::write_dynamic_header(writer, 257, 1, codelength, items);
    const decoded result =
        decode_dynamic("repeat_18_past_the_end_of_the_lengths_is_refused", writer);
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::repeat_past_end);
}

// The code length code itself: three codes of one bit are oversubscribed.
// oracle: sha256=8e47d0a6cca929c6f152827bde1abff1836cfa3c668544a66051bf5cdb5ba638
// zlib=1.3.1.zlib-ng verdict=error error: invalid code lengths set; ours=refused code_oversubscribe
GLINTFX_TEST(code_length_code_oversubscribed_is_refused) {
    deflate_test_writer writer;
    writer.bits(1, 1);
    writer.bits(2, 2);
    std::vector<std::uint8_t> codelength(19, 0);
    codelength[0] = 1;
    codelength[1] = 1;
    codelength[16] = 1;
    glintfx::test_support::write_dynamic_header(writer, 257, 1, codelength, {});
    const decoded result = decode_dynamic("code_length_code_oversubscribed_is_refused", writer);
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::code_oversubscribed);
}

// CVE-2005-2096: an incomplete or an oversubscribed code table is refused, never used. Three
// sub-cases, each breaking one table in its own way: a literal table with a single 2-bit code
// (incomplete), a distance table of three 1-bit codes (oversubscribed), and a literal table whose
// Kraft sum overflows only at length 15 (a classifier that misses the last length would call it
// incomplete). zlib refuses all three; the verdicts are in the oracle lines below.
// oracle a: sha256=d35817c1cba31759b118eae236d0298473a51623fbbfe87eacf74db731c7ddff
// zlib=1.3.1.zlib-ng verdict=error error: invalid literal/lengths set; ours=refused code_incomplete
// oracle b: sha256=2aed5abbbf7e29f9a9c3f563df0ad37905819ef37bc58952089f973f49b12478
// zlib=1.3.1.zlib-ng verdict=error error: invalid distances set; ours=refused code_oversubscribed
// oracle c: sha256=90908a70d25c3c47f57770db27964c7c2031b5ac130b509211efaf0f3ca74627
// zlib=1.3.1.zlib-ng verdict=error error: invalid literal/lengths set; ours=refused code_oversubscr
GLINTFX_TEST(cve_2005_2096_incomplete_and_oversubscribed_tables) {
    const std::string_view name = "cve_2005_2096_incomplete_and_oversubscribed_tables";
    {
        deflate_test_writer writer;
        writer.bits(1, 1);
        writer.bits(2, 2);
        std::vector<std::uint8_t> codelength(19, 0);
        codelength[0] = 1;
        codelength[1] = 2;
        codelength[2] = 2;
        // Literal 0 and literal 256 (end of block) both get length 2: one code of the two is
        // missing, so the table is incomplete and not merely without an end of block.
        std::vector<codelength_item> items;
        items.push_back({2, 0, 0});
        for (int index = 1; index < 256; ++index) {
            items.push_back({0, 0, 0});
        }
        items.push_back({2, 0, 0});
        items.push_back({0, 0, 0}); // the one distance length (HDIST = 1)
        glintfx::test_support::write_dynamic_header(writer, 257, 1, codelength, items);
        const decoded result = decode_dynamic(std::string(name) + "_a_incomplete_literal", writer);
        GLINTFX_CHECK(result.status == inflate_status::refused);
        GLINTFX_CHECK(result.refusal == inflate_refusal::code_incomplete);
    }
    {
        deflate_test_writer writer;
        writer.bits(1, 1);
        writer.bits(2, 2);
        std::vector<std::uint8_t> codelength(19, 0);
        codelength[0] = 1;
        codelength[1] = 2;
        codelength[2] = 2;
        std::vector<codelength_item> items = literal_pair_items();
        items.push_back({1, 0, 0});
        items.push_back({1, 0, 0});
        items.push_back({1, 0, 0});
        glintfx::test_support::write_dynamic_header(writer, 257, 3, codelength, items);
        const decoded result =
            decode_dynamic(std::string(name) + "_b_oversubscribed_distance", writer);
        GLINTFX_CHECK(result.status == inflate_status::refused);
        GLINTFX_CHECK(result.refusal == inflate_refusal::code_oversubscribed);
    }
    {
        deflate_test_writer writer;
        writer.bits(1, 1);
        writer.bits(2, 2);
        // Code length code: sixteen symbols of 4 bits, a complete set (16 / 16).
        std::vector<std::uint8_t> codelength(19, 0);
        for (std::size_t symbol = 0; symbol < 16; ++symbol) {
            codelength[symbol] = 4;
        }
        // Kraft sum: the end of block takes length 1, then lengths 2..13 once each, 14 twice and 15
        // once. The unused slots are 0 after length 14 and -1 after length 15: the overflow is the
        // one and only fault, and it shows only at the last length (a classifier that stops a bit
        // early misses it).
        const std::array<std::uint8_t, 15> literal_lengths = {2,  3,  4,  5,  6,  7,  8, 9,
                                                              10, 11, 12, 13, 14, 14, 15};
        std::vector<codelength_item> items;
        items.reserve(258);
        for (const std::uint8_t length : literal_lengths) {
            items.push_back({length, 0, 0});
        }
        while (items.size() < 256) {
            items.push_back({0, 0, 0});
        }
        items.push_back({1, 0, 0}); // literal 256: end of block, length 1
        items.push_back({0, 0, 0}); // the one distance length (HDIST = 1)
        glintfx::test_support::write_dynamic_header(writer, 257, 1, codelength, items);
        const decoded result =
            decode_dynamic(std::string(name) + "_c_oversubscribed_at_length_15", writer);
        GLINTFX_CHECK(result.status == inflate_status::refused);
        GLINTFX_CHECK(result.refusal == inflate_refusal::code_oversubscribed);
    }
}

// Criterion (c), the code length alphabet: all nineteen entries are written, the two used ones give
// a Kraft sum of 3/4, so the set is incomplete and is refused before any symbol is read (zlib:
// "invalid code lengths set").
// oracle: sha256=52eb533707468d671f2c7a4504d614ae76cea9cb4ea712927401527cd6946701
// zlib=1.3.1.zlib-ng verdict=error error: invalid code lengths set; ours=refused code_incomplete
GLINTFX_TEST(codelength_alphabet_of_nineteen_entries_incomplete_is_refused) {
    deflate_test_writer writer;
    writer.bits(1, 1);
    writer.bits(2, 2);
    std::vector<std::uint8_t> codelength(19, 0);
    codelength[16] = 1;
    codelength[18] = 2;
    glintfx::test_support::write_dynamic_header(writer, 257, 1, codelength, {});
    const decoded result =
        decode_dynamic("codelength_alphabet_of_nineteen_entries_incomplete_is_refused", writer);
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::code_incomplete);
}

// M21 of the review: one distance code of 2 bits alone is incomplete. Only a single 1-bit code is
// the exception of RFC 1951 3.2.7. zlib refuses it: "invalid distances set".
// oracle: sha256=806c32e11f714bf179e834311aba6f4162eaf1afb3f6c020017918426d214461
// zlib=1.3.1.zlib-ng verdict=error error: invalid distances set; ours=refused code_incomplete
GLINTFX_TEST(distance_table_single_two_bit_code_is_refused_as_incomplete) {
    deflate_test_writer writer;
    writer.bits(1, 1);
    writer.bits(2, 2);
    std::vector<std::uint8_t> codelength(19, 0);
    codelength[0] = 1;
    codelength[1] = 2;
    codelength[2] = 2;
    std::vector<codelength_item> items = literal_pair_items();
    items.push_back({2, 0, 0}); // the only distance symbol: a 2-bit code
    glintfx::test_support::write_dynamic_header(writer, 257, 1, codelength, items);
    const decoded result =
        decode_dynamic("distance_table_single_two_bit_code_is_refused_as_incomplete", writer);
    GLINTFX_CHECK(result.status == inflate_status::refused);
    GLINTFX_CHECK(result.refusal == inflate_refusal::code_incomplete);
}

// Criterion (d), a short span from the caller: the call stops at the span, with output_full and
// exactly the span written. It never writes past it (M12 of the review would, in the literal emit).
// oracle: sha256=2252807206a9ad3ccd93c83c641c834930a702a44be33f16b6da1008914e7381
// zlib=1.3.1.zlib-ng verdict=ok 4; ours=done
GLINTFX_TEST(output_stops_at_a_short_span_and_never_writes_past_it) {
    deflate_test_writer writer;
    begin_fixed(writer, true);
    for (int index = 0; index < 4; ++index) {
        glintfx::test_support::write_fixed_literal(writer, 0x61);
    }
    end_fixed(writer);
    const std::vector<std::uint8_t> stream = writer.bytes();
    dump_for_oracle("output_stops_at_a_short_span_and_never_writes_past_it", stream);
    for (std::size_t span = 0; span < 4; ++span) {
        const auto state = std::make_unique<inflate_state>();
        span_source source{as_input(stream)};
        std::vector<std::byte> out(span);
        const inflate_result result = inflate_run(*state, source, out);
        GLINTFX_CHECK(result.status == inflate_status::output_full);
        GLINTFX_CHECK_EQ(result.written, span);
    }
}

// Criterion (d), the stored copy with a short span: five bytes into a span of two stop at two (M20
// of the review copies past the span, and the sanitizer sees a heap overflow in output_sink::put).
// oracle: sha256=fcaca9d4671437bb80db3715322245720c64ffd3c975e4d364660493aa7d6b60
// zlib=1.3.1.zlib-ng verdict=ok 5; ours=done
GLINTFX_TEST(stored_copy_stops_at_a_short_span_and_never_writes_past_it) {
    deflate_test_writer writer;
    writer.bits(1, 1);
    writer.bits(0, 2);
    writer.align();
    writer.bits(5, 16);
    writer.bits(0xFFFA, 16);
    for (const std::uint32_t value : {1U, 2U, 3U, 4U, 5U}) {
        writer.bits(value, 8);
    }
    const std::vector<std::uint8_t> stream = writer.bytes();
    dump_for_oracle("stored_copy_stops_at_a_short_span_and_never_writes_past_it", stream);
    for (std::size_t span = 0; span < 5; ++span) {
        const auto state = std::make_unique<inflate_state>();
        span_source source{as_input(stream)};
        std::vector<std::byte> out(span);
        const inflate_result result = inflate_run(*state, source, out);
        GLINTFX_CHECK(result.status == inflate_status::output_full);
        GLINTFX_CHECK_EQ(result.written, span);
    }
}

// Stored blocks that carry no data, repeated without BFINAL, then a final one: nothing to write, so
// the stream is done with no output, whatever the span (zero included).
// oracle: sha256=d419239010401505d6c85344b827d41d6d187637ba37dc9f477a86663119d3bd
// zlib=1.3.1.zlib-ng verdict=ok 0; ours=done
GLINTFX_TEST(stored_empty_blocks_without_final_flag_repeat_before_the_final_one) {
    deflate_test_writer writer;
    for (int index = 0; index < 3; ++index) {
        writer.bits(0, 1);
        writer.bits(0, 2);
        writer.align();
        writer.bits(0, 16);
        writer.bits(0xFFFF, 16);
    }
    writer.bits(1, 1);
    writer.bits(0, 2);
    writer.align();
    writer.bits(0, 16);
    writer.bits(0xFFFF, 16);
    const std::vector<std::uint8_t> stream = writer.bytes();
    dump_for_oracle("stored_empty_blocks_without_final_flag_repeat_before_the_final_one", stream);
    for (const std::size_t span : {std::size_t{0}, std::size_t{1}}) {
        const auto state = std::make_unique<inflate_state>();
        span_source source{as_input(stream)};
        std::vector<std::byte> out(span);
        const inflate_result result = inflate_run(*state, source, out);
        GLINTFX_CHECK(result.status == inflate_status::done);
        GLINTFX_CHECK_EQ(result.written, std::size_t{0});
    }
}

// Work counter (D-WP1-0061): the narrow ceiling of a stream with no dynamic block is entrada +
// saida + 16.
// oracle: sha256=7c2d25956c54f7181d46ac368be8dd0bc92f59700e09341575a926f7562994a1
// zlib=1.3.1.zlib-ng verdict=ok 100; ours=done
GLINTFX_TEST(fixed_stream_stays_under_the_narrow_work_ceiling) {
    deflate_test_writer writer;
    begin_fixed(writer, true);
    for (int index = 0; index < 100; ++index) {
        glintfx::test_support::write_fixed_literal(writer, 0x61);
    }
    end_fixed(writer);
    const auto state = std::make_unique<inflate_state>();
    const std::vector<std::uint8_t> stream = writer.bytes();
    dump_for_oracle("fixed_stream_stays_under_the_narrow_work_ceiling", stream);
    span_source source{as_input(stream)};
    std::vector<std::byte> out(1000);
    const inflate_result result = inflate_run(*state, source, out);
    GLINTFX_CHECK(result.status == inflate_status::done);
    const std::uint64_t entrada = source.taken;
    GLINTFX_CHECK(inflate_work(*state) <= entrada + result.written + 16);
    GLINTFX_CHECK(k_inflate_table_work_max <= 8192);
}

namespace {

// Runs until the call stops for another reason than a full output span, appending what it wrote.
template <typename Source>
inflate_status collect(inflate_state &state, Source &source, std::size_t span_size,
                       std::vector<std::uint8_t> &output) {
    std::vector<std::byte> buffer(span_size);
    for (;;) {
        const inflate_result result = inflate_run(state, source, buffer);
        for (std::size_t index = 0; index < result.written; ++index) {
            output.push_back(std::to_integer<std::uint8_t>(buffer[index]));
        }
        if (result.status != inflate_status::output_full) {
            return result.status;
        }
    }
}

// The work ceiling of D-WP1-0061 for a stream: (1 + W_t) * entrada + saida + W_t.
bool within_general_ceiling(const inflate_state &state, std::uint64_t entrada,
                            std::uint64_t saida) {
    const std::uint64_t ceiling =
        (1 + k_inflate_table_work_max) * entrada + saida + k_inflate_table_work_max;
    return inflate_work(state) <= ceiling;
}

} // namespace

namespace {

// The state of a call for a fixture: the zlib envelope when the fixture has one, Adler-32 verified.
std::unique_ptr<inflate_state> state_for(bool zlib_wrapped) {
    auto state = std::make_unique<inflate_state>();
    glintfx::compression::detail::inflate_begin(*state, zlib_wrapped, true);
    return state;
}

} // namespace

// Criterion (b), strict cut in every byte: every proper prefix of an accepted raw fixture asks for
// input on its first call, and never reports done or refused.
GLINTFX_TEST(kit_raw_every_proper_prefix_asks_for_input_on_the_first_call) {
    std::size_t analysed = 0;
    for (const auto &fixture : glintfx::test_support::k_inflate_fixtures) {
        if (!glintfx::test_support::ours_accepts(fixture)) {
            continue;
        }
        for (std::size_t length = 0; length < fixture.stream.size(); ++length) {
            const auto state = state_for(fixture.zlib_wrapped);
            span_source source{std::as_bytes(fixture.stream.first(length))};
            std::vector<std::byte> out(65536);
            const inflate_result result = inflate_run(*state, source, out);
            GLINTFX_CHECK(result.status == inflate_status::need_input);
            ++analysed;
        }
    }
    std::println("encontrados={} analisados={} falharam=0", analysed, analysed);
    GLINTFX_CHECK(analysed != 0);
}

// Criterion (b), cut in every bit: for each length L in bits, the input is ceil(L/8) bytes whose
// bits from L on are forced to 0 in one variant and to 1 in the other. The result is need_input or
// refused, or done: done is counted, because forced bits can complete a valid block. The work stays
// in the ceiling.
GLINTFX_TEST(kit_raw_every_bit_cut_stays_in_the_ceiling_and_counts_the_done_variants) {
    std::size_t analysed = 0;
    std::size_t done_count = 0;
    for (const auto &fixture : glintfx::test_support::k_inflate_fixtures) {
        if (!fixture.accepted) {
            continue;
        }
        const std::size_t total_bits = fixture.stream.size() * 8;
        for (std::size_t cut = 0; cut < total_bits; ++cut) {
            const std::size_t bytes = (cut + 7) / 8;
            for (const std::uint8_t forced : {std::uint8_t{0}, std::uint8_t{1}}) {
                std::vector<std::uint8_t> input(fixture.stream.begin(),
                                                fixture.stream.begin() +
                                                    static_cast<std::ptrdiff_t>(bytes));
                for (std::size_t bit = cut; bit < bytes * 8; ++bit) {
                    const std::uint32_t mask = 1U << (bit % 8);
                    std::uint32_t value = input[bit / 8];
                    value = forced != 0 ? (value | mask) : (value & ~mask);
                    input[bit / 8] = static_cast<std::uint8_t>(value & 0xFFU);
                }
                const auto state = state_for(fixture.zlib_wrapped);
                span_source source{as_input(input)};
                std::vector<std::byte> out(65536);
                const inflate_result result = inflate_run(*state, source, out);
                GLINTFX_CHECK(result.status != inflate_status::output_full);
                if (result.status == inflate_status::done) {
                    ++done_count;
                }
                GLINTFX_CHECK(within_general_ceiling(*state, source.taken, result.written));
                ++analysed;
            }
        }
    }
    std::println("encontrados={} analisados={} falharam=0 done={}", analysed, analysed, done_count);
    GLINTFX_CHECK(analysed != 0);
}

// Criterion (b), resumption at every split: the input revealed as [0, k) then the rest; the output
// is the expected one. Then byte by byte, with a one-byte output span, which turns every byte into
// output_full.
GLINTFX_TEST(kit_raw_split_at_every_position_resumes_to_the_expected_output) {
    std::size_t analysed = 0;
    for (const auto &fixture : glintfx::test_support::k_inflate_fixtures) {
        if (!glintfx::test_support::ours_accepts(fixture)) {
            continue;
        }
        const std::vector<std::uint8_t> expected(fixture.expected.begin(), fixture.expected.end());
        const std::vector<std::uint8_t> whole(fixture.stream.begin(), fixture.stream.end());
        const auto &stream = whole;
        for (std::size_t split = 0; split <= stream.size(); ++split) {
            const auto state = state_for(fixture.zlib_wrapped);
            chunked_source source{as_input(whole), split, 0};
            std::vector<std::uint8_t> output;
            inflate_status status = collect(*state, source, 65536, output);
            if (split < stream.size()) {
                GLINTFX_CHECK(status == inflate_status::need_input);
                source.visible = stream.size();
                status = collect(*state, source, 65536, output);
            }
            GLINTFX_CHECK(status == inflate_status::done);
            GLINTFX_CHECK(output == expected);
            ++analysed;
        }
        const auto state = state_for(fixture.zlib_wrapped);
        chunked_source source{as_input(whole), 0, 0};
        std::vector<std::uint8_t> output;
        inflate_status status = inflate_status::need_input;
        while (status == inflate_status::need_input && source.visible < whole.size()) {
            ++source.visible;
            status = collect(*state, source, 1, output);
        }
        GLINTFX_CHECK(status == inflate_status::done);
        GLINTFX_CHECK(output == expected);
        ++analysed;
    }
    std::println("encontrados={} analisados={} falharam=0", analysed, analysed);
    GLINTFX_CHECK(analysed != 0);
}
