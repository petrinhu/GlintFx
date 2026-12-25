// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// asset_file_ceiling_test.cpp - ASSET-FILE-TETO (TODO.md, revisao 0 T-10, GODS_LAWS.md
// GL-20/GL-22): the declared size ceiling of gltfx_load_file_bytes(). A file larger than the
// ceiling is refused with limit_exceeded and rejected_value "file_size", and the ceiling is checked
// while the file is read, so the refusal never depends on the size the system reports.
//
// The cases here are the ones that separate "the ceiling exists" from "the ceiling is enforced":
// the boundary (N bytes reads, N + 1 bytes is refused), the zero argument (0 selects the library
// default, the value the FILE-SAVE plan uses), and the default itself.

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <vector>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/platform/asset/file.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

namespace {

constexpr std::uint64_t k_mib = std::uint64_t{1} << 20U;

// make_fixture - a file of exactly `size` bytes in a fresh scratch folder under the temporary
// directory (TMPDIR, the project convention). Returns its path as UTF-8 text.
[[nodiscard]] std::string make_fixture(std::string_view tag, std::uintmax_t size) {
    static int counter = 0;
    ++counter;
    const std::filesystem::path dir =
        std::filesystem::temp_directory_path() /
        ("glintfx_asset_ceiling_" + std::string(tag) + "_" + std::to_string(counter));
    std::filesystem::create_directories(dir);
    const std::filesystem::path file = dir / "fixture.bin";
    std::ofstream out(file, std::ios::binary);
    const std::string filler(static_cast<std::size_t>(size), 'x');
    out.write(filler.data(), static_cast<std::streamsize>(filler.size()));
    out.close();
    return file.string();
}

} // namespace

GLINTFX_TEST(file_exactly_at_the_ceiling_reads_whole) {
    const std::string path = make_fixture("at_ceiling", 4096);
    const auto result = glintfx::asset::gltfx_load_file_bytes(path, 4096);
    GLINTFX_CHECK(!result.has_error());
    GLINTFX_CHECK_EQ(result.value().size(), std::size_t{4096});
}

GLINTFX_TEST(file_one_byte_over_the_ceiling_is_limit_exceeded) {
    const std::string path = make_fixture("over_ceiling", 4097);
    const auto result = glintfx::asset::gltfx_load_file_bytes(path, 4096);
    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK(result.err().code() == glintfx::gltfx_err_code::limit_exceeded);
    GLINTFX_CHECK(result.err().rejected_value() == "file_size");
}

GLINTFX_TEST(zero_ceiling_argument_selects_the_library_default) {
    const std::string path = make_fixture("zero_default", 4097);
    const auto result = glintfx::asset::gltfx_load_file_bytes(path, 0);
    GLINTFX_CHECK(!result.has_error());
    GLINTFX_CHECK_EQ(result.value().size(), std::size_t{4097});
}

GLINTFX_TEST(default_ceiling_covers_a_256_mib_decoded_image_file) {
    // The PNG decode ceiling is 256 MiB of pixels; a file ceiling below it would refuse PNG files
    // the decoder accepts. Pins the consistency argument of the pending leader decision.
    GLINTFX_CHECK(glintfx::asset::k_default_max_file_bytes >= 256 * k_mib);
}
