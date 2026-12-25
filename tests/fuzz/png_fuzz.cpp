// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
//
// png_fuzz.cpp - IMG-FUZZ, commit 1 (D-WP1-0227 (1)): one libFuzzer target over every public reader
// of the PNG, on the same bytes, in a fixed order. The rules are the ones of the hostile sweep
// (tests/png_hostile_sweep_test.cpp): an answer outside the allowed refusals, a refusal past the
// end of the bytes, a disagreement between the readers (P-92), a decode refused in a different way
// from its own decode_sizes, and a texture view refused outside its list are all broken rules. A
// broken rule stops the process with __builtin_trap() after naming it on stderr. Memory errors and
// reads past the input are left to AddressSanitizer, which sees the exact-size copy made below.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "glintfx/image/png_color.hpp"
#include "glintfx/image/png_decode.hpp"
#include "glintfx/image/png_info.hpp"
#include "glintfx/image/png_text.hpp"

namespace {

namespace image = glintfx::image;
using code_t = glintfx::gltfx_err_code;

// The largest destination the target allocates. Above it the decode gets no pixels buffer and must
// refuse "pixels" by name (the same rule as the sweep, D-WP1-0187 second addendum).
constexpr std::size_t k_buffer_cap = std::size_t{16} << 20;

[[noreturn]] void broken(const char *rule) noexcept {
    std::fprintf(stderr, "png_fuzz: regra quebrada: %s\n", rule);
    __builtin_trap();
}

// The refusals of the walk (image/png_info.hpp, THE REFUSALS), by code and token. The same list as
// token_is_allowed() of the sweep, written again here because that list lives in a test file.
bool walk_token_is_allowed(code_t code, std::string_view token) {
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

// The refusals of the decode calls (image/png_decode.hpp): the walk's, then the image data's, the
// interlace, and the destination's argument refusals.
bool decode_token_is_allowed(code_t code, std::string_view token) {
    if (walk_token_is_allowed(code, token)) {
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

// The refusals of gltfx_png_texture_view (image/png_decode.hpp).
bool view_token_is_allowed(code_t code, std::string_view token) {
    if (code != code_t::invalid_argument) {
        return false;
    }
    constexpr std::string_view k_view_tokens[] = {"width",        "height",        "output_format",
                                                  "pixel_format", "bytes_per_row", "pixels"};
    for (const std::string_view allowed : k_view_tokens) {
        if (token == allowed) {
            return true;
        }
    }
    return false;
}

// One answer in the same terms for every reader: a success, or code, token and byte offset.
struct verdict {
    bool ok = false;
    code_t code = code_t::unknown;
    std::string token;
    std::uint64_t offset = 0;
};

template <typename Result> verdict verdict_of(const Result &result) {
    if (result.has_value()) {
        return verdict{true, code_t::unknown, {}, 0};
    }
    return verdict{false, result.err().code(), std::string(result.err().rejected_value()),
                   result.err().byte_offset()};
}

// A refusal past the end of the bytes is a read the walk did not bound: it is never allowed.
bool walk_allowed(const verdict &answer, std::size_t size) {
    return answer.ok || (walk_token_is_allowed(answer.code, answer.token) && answer.offset <= size);
}

bool decode_allowed(const verdict &answer, std::size_t size) {
    return answer.ok ||
           (decode_token_is_allowed(answer.code, answer.token) && answer.offset <= size);
}

bool same_verdict(const verdict &first, const verdict &second) {
    if (first.ok != second.ok) {
        return false;
    }
    return first.ok || (first.code == second.code && first.token == second.token &&
                        first.offset == second.offset);
}

// The three readers share the walk, so each must give the same verdict as read_info (P-92), and the
// text call must give the same count when it is asked for with a buffer of that length.
void check_readers(std::span<const std::byte> file, const image::gltfx_png_read_options &options) {
    const auto info_result = image::gltfx_png_read_info(file, options);
    const verdict info = verdict_of(info_result);
    const verdict color = verdict_of(image::gltfx_png_read_color(file, options));
    const auto counted =
        image::gltfx_png_read_text(file, std::span<image::gltfx_png_text>{}, options);
    const verdict text = verdict_of(counted);
    if (!walk_allowed(info, file.size())) {
        broken("read_info: recusa fora da lista permitida, ou offset alem do arquivo");
    }
    if (!walk_allowed(color, file.size())) {
        broken("read_color: recusa fora da lista permitida, ou offset alem do arquivo");
    }
    if (!walk_allowed(text, file.size())) {
        broken("read_text: recusa fora da lista permitida, ou offset alem do arquivo");
    }
    if (!same_verdict(info, color)) {
        broken("P-92: read_color diverge de read_info");
    }
    if (!same_verdict(info, text)) {
        broken("P-92: read_text diverge de read_info");
    }
    if (counted.has_value() && counted.value() > 0) {
        std::vector<image::gltfx_png_text> out(counted.value());
        const auto filled = image::gltfx_png_read_text(file, out, options);
        if (!filled.has_value() || filled.value() != counted.value()) {
            broken("read_text: a segunda chamada diverge da contagem");
        }
    }
}

// The two decode calls that take the file, on the same bytes, with a destination of the size the
// sizes call asks for when that size is within the cap.
void check_decode(std::span<const std::byte> file, const image::gltfx_png_read_options &options) {
    const auto sized =
        image::gltfx_png_decode_sizes(file, image::gltfx_png_output_format::rgba8, options);
    const verdict sizes_verdict = verdict_of(sized);
    if (!decode_allowed(sizes_verdict, file.size())) {
        broken("decode_sizes: recusa fora da lista permitida, ou offset alem do arquivo");
    }
    std::unique_ptr<std::byte[]> pixels;
    std::unique_ptr<std::byte[]> scratch;
    std::size_t pixel_bytes = 0;
    image::gltfx_png_destination destination{image::gltfx_png_output_format::rgba8, {}, 0, {}};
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
        }
    }
    const auto decoded_result = image::gltfx_png_decode(file, destination, options);
    const verdict decoded = verdict_of(decoded_result);
    if (!decode_allowed(decoded, file.size())) {
        broken("decode: recusa fora da lista permitida, ou offset alem do arquivo");
    }
    if (!sizes_verdict.ok && !same_verdict(sizes_verdict, decoded)) {
        broken("decode: recusa diferente da recusa de decode_sizes");
    }
    if (no_buffer &&
        (decoded.ok || decoded.code != code_t::invalid_argument || decoded.token != "pixels")) {
        broken("decode: sem buffer, a recusa devia ser invalid_argument pixels");
    }
    if (decoded_result.has_value()) {
        const auto view = image::gltfx_png_texture_view(
            decoded_result.value(), std::span<const std::byte>(pixels.get(), pixel_bytes));
        const verdict viewed = verdict_of(view);
        if (!viewed.ok && !view_token_is_allowed(viewed.code, viewed.token)) {
            broken("texture_view: recusa fora da lista permitida");
        }
    }
}

} // namespace

// libFuzzer entry point. The input is copied into a buffer of exactly `size` bytes, so that any
// read past the input is a heap overflow for AddressSanitizer, not a read of the fuzzer's spare
// capacity.
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t *data, std::size_t size) {
    auto owned = std::make_unique<std::byte[]>(size);
    if (size > 0) {
        std::memcpy(owned.get(), data, size);
    }
    const std::span<const std::byte> file(owned.get(), size);
    for (const bool verify : {true, false}) {
        image::gltfx_png_read_options options{};
        options.verify_checksums = verify;
        check_readers(file, options);
        check_decode(file, options);
    }
    return 0;
}
