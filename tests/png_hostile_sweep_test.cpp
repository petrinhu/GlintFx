// SPDX-License-Identifier: AGPL-3.0-or-later
#include <array>
#include <cstddef>
#include <cstdint>
#include <print>
#include <span>
#include <string>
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

} // namespace

// P-50: every cut and every swapped byte of every fixture ends in a success or an allowed refusal,
// and no reader asks for more than the bytes it was given (the bounds are checked by the walk on
// each read).
GLINTFX_TEST(every_cut_and_byte_swap_ends_in_success_or_refusal) {
    // Each byte is replaced by each of these: all ones, zero, and a mixed pattern.
    constexpr std::array<std::uint8_t, 3> k_fills{0xFF, 0x00, 0x5A};
    tally totals;
    for (const png_hostile_fixture &fixture : k_png_fixtures) {
        const std::span<const std::byte> whole{
            reinterpret_cast<const std::byte *>(fixture.file.data()), fixture.file.size()};
        for (std::size_t cut = 0; cut <= whole.size(); ++cut) {
            count_bytes(whole.first(cut), totals);
        }
        std::vector<std::byte> copy(whole.begin(), whole.end());
        for (std::size_t at = 0; at < copy.size(); ++at) {
            const std::byte original = copy[at];
            for (const std::uint8_t fill : k_fills) {
                copy[at] = std::byte{fill};
                count_bytes(copy, totals);
            }
            copy[at] = original;
        }
    }
    std::println("varredura: encontrados {} recusas, analisados {} leituras, falharam {}",
                 totals.found, totals.analysed, totals.failed);
    // GL-40: an empty sweep, or one that met no refusal, or one that met no success, proves
    // nothing.
    GLINTFX_CHECK(totals.analysed > 0);
    GLINTFX_CHECK(totals.found > 0);
    GLINTFX_CHECK(totals.analysed > totals.found);
    GLINTFX_CHECK_EQ(totals.failed, std::size_t{0});
}

} // namespace glintfx::test_support
