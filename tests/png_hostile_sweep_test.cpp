// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

#include "glintfx/image/png_color.hpp"
#include "glintfx/image/png_info.hpp"
#include "glintfx/image/png_text.hpp"

#include "harness/check.hpp"
#include "harness/hostile_fixture.hpp"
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

// One result of one reader on `bytes`: true when it succeeded, or refused with an allowed pair.
template <typename Result> bool outcome_is_allowed(const Result &result) {
    if (result.has_value()) {
        return true;
    }
    return token_is_allowed(result.err().code(), result.err().rejected_value());
}

// Runs the three readers on the same bytes; returns how many of them answered outside the allowed
// pairs.
int readers_outside_the_pairs(std::span<const std::byte> bytes) {
    int outside = 0;
    if (!outcome_is_allowed(image::gltfx_png_read_info(bytes))) {
        ++outside;
    }
    if (!outcome_is_allowed(image::gltfx_png_read_color(bytes))) {
        ++outside;
    }
    if (!outcome_is_allowed(
            image::gltfx_png_read_text(bytes, std::span<image::gltfx_png_text>{}))) {
        ++outside;
    }
    return outside;
}

} // namespace

// P-50: every cut and every swapped byte of every fixture ends in a success or an allowed refusal,
// and no reader asks for more than the bytes it was given (the bounds are checked by the walk on
// each read).
GLINTFX_TEST(every_cut_and_byte_swap_ends_in_success_or_refusal) {
    int outside = 0;
    std::size_t reads = 0;
    for (const png_hostile_fixture &fixture : k_png_fixtures) {
        const std::span<const std::byte> whole{
            reinterpret_cast<const std::byte *>(fixture.file.data()), fixture.file.size()};
        for (std::size_t cut = 0; cut <= whole.size(); ++cut) {
            outside += readers_outside_the_pairs(whole.first(cut));
            ++reads;
        }
        std::vector<std::byte> copy(whole.begin(), whole.end());
        for (std::size_t at = 0; at < copy.size(); ++at) {
            const std::byte original = copy[at];
            copy[at] = std::byte{0xFF};
            outside += readers_outside_the_pairs(copy);
            copy[at] = original;
            ++reads;
        }
    }
    GLINTFX_CHECK(reads > 0);
    GLINTFX_CHECK_EQ(outside, 0);
}

} // namespace glintfx::test_support
