// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// asset_long_path_test.cpp - FILE-UTF8 (TODO.md, GODS_LAWS.md GL-04/GL-20/GL-21): a file whose path
// is longer than 260 characters must open and read the same bytes as a file with a short path.
//
// The public promise is the same on every system (GL-04, parity): gltfx_load_file_bytes() reads
// the file, whatever the length of the path. The mechanism differs per system, and the test proves
// the same observable outcome on each one:
//   - POSIX: PATH_MAX is 4096 and NAME_MAX is 255 per component, so the path below is long but
//     legal, and the read must succeed with no change in the loader.
//   - Windows: CreateFileW refuses a path longer than MAX_PATH (260) unless it carries the
//     extended-length prefix (a backslash pair, a question mark, a backslash). The test creates
//     the tree and the file through the prefixed form (setup only), and
//     passes the PLAIN long path to gltfx_load_file_bytes(). This test is therefore expected to be
//     RED on Windows until the loader opens long paths itself. That red has not been observed yet:
//     it is an expectation written before the implementation, as GL-20 requires, and it is
//     declared as unseen in the commit that adds this file.
//
// The tree is built with a loop, never by recursion, and it has a fixed depth and a fixed component
// length, so the test cannot grow without bound. Every name is ASCII, so the byte length of the
// path is also its character length, and the test checks that the length is really above 260 before
// it reads anything: a path that is not long would make the test prove nothing.
//
// Cleanup is RAII: the scratch tree is removed when the test ends, on success and on failure. The
// removal uses the error_code overload and ignores its error, so a failed cleanup never throws out
// of a destructor.

#include <chrono>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <ios>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include <glintfx/core/err.hpp>
#include <glintfx/platform/asset/file.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

namespace {

// The length above which CreateFileW needs the \\?\ prefix on Windows (MAX_PATH).
constexpr std::size_t k_max_path_chars = 260;
// Every directory of the chain has exactly this many characters (below NAME_MAX of 255).
constexpr std::size_t k_component_length = 60;
// Number of nested directories. 6 * (60 + 1) = 366 characters of path, above k_max_path_chars
// before the scratch root is added.
constexpr std::size_t k_depth = 6;
constexpr std::string_view k_file_name = "conteudo_longo.bin";

// The form used for setup and cleanup. On Windows it is the \\?\ prefixed form, so that creating
// and removing the long tree succeeds whatever the system's long-path setting; on POSIX it is the
// path itself. The call under test never receives this form.
[[nodiscard]] std::filesystem::path setup_form(const std::filesystem::path &path) {
#if defined(_WIN32)
    return std::filesystem::path(std::wstring(L"\\\\?\\") + path.native());
#else
    return path;
#endif
}

[[nodiscard]] std::string_view utf8_view(const std::u8string &text) noexcept {
    return std::string_view(reinterpret_cast<const char *>(text.data()), text.size());
}

// Removes the scratch tree when the test leaves its scope, whatever the outcome.
class scratch_tree {
  public:
    explicit scratch_tree(std::filesystem::path root) : root_(std::move(root)) {}
    scratch_tree(const scratch_tree &) = delete;
    scratch_tree &operator=(const scratch_tree &) = delete;
    scratch_tree(scratch_tree &&) = delete;
    scratch_tree &operator=(scratch_tree &&) = delete;

    ~scratch_tree() {
        std::error_code ignored;
        std::filesystem::remove_all(setup_form(root_), ignored);
    }

  private:
    std::filesystem::path root_;
};

// The deepest directory of the chain under base, built by appending a fixed-length component per
// level. Pure path arithmetic: nothing is created here.
[[nodiscard]] std::filesystem::path deepest_directory(const std::filesystem::path &base) {
    std::filesystem::path current = base;
    for (std::size_t level = 0; level < k_depth; ++level) {
        std::string name = "caminho_longo_" + std::to_string(level);
        name.resize(k_component_length, '_');
        current /= name;
    }
    return current;
}

// Writes the bytes exactly, NUL and high-bit bytes included. Returns false if the stream failed.
[[nodiscard]] bool write_bytes(const std::filesystem::path &path,
                               const std::vector<std::byte> &content) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) {
        return false;
    }
    out.write(reinterpret_cast<const char *>(content.data()),
              static_cast<std::streamsize>(content.size()));
    out.close();
    return !out.fail();
}

} // namespace

GLINTFX_TEST(path_longer_than_260_chars_reads_exact_bytes) {
    const std::filesystem::path base =
        std::filesystem::temp_directory_path() /
        ("glintfx_long_path_" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    const scratch_tree scratch(base);

    const std::filesystem::path deepest = deepest_directory(base);
    std::error_code created_ec;
    std::filesystem::create_directories(setup_form(deepest), created_ec);
    GLINTFX_CHECK(!created_ec);

    const std::filesystem::path file = deepest / k_file_name;
    const std::vector<std::byte> content{std::byte{0x4C}, std::byte{0x00}, std::byte{0xFF},
                                         std::byte{0x0A}};
    GLINTFX_CHECK(write_bytes(setup_form(file), content));

    // The length is checked on the path the call receives, so the test cannot pass on a short path.
    const std::u8string call_text = file.u8string();
    GLINTFX_CHECK(call_text.size() > k_max_path_chars);

    const glintfx::gltfx_rslt<std::vector<std::byte>> result =
        glintfx::asset::gltfx_load_file_bytes(utf8_view(call_text));

    GLINTFX_CHECK(result.has_value());
    GLINTFX_CHECK(result.value() == content);
}
