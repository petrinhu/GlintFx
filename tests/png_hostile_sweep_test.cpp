// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <memory>
#include <print>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "glintfx/image/png_color.hpp"
#include "glintfx/image/png_decode.hpp"
#include "glintfx/image/png_info.hpp"
#include "glintfx/image/png_text.hpp"

#include "harness/check.hpp"
#include "harness/hostile_fixture.hpp"
#include "harness/png_decode_kit.hpp"
#include "harness/png_sweep_shard.hpp"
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

// One call of the public header, as the sweep counts it: the variants it generated (fixed before
// the sweep runs, from the size of each fixture), the calls it analysed, the successes, the
// refusals it met, and the answers that broke a rule (outside the allowed pairs or past the file,
// or a disagreement with another reader).
struct target_tally {
    std::size_t generated = 0;
    std::size_t analysed = 0;
    std::size_t successes = 0;
    std::size_t refusals = 0;
    std::size_t failed = 0;
};

// The six calls, each with its own tally (review N1, I2; D-WP1-0196): a target that did not run is
// never covered by the count of another one.
struct sweep_counts {
    target_tally read_info;
    target_tally read_color;
    target_tally read_text;
    target_tally decode_sizes;
    target_tally decode;
    target_tally texture_view;
};

// The variants of each fixture (variants_of, harness/png_sweep_shard.hpp) are computed before any
// call, so the count is not the count of the calls that happened.

void record(target_tally &tally, const verdict &answer, bool allowed) {
    ++tally.analysed;
    if (answer.ok) {
        ++tally.successes;
    } else {
        ++tally.refusals;
    }
    if (!allowed) {
        ++tally.failed;
    }
}

// Runs the three readers on the same bytes and counts each into its own tally.
void count_bytes(std::span<const std::byte> bytes, sweep_counts &counts) {
    const verdict info = verdict_of(image::gltfx_png_read_info(bytes));
    const verdict color = verdict_of(image::gltfx_png_read_color(bytes));
    const verdict text =
        verdict_of(image::gltfx_png_read_text(bytes, std::span<image::gltfx_png_text>{}));
    record(counts.read_info, info, verdict_is_allowed(info, bytes.size()));
    record(counts.read_color, color, verdict_is_allowed(color, bytes.size()));
    record(counts.read_text, text, verdict_is_allowed(text, bytes.size()));
    // The three readers share the walk, so they must agree on the verdict and, on a refusal, on
    // the code, the token and the offset (P-92). A disagreement is charged to the reader that
    // differs.
    if (!same_verdict(info, color)) {
        ++counts.read_color.failed;
    }
    if (!same_verdict(info, text)) {
        ++counts.read_text.failed;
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
                  sweep_counts &counts, std::size_t &without_buffer) {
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
    record(counts.decode_sizes, sizes_verdict,
           decode_verdict_is_allowed(sizes_verdict, bytes.size()));
    record(counts.decode, decoded, decode_verdict_is_allowed(decoded, bytes.size()));
    if (!sizes_verdict.ok && !same_verdict(sizes_verdict, decoded)) {
        ++counts.decode.failed;
    }
    if (no_buffer) {
        // The oracle of the header: a pixels buffer shorter than the request is refused by name,
        // never decoded.
        if (decoded.ok || decoded.code != glintfx::gltfx_err_code::invalid_argument ||
            decoded.token != "pixels") {
            ++counts.decode.failed;
        }
    }
    if (decoded_result.has_value()) {
        const auto view = image::gltfx_png_texture_view(
            decoded_result.value(), std::span<const std::byte>(pixels.get(), pixel_bytes));
        const verdict viewed = verdict_of(view);
        record(counts.texture_view, viewed, viewed.ok || view_refusal_is_allowed(viewed));
    }
}

// The variants first, first + stride, ... below last of one fixture, through one counting function.
// Variant v < size+1 is the cut of length v; the rest are the byte swaps, in the order of the whole
// sweep: byte-major, then the three fills. The copy is changed and restored in place, so the file
// is copied once per fixture.
template <typename Count>
void sweep_variants(std::span<const std::byte> whole, std::size_t first, std::size_t last,
                    std::size_t stride, Count &&count) {
    // Each byte is replaced by each of these: all ones, zero, and a mixed pattern.
    constexpr std::array<std::uint8_t, 3> k_fills{0xFF, 0x00, 0x5A};
    const std::size_t cuts = whole.size() + 1;
    std::vector<std::byte> copy(whole.begin(), whole.end());
    for (std::size_t variant = first; variant < last; variant += stride) {
        if (variant < cuts) {
            count(whole.first(variant));
            continue;
        }
        const std::size_t swap = variant - cuts;
        const std::size_t at = swap / k_fills.size();
        const std::byte original = copy[at];
        copy[at] = std::byte{k_fills[swap % k_fills.size()]};
        count(std::span<const std::byte>(copy));
        copy[at] = original;
    }
}

} // namespace

// P-50 and P-04: every cut and every swapped byte of every fixture ends in a success or an allowed
// refusal, through every call that takes a file: the three readers of image/png_info.hpp on the
// chunk fixtures and on the 343 kit fixtures, the two decode calls of image/png_decode.hpp on the
// 343 kit fixtures, and gltfx_png_texture_view on every successful decode. No fixture is excluded
// by size and no offset is sampled (D-WP1-0187). Each call of the header has its own line, and the
// count of each is checked against its own universe (D-WP1-0196, item I2).
GLINTFX_TEST(every_cut_and_byte_swap_ends_in_success_or_refusal) {
    // The shard of this process (--shard=i/N, see harness/test_registry.hpp). The variants of the
    // whole universe are cut into N contiguous ranges (harness/png_sweep_shard.hpp); this shard
    // sweeps its own range. png_hostile_sweep_shard_union_test proves the ranges cover every
    // variant once.
    const glintfx::test::shard_spec shard = glintfx::test::current_shard();
    const auto kit = glintfx::test_support::decode_kit_all();
    const std::size_t chunk_count = std::size(k_png_fixtures);
    std::vector<std::size_t> variants;
    for (const png_hostile_fixture &fixture : k_png_fixtures) {
        variants.push_back(glintfx::test::variants_of(fixture.file.size()));
    }
    for (const glintfx::test_support::png_decode_fixture *record : kit) {
        variants.push_back(
            glintfx::test::variants_of(glintfx::test_support::kit_file(*record).size()));
    }
    const std::vector<glintfx::test::variant_slice> slices =
        glintfx::test::shard_slices(variants, shard.index, shard.count);

    // The universe of the calls that take the file, fixed before the sweep runs, for this shard.
    std::size_t chunk_variants = 0;
    std::size_t kit_variants = 0;
    for (const glintfx::test::variant_slice &slice : slices) {
        const std::size_t count = glintfx::test::slice_count(slice);
        if (slice.fixture < chunk_count) {
            chunk_variants += count;
        } else {
            kit_variants += count;
        }
    }
    const std::size_t taken = chunk_variants + kit_variants;
    // GL-40: a shard that takes no variant sweeps nothing, and that fails.
    std::println("shard {}/{}: variantes {} de {}", shard.index, shard.count, taken,
                 glintfx::test::total_variants(variants));
    GLINTFX_CHECK(taken > 0);

    sweep_counts counts;
    counts.read_info.generated = chunk_variants + kit_variants;
    counts.read_color.generated = chunk_variants + kit_variants;
    counts.read_text.generated = chunk_variants + kit_variants;
    counts.decode_sizes.generated = kit_variants;
    counts.decode.generated = kit_variants;

    std::size_t without_buffer = 0;
    for (const glintfx::test::variant_slice &slice : slices) {
        if (slice.fixture < chunk_count) {
            const png_hostile_fixture &fixture = k_png_fixtures[slice.fixture];
            const std::span<const std::byte> whole{
                reinterpret_cast<const std::byte *>(fixture.file.data()), fixture.file.size()};
            sweep_variants(
                whole, slice.first, slice.end, slice.stride,
                [&counts](std::span<const std::byte> bytes) { count_bytes(bytes, counts); });
        } else {
            const glintfx::test_support::png_decode_fixture *record =
                kit[slice.fixture - chunk_count];
            const std::span<const std::byte> whole = glintfx::test_support::kit_file(*record);
            const auto options = glintfx::test_support::kit_options(*record);
            sweep_variants(whole, slice.first, slice.end, slice.stride,
                           [&counts, &without_buffer, &options](std::span<const std::byte> bytes) {
                               count_bytes(bytes, counts);
                               count_decode(bytes, options, counts, without_buffer);
                           });
        }
    }
    // gltfx_png_texture_view runs on the successful decodes: its universe is their number.
    counts.texture_view.generated = counts.decode.successes;

    const std::pair<std::string_view, const target_tally *> targets[] = {
        {"gltfx_png_read_info", &counts.read_info},
        {"gltfx_png_read_color", &counts.read_color},
        {"gltfx_png_read_text", &counts.read_text},
        {"gltfx_png_decode_sizes", &counts.decode_sizes},
        {"gltfx_png_decode", &counts.decode},
        {"gltfx_png_texture_view", &counts.texture_view},
    };
    for (const auto &[name, tally] : targets) {
        std::println("alvo {}: geradas {} analisadas {} sucessos {} recusas {} falharam {}", name,
                     tally->generated, tally->analysed, tally->successes, tally->refusals,
                     tally->failed);
    }
    std::println("varredura: excluidas_por_tamanho=0 sem_buffer={}", without_buffer);

    // GL-40, per call: the universe is not empty, each call met a success and a refusal (on the
    // five that take the file), every call it analysed is in its universe, and none broke a rule.
    for (const auto &[name, tally] : targets) {
        GLINTFX_CHECK(tally->generated > 0);
        GLINTFX_CHECK(tally->successes > 0);
        GLINTFX_CHECK_EQ(tally->failed, std::size_t{0});
        GLINTFX_CHECK_EQ(tally->analysed, tally->generated);
    }
    for (const target_tally *tally : {&counts.read_info, &counts.read_color, &counts.read_text,
                                      &counts.decode_sizes, &counts.decode}) {
        GLINTFX_CHECK(tally->refusals > 0);
    }
}

} // namespace glintfx::test_support
