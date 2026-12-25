// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "image/png_collected.hpp"
#include "image/png_ihdr.hpp"
#include "image/png_refusal.hpp"
#include "image/png_walk.hpp"
#include "image/png_walk_options.hpp"
#include "image/png_walk_state.hpp"

#include "harness/check.hpp"
#include "harness/png_chunk_builder.hpp"

// png_walk_run.hpp - the shared harness of the chunk-walk tests (IMG-PNG-CHUNKS, commit 2). It runs
// the internal walk and checks counters; it builds the bytes of the ancillary chunks from the
// test's own values (R1, R2). Test support only: it never reads a value back from the library to
// use as expected.

namespace glintfx::test_support {

// The default limits as literals (R1).
inline constexpr image::detail::png_walk_options k_walk_defaults{16777216U, 16777216U, 268435456ULL,
                                                                 true};

struct walk_outcome {
    bool ok = false;
    image::detail::png_refusal refusal{};
    image::detail::png_walk_state state{};
};

// Runs the walk. `text` is the caller's output for text chunks (empty to only count them).
inline walk_outcome run_walk(const png_bytes &file,
                             const image::detail::png_walk_options &options = k_walk_defaults,
                             std::span<image::detail::png_text_item> text = {}) {
    walk_outcome out;
    out.state.text_out = text;
    const auto result =
        image::detail::png_walk_file(std::span<const std::byte>(file), options, out.state);
    out.ok = result.has_value();
    if (!out.ok) {
        out.refusal = result.error();
    }
    return out;
}

// A file with an IHDR of the given colour type and depth, and the given size (1 by 1 by default).
inline png_bytes walk_ihdr_file(std::uint8_t color_type, std::uint8_t depth,
                                std::uint32_t width = 1, std::uint32_t height = 1) {
    auto file = png_builder_signature();
    png_builder_append_chunk(file, "IHDR", png_builder_ihdr_data(width, height, depth, color_type));
    return file;
}

// Appends a one-byte IDAT and an IEND: the minimum a walk needs to succeed after the ancillary
// chunks.
inline void walk_close_file(png_bytes &file) {
    png_builder_append_chunk(file, "IDAT", std::array<std::byte, 1>{std::byte{0}});
    png_builder_append_chunk(file, "IEND", {});
}

// The 8-byte acTL data: frames, then plays (not checked by this version).
inline png_bytes walk_actl_data(std::uint32_t frames, std::uint32_t plays = 0) {
    png_bytes data;
    png_builder_put_be32(data, frames);
    png_builder_put_be32(data, plays);
    return data;
}

// The 26-byte fcTL data, in the order PNG 3 section 11.3.6.2 gives.
inline png_bytes walk_fctl_data(std::uint32_t sequence, std::uint32_t width, std::uint32_t height,
                                std::uint32_t x, std::uint32_t y, std::uint8_t dispose,
                                std::uint8_t blend) {
    png_bytes data;
    png_builder_put_be32(data, sequence);
    png_builder_put_be32(data, width);
    png_builder_put_be32(data, height);
    png_builder_put_be32(data, x);
    png_builder_put_be32(data, y);
    data.push_back(std::byte{0});
    data.push_back(std::byte{10});
    data.push_back(std::byte{0});
    data.push_back(std::byte{100});
    data.push_back(std::byte{dispose});
    data.push_back(std::byte{blend});
    return data;
}

// Checks the three counters of ANCILLARY CHUNKS, the rule of R5: the right one is 1 and the others
// are as the caller says, and the walk accepted the file.
inline void check_counters(const walk_outcome &out, std::uint64_t bad_crc, std::uint64_t malformed,
                           std::uint64_t not_read) {
    GLINTFX_CHECK(out.ok);
    GLINTFX_CHECK_EQ(out.state.collected.ancillary_dropped_bad_crc, bad_crc);
    GLINTFX_CHECK_EQ(out.state.collected.ancillary_dropped_malformed, malformed);
    GLINTFX_CHECK_EQ(out.state.collected.ancillary_not_read, not_read);
}

} // namespace glintfx::test_support
