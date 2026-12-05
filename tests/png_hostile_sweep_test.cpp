// SPDX-License-Identifier: AGPL-3.0-or-later
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <print>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "glintfx/image/png_color.hpp"
#include "glintfx/image/png_decode.hpp"
#include "glintfx/image/png_info.hpp"
#include "glintfx/image/png_text.hpp"

#include "harness/check.hpp"
#include "harness/hostile_fixture.hpp"
#include "harness/png_decode_kit.hpp"
#include "harness/test_registry.hpp"

// png_hostile_sweep_test.cpp - IMG-PNG-CHUNKS, the sweep over hostile bytes (image/png_info.hpp,
// WHATEVER THE BYTES). Every cut of every fixture, and every byte of it swapped, must end in a
// success or in a refusal whose code and token are one the header lists. The allowed pairs below
// are written from the header (lines 40-66), not read back from the library.

namespace glintfx::test_support {
#include "fixtures/png/png_fixtures.inc"

namespace {

namespace image = glintfx::image;

bool token_is_allowed(glintfx::gltfx_err_code code, std::string_view token) {
    using code_t = glintfx::gltfx_err_code;
    if (code == code_t::limit_exceeded) {
        return token == "width" || token == "height" || token == "pixels";
    }
    if (code == code_t::unsupported) {
        return token == "critical_chunk";
    }
    if (code != code_t::parse_failure) {
        return false;
    }
    constexpr std::string_view k_parse_tokens[] = {
        "signature",
        "chunk_length",
        "chunk_type",
        "chunk_crc",
        "chunk_order",
        "ihdr",
        "width",
        "height",
        "color_type",
        "bit_depth",
        "compression_method",
        "filter_method",
        "interlace_method",
        "plte",
        "iend",
        "image_data_missing",
        "iend_missing",
    };
    for (const std::string_view allowed : k_parse_tokens) {
        if (token == allowed) {
            return true;
        }
    }
    return false;
}

// One reader's answer in the same terms for all three: a success, or the code, the token and the
// byte offset of its refusal.
struct verdict {
    bool ok = false;
    glintfx::gltfx_err_code code = glintfx::gltfx_err_code::unknown;
    std::string token;
    std::uint64_t offset = 0;
};

template <typename Result> verdict verdict_of(const Result &result) {
    if (result.has_value()) {
        return verdict{true, glintfx::gltfx_err_code::unknown, {}, 0};
    }
    return verdict{false, result.err().code(), std::string(result.err().rejected_value()),
                   result.err().byte_offset()};
}

// A verdict is allowed when it succeeded, or when it refused with an allowed pair whose byte offset
// is inside the file (a refusal past the end of the bytes is a read the walk did not bound).
bool verdict_is_allowed(const verdict &answer, std::size_t size) {
    if (answer.ok) {
        return true;
    }
    return token_is_allowed(answer.code, answer.token) && answer.offset <= size;
}

bool same_verdict(const verdict &first, const verdict &second) {
    if (first.ok != second.ok) {
        return false;
    }
    return first.ok || (first.code == second.code && first.token == second.token &&
                        first.offset == second.offset);
}

// The refusals of the decode calls (image/png_decode.hpp, THE REFUSALS), written from that header:
// the walk's tokens, then the image data's fichas, the interlace, and the destination's argument
// refusals.
bool decode_token_is_allowed(glintfx::gltfx_err_code code, std::string_view token) {
    using code_t = glintfx::gltfx_err_code;
    if (token_is_allowed(code, token)) {
        return true;
    }
    if (code == code_t::parse_failure) {
        constexpr std::string_view k_image_tokens[] = {
            "zlib_header",           "zlib_dictionary",      "deflate_block_type",
            "deflate_stored_length", "deflate_code_lengths", "deflate_symbol",
            "deflate_distance",      "image_data_truncated", "filter_type",
            "palette_index",         "zlib_checksum",
        };
        for (const std::string_view allowed : k_image_tokens) {
            if (token == allowed) {
                return true;
            }
        }
        return false;
    }
    if (code == code_t::unsupported) {
        return token == "interlace_method";
    }
    if (code == code_t::invalid_argument) {
        return token == "output_format" || token == "bytes_per_row" || token == "pixels" ||
               token == "scratch";
    }
    return false;
}

// A decode verdict is allowed when it succeeded, or when it refused with an allowed pair inside the
// file.
bool decode_verdict_is_allowed(const verdict &answer, std::size_t size) {
    if (answer.ok) {
        return true;
    }
    return decode_token_is_allowed(answer.code, answer.token) && answer.offset <= size;
}

// Largest pixel buffer the sweep allocates for one decode call. A file that declares more is still
// decoded, with no buffer: the call refuses "pixels" after its walk, and that refusal is counted.
constexpr std::size_t k_buffer_cap = std::size_t{16} << 20;

// What the sweep counted: each reader call (analysed), each refusal met (found), and each answer
// that broke a rule (failed: outside the allowed pairs or past the file, or a disagreement between
// readers).
struct tally {
    std::size_t analysed = 0;
    std::size_t found = 0;
    std::size_t failed = 0;
};

// Runs the three readers on the same bytes and counts them into `totals`.
void count_bytes(std::span<const std::byte> bytes, tally &totals) {
    const verdict info = verdict_of(image::gltfx_png_read_info(bytes));
    const verdict color = verdict_of(image::gltfx_png_read_color(bytes));
    const verdict text =
        verdict_of(image::gltfx_png_read_text(bytes, std::span<image::gltfx_png_text>{}));
    for (const verdict *answer : {&info, &color, &text}) {
        ++totals.analysed;
        if (!answer->ok) {
            ++totals.found;
        }
        if (!verdict_is_allowed(*answer, bytes.size())) {
            ++totals.failed;
        }
    }
    // The three readers share the walk, so they must agree on the verdict and, on a refusal, on
    // the code, the token and the offset (P-92).
    if (!same_verdict(info, color) || !same_verdict(info, text)) {
        ++totals.failed;
    }
}

// The refusals of gltfx_png_texture_view (image/png_decode.hpp), written from that header.
bool view_refusal_is_allowed(const verdict &answer) {
    constexpr std::string_view k_view_tokens[] = {"width",        "height",        "output_format",
                                                  "pixel_format", "bytes_per_row", "pixels"};
    if (answer.code != glintfx::gltfx_err_code::invalid_argument) {
        return false;
    }
    for (const std::string_view allowed : k_view_tokens) {
        if (answer.token == allowed) {
            return true;
        }
    }
    return false;
}

// Runs the two decode calls that take the file (gltfx_png_decode_sizes and gltfx_png_decode) on the
// same bytes. The decode gets a buffer of the size the sizes call asks for, when that size is at
// most the cap. A call whose sizes ask for more than the cap gets no buffer: the rule of
// image/png_decode.hpp says the pixels are refused, so the decode must give invalid_argument
// "pixels" (and never success, nor another refusal), with bytes_per_row set to the minimum so that
// only the pixels check can refuse. A refused sizes call must be followed by a decode refusal that
// is the same verdict. A successful decode is followed by gltfx_png_texture_view on its pixels (the
// header's "every call of this header").
void count_decode(std::span<const std::byte> bytes, const image::gltfx_png_read_options &options,
                  tally &totals, std::size_t &without_buffer) {
    const auto sized =
        image::gltfx_png_decode_sizes(bytes, image::gltfx_png_output_format::rgba8, options);
    const verdict sizes_verdict = verdict_of(sized);
    std::unique_ptr<std::byte[]> pixels;
    std::unique_ptr<std::byte[]> scratch;
    image::gltfx_png_destination destination{image::gltfx_png_output_format::rgba8, {}, 0, {}};
    std::size_t pixel_bytes = 0;
    bool no_buffer = false;
    if (sized.has_value()) {
        const image::gltfx_png_sizes &need = sized.value();
        destination.bytes_per_row = need.min_bytes_per_row;
        if (need.min_pixels_bytes <= k_buffer_cap) {
            pixel_bytes = need.min_pixels_bytes;
            pixels = std::make_unique_for_overwrite<std::byte[]>(pixel_bytes);
            scratch = std::make_unique_for_overwrite<std::byte[]>(need.min_scratch_bytes);
            destination.pixels = std::span<std::byte>(pixels.get(), pixel_bytes);
            destination.scratch = std::span<std::byte>(scratch.get(), need.min_scratch_bytes);
        } else {
            no_buffer = true;
            ++without_buffer;
        }
    }
    const auto decoded_result = image::gltfx_png_decode(bytes, destination, options);
    const verdict decoded = verdict_of(decoded_result);
    for (const verdict *answer : {&sizes_verdict, &decoded}) {
        ++totals.analysed;
        if (!answer->ok) {
            ++totals.found;
        }
        if (!decode_verdict_is_allowed(*answer, bytes.size())) {
            ++totals.failed;
        }
    }
    if (!sizes_verdict.ok && !same_verdict(sizes_verdict, decoded)) {
        ++totals.failed;
    }
    if (no_buffer) {
        // The oracle of the header: a pixels buffer shorter than the request is refused by name,
        // never decoded.
        if (decoded.ok || decoded.code != glintfx::gltfx_err_code::invalid_argument ||
            decoded.token != "pixels") {
            ++totals.failed;
        }
    }
    if (decoded_result.has_value()) {
        const auto view = image::gltfx_png_texture_view(
            decoded_result.value(), std::span<const std::byte>(pixels.get(), pixel_bytes));
        const verdict viewed = verdict_of(view);
        ++totals.analysed;
        if (!viewed.ok) {
            ++totals.found;
            if (!view_refusal_is_allowed(viewed)) {
                ++totals.failed;
            }
        }
    }
}

} // namespace

namespace {

// Every cut and every swapped byte of one fixture, through one counting function.
template <typename Count> void sweep_fixture(std::span<const std::byte> whole, Count &&count) {
    // Each byte is replaced by each of these: all ones, zero, and a mixed pattern.
    constexpr std::array<std::uint8_t, 3> k_fills{0xFF, 0x00, 0x5A};
    for (std::size_t cut = 0; cut <= whole.size(); ++cut) {
        count(whole.first(cut));
    }
    std::vector<std::byte> copy(whole.begin(), whole.end());
    for (std::size_t at = 0; at < copy.size(); ++at) {
        const std::byte original = copy[at];
        for (const std::uint8_t fill : k_fills) {
            copy[at] = std::byte{fill};
            count(std::span<const std::byte>(copy));
        }
        copy[at] = original;
    }
}

} // namespace

// P-50 and P-04: every cut and every swapped byte of every fixture ends in a success or an allowed
// refusal, through every call that takes a file: the three readers of image/png_info.hpp on the
// chunk fixtures and on the 343 kit fixtures, and the two decode calls of image/png_decode.hpp on
// the 343 kit fixtures. No fixture is excluded by size and no offset is sampled (D-WP1-0187).
GLINTFX_TEST(every_cut_and_byte_swap_ends_in_success_or_refusal) {
    tally totals;
    for (const png_hostile_fixture &fixture : k_png_fixtures) {
        const std::span<const std::byte> whole{
            reinterpret_cast<const std::byte *>(fixture.file.data()), fixture.file.size()};
        sweep_fixture(whole,
                      [&totals](std::span<const std::byte> bytes) { count_bytes(bytes, totals); });
    }
    tally decodes;
    std::size_t without_buffer = 0;
    for (const glintfx::test_support::png_decode_fixture *record :
         glintfx::test_support::decode_kit_all()) {
        const std::span<const std::byte> whole = glintfx::test_support::kit_file(*record);
        const auto options = glintfx::test_support::kit_options(*record);
        sweep_fixture(whole, [&totals, &decodes, &without_buffer,
                              &options](std::span<const std::byte> bytes) {
            count_bytes(bytes, totals);
            count_decode(bytes, options, decodes, without_buffer);
        });
    }
    std::println("varredura leitores: encontrados {} recusas, analisados {} leituras, falharam {}",
                 totals.found, totals.analysed, totals.failed);
    std::println(
        "varredura decodificacao: encontrados {} recusas, analisados {} chamadas, falharam {}",
        decodes.found, decodes.analysed, decodes.failed);
    std::println("varredura: excluidas_por_tamanho=0 sem_buffer={}", without_buffer);
    // GL-40: an empty sweep, or one that met no refusal, or one that met no success, proves
    // nothing.
    GLINTFX_CHECK(totals.analysed > 0);
    GLINTFX_CHECK(totals.found > 0);
    GLINTFX_CHECK(totals.analysed > totals.found);
    GLINTFX_CHECK_EQ(totals.failed, std::size_t{0});
    GLINTFX_CHECK(decodes.analysed > 0);
    GLINTFX_CHECK(decodes.found > 0);
    GLINTFX_CHECK(decodes.analysed > decodes.found);
    GLINTFX_CHECK_EQ(decodes.failed, std::size_t{0});
    // GL-40: the group of calls without a buffer exists (the widest-side records guarantee it).
    GLINTFX_CHECK(without_buffer > 0);
}

} // namespace glintfx::test_support
