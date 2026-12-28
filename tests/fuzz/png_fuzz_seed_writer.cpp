// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
//
// png_fuzz_seed_writer.cpp - IMG-FUZZ, commit 1 (D-WP1-0228): writes the committed kits as binary
// seeds for the two fuzz targets. Usage: png_fuzz_seed_writer <png-dir> <inflate-dir>. The job
// creates both directories in a temporary place; nothing this program writes is versioned. The
// kits are the text .inc files of tests/fixtures; the program reads them through their records,
// never through a copy of their bytes.
//
// Prints sementes_png=<n> sementes_inflate=<n> max_png=<bytes> max_inflate=<bytes>, and exits with
// 1 when either kit gives zero seeds (GL-40: a corpus of zero is a failure, not a pass).

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <span>
#include <string>
#include <string_view>

#include "harness/hostile_fixture.hpp"
#include "harness/png_decode_fixture.hpp"

namespace glintfx::test_support {
#include "fixtures/inflate/inflate_fixtures.inc"
#include "fixtures/png_decode/png_decode_fixtures.inc"
} // namespace glintfx::test_support

namespace {

// Writes one seed as <dir>/<index>.bin and returns its size; a short write is fatal for the run.
std::size_t write_seed(const std::filesystem::path &dir, std::size_t index,
                       std::span<const std::uint8_t> bytes) {
    char name[32];
    std::snprintf(name, sizeof name, "%06zu.bin", index);
    std::ofstream out(dir / name, std::ios::binary | std::ios::trunc);
    out.write(reinterpret_cast<const char *>(bytes.data()),
              static_cast<std::streamsize>(bytes.size()));
    if (!out) {
        std::fprintf(stderr, "png_fuzz_seed_writer: escrita falhou: %s\n", name);
        std::exit(2);
    }
    return bytes.size();
}

} // namespace

int main(int argc, char **argv) {
    if (argc != 3) {
        std::fprintf(stderr, "uso: png_fuzz_seed_writer <png-dir> <inflate-dir>\n");
        return 2;
    }
    const std::filesystem::path png_dir = argv[1];
    const std::filesystem::path inflate_dir = argv[2];

    std::size_t png_count = 0;
    std::size_t png_max = 0;
    for (const auto &fixture : glintfx::test_support::k_png_decode_fixtures) {
        png_max = std::max(png_max, write_seed(png_dir, png_count, fixture.file));
        ++png_count;
    }

    std::size_t inflate_count = 0;
    std::size_t inflate_max = 0;
    for (const auto &fixture : glintfx::test_support::k_inflate_fixtures) {
        inflate_max = std::max(inflate_max, write_seed(inflate_dir, inflate_count, fixture.stream));
        ++inflate_count;
    }

    std::printf("sementes_png=%zu sementes_inflate=%zu max_png=%zu max_inflate=%zu\n", png_count,
                inflate_count, png_max, inflate_max);
    return (png_count == 0 || inflate_count == 0) ? 1 : 0;
}
