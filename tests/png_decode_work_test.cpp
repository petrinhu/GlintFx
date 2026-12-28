// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <span>
#include <string>
#include <vector>

#include "image/png_decode_core.hpp"
#include "image/png_walk_options.hpp"

#include "harness/check.hpp"
#include "harness/png_decode_kit.hpp"
#include "harness/test_registry.hpp"

// png_decode_work_test.cpp - IMG-PNG, the work of a call (P-06, image/png_decode.hpp, THE WORK): at
// most proportional to the bytes of the file plus the bytes the call writes. The internal counter
// (outcome.work) is the sum of three counters: the bytes the walk reads (each chunk once), the
// bytes the inflate consumes (each input byte once), and the rows unfiltered (each output byte
// once). Each counter is bounded by its own source of bytes, so the sum is at most 2 * file +
// output. That bound is derived here from the text and the counters, not read from the library; it
// is the constant this test uses (see the report).

namespace {

using glintfx::image::detail::png_decode_destination;
using glintfx::image::detail::png_decode_file;
using glintfx::image::detail::png_decode_request;
using glintfx::image::detail::png_walk_options;
using glintfx::test_support::decode_kit_all;
using glintfx::test_support::kit_file;
using glintfx::test_support::kit_options;

// The bound, from the three counters: the walk reads the file once (file bytes); the inflate
// consumes the raw rows once (raw bytes); each row is counted again as raw bytes plus output bytes
// when it is unfiltered (raw + output). So the work is at most 2 * file + 2 * raw + output, with
// raw = height * (raw row + filter byte). The fixed allowance covers the code tables the inflate
// builds once per dynamic block (a few hundred entries), a cost that does not grow with the file:
// an inference from that table size.
constexpr std::uint64_t k_table_allowance = 2048;

// The work of one accepted record, with the bound checked against it.
void check_bound(const glintfx::test_support::png_decode_fixture &record) {
    const auto file = kit_file(record);
    const auto options = kit_options(record);
    const std::size_t output = std::size_t{record.width} * record.height * 4;
    std::vector<std::byte> pixels(output);
    std::vector<std::byte> scratch(65536);
    png_decode_destination destination{};
    destination.output_format = 1;
    destination.pixels = pixels;
    destination.bytes_per_row = std::size_t{record.width} * 4;
    destination.scratch = scratch;
    const png_walk_options walk{options.max_width, options.max_height, options.max_pixels,
                                options.verify_checksums};
    const auto outcome = png_decode_file(png_decode_request{file, walk, destination});
    GLINTFX_CHECK(outcome.has_value());
    const std::uint64_t work = outcome.value().work;
    const std::uint64_t raw =
        std::uint64_t{record.height} * (outcome.value().geometry.raw_row_bytes + 1);
    const std::uint64_t bound = 2 * file.size() + 2 * raw + output + k_table_allowance;
    if (work > bound) {
        (void)std::fprintf(stderr, "work: %s file=%zu output=%zu work=%llu bound=%llu\n",
                           std::string(record.name).c_str(), file.size(), output,
                           static_cast<unsigned long long>(work),
                           static_cast<unsigned long long>(bound));
    }
    GLINTFX_CHECK(work <= bound);
}

} // namespace

// P-06: the work of every accepted record is bounded by the file's bytes and the output's bytes.
GLINTFX_TEST(work_is_bounded_by_file_and_output_bytes) {
    std::size_t checked = 0;
    for (const auto *record : decode_kit_all()) {
        if (record->refusal != "ok" || record->options != "default") {
            continue;
        }
        check_bound(*record);
        ++checked;
    }
    GLINTFX_CHECK(checked > 0);
}
