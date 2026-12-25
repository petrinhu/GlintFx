// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// png_load_file_test.cpp - IMG-PNG-LOAD, gltfx_png_load_file() (platform/asset/png_file.hpp): the
// one-call form that reads a PNG file and decodes it. The oracle of each case is the column
// "Oraculo" of the P- rows of docs/auditoria-api-png.md (Apendice A), never the output of the form
// itself. The files are real (a scratch folder under the temporary directory, as asset_load_test
// does); the requests are counted by the replacement of the global operator new in this executable
// (harness/png_alloc_counter.cpp).
//
// Cases: P-66 (whole_file_is_read_before_the_decode) and P-67
// (load_file_success_missing_damaged_and_bomb, load_file_pixels_allocation_failure_carries_path).
// Under AddressSanitizer the case that FORCES a failure is declared not applicable and counted
// apart (GL-40): ASan's own operator new wins over this one.

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <print>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/image/png_decode.hpp>
#include <glintfx/platform/asset/file.hpp>
#include <glintfx/platform/asset/png_file.hpp>

#include "harness/check.hpp"
#include "harness/png_alloc_counter.hpp"
#include "harness/png_one_call_files.hpp"
#include "harness/test_registry.hpp"

namespace {

namespace fs = std::filesystem;
using glintfx::image::gltfx_png_output_format;
using glintfx::test::png_alloc::request_log;

// Removes a scratch folder and never throws. A file this process still holds open makes the
// throwing remove_all raise, and an exception out of a test body is a red the case does not own: a
// refused removal is reported on the output instead, and the case judges only its own oracle.
void remove_scratch(const fs::path &dir) {
    std::error_code ec;
    fs::remove_all(dir, ec);
    if (ec) {
        std::println("png_load_file_test: scratch folder kept, removal refused: {}", ec.message());
    }
}

// A file this process cannot read, made so by what the platform honours, and restored on leaving
// the scope. POSIX: the permission bits; a root process ignores them, and the case then declares
// itself absent. Windows: the permission bits do not stop a read at all (the read-only attribute
// only blocks writes), so the file is held by a handle with no share mode, and the open under test
// meets a sharing violation. The observable is the same (the open refused, with the path); only the
// mechanism differs, which GL-04 allows.
class unreadable_file {
  public:
    explicit unreadable_file(fs::path path) : m_path(std::move(path)) {
#ifdef _WIN32
        m_handle = CreateFileW(m_path.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING,
                               FILE_ATTRIBUTE_NORMAL, nullptr);
#else
        fs::permissions(m_path, fs::perms::none);
#endif
    }
    ~unreadable_file() {
#ifdef _WIN32
        if (m_handle != INVALID_HANDLE_VALUE) {
            CloseHandle(m_handle);
        }
#else
        std::error_code ec;
        fs::permissions(m_path, fs::perms::owner_all, ec);
#endif
    }
    unreadable_file(const unreadable_file &) = delete;
    unreadable_file &operator=(const unreadable_file &) = delete;

    // False only when the mechanism itself could not be set up: that is a failed setup, never a
    // pass.
    [[nodiscard]] bool taken() const noexcept {
#ifdef _WIN32
        return m_handle != INVALID_HANDLE_VALUE;
#else
        return true;
#endif
    }

    // True when a read of the file by this process is refused. The probe is closed before this
    // returns.
    [[nodiscard]] bool refuses_reads() const {
        const std::ifstream probe(m_path, std::ios::binary);
        return !probe.good();
    }

  private:
    fs::path m_path;
#ifdef _WIN32
    HANDLE m_handle = INVALID_HANDLE_VALUE;
#endif
};

// A scratch folder of this test, created empty; the files are written by write_file().
fs::path scratch_folder(std::string_view name) {
    const fs::path dir = fs::temp_directory_path() / ("glintfx-png-load-file-" + std::string(name));
    remove_scratch(dir);
    fs::create_directories(dir);
    return dir;
}

std::string write_file(const fs::path &dir, std::string_view leaf,
                       std::span<const std::byte> bytes) {
    const fs::path path = dir / leaf;
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char *>(bytes.data()),
              static_cast<std::streamsize>(bytes.size()));
    out.close();
    return path.string();
}

bool asan_declared_not_applicable() {
#if defined(__SANITIZE_ADDRESS__)
    return true;
#else
    return false;
#endif
}

} // namespace

// P-66: the file is read whole, by a request of its own size, before the request for the pixels.
GLINTFX_TEST(whole_file_is_read_before_the_decode) {
    const fs::path dir = scratch_folder("whole-file");
    const std::string path = write_file(
        dir, "good.png", std::span<const std::byte>(glintfx::test::png_files::k_good_png));
    const std::size_t file_size = glintfx::test::png_files::k_good_png.size();

    glintfx::test::png_alloc::start(0);
    const auto decoded = glintfx::asset::gltfx_png_load_file(path, gltfx_png_output_format::rgba8);
    glintfx::test::png_alloc::stop();
    remove_scratch(dir);

    GLINTFX_CHECK(decoded.has_value());
    const request_log log = glintfx::test::png_alloc::requests();
    std::size_t file_request = log.count;
    std::size_t pixel_request = log.count;
    for (std::size_t i = 0; i < log.count && i < glintfx::test::png_alloc::k_max_logged; ++i) {
        if (file_request == log.count && log.sizes[i] == file_size) {
            file_request = i;
        }
        if (pixel_request == log.count && log.arrays[i] && log.sizes[i] == 4) {
            pixel_request = i;
        }
    }
    GLINTFX_CHECK(file_request < log.count);
    GLINTFX_CHECK(pixel_request < log.count);
    GLINTFX_CHECK(file_request < pixel_request);
}

// P-67: the refusals of the file come first, each with its path; a success gives the pixels.
GLINTFX_TEST(load_file_success_missing_damaged_and_bomb) {
    const fs::path dir = scratch_folder("refusals");
    const std::string good = write_file(
        dir, "good.png", std::span<const std::byte>(glintfx::test::png_files::k_good_png));
    const std::string damaged =
        write_file(dir, "damaged.png",
                   std::span<const std::byte>(glintfx::test::png_files::k_damaged_zlib_png));
    const std::string bomb = write_file(
        dir, "bomb.png", std::span<const std::byte>(glintfx::test::png_files::k_bomb_png));
    const std::string missing = (dir / "missing.png").string();

    const auto ok = glintfx::asset::gltfx_png_load_file(good, gltfx_png_output_format::rgba8);
    GLINTFX_CHECK(ok.has_value());
    GLINTFX_CHECK_EQ(ok.value().pixels_bytes, std::size_t{4});

    const auto absent =
        glintfx::asset::gltfx_png_load_file(missing, gltfx_png_output_format::rgba8);
    GLINTFX_CHECK(absent.has_error());
    GLINTFX_CHECK(absent.err().code() == glintfx::gltfx_err_code::not_found);
    GLINTFX_CHECK(absent.err().path() == missing);

    const auto broken =
        glintfx::asset::gltfx_png_load_file(damaged, gltfx_png_output_format::rgba8);
    GLINTFX_CHECK(broken.has_error());
    GLINTFX_CHECK(broken.err().path() == damaged);

    const auto too_big = glintfx::asset::gltfx_png_load_file(bomb, gltfx_png_output_format::rgba8);
    GLINTFX_CHECK(too_big.has_error());
    GLINTFX_CHECK(too_big.err().code() == glintfx::gltfx_err_code::limit_exceeded);
    GLINTFX_CHECK(too_big.err().path() == bomb);

    remove_scratch(dir);
}

// P-67: the request for the pixels, failed on purpose, comes back out_of_memory "pixels" with the
// path.
GLINTFX_TEST(load_file_pixels_allocation_failure_carries_path) {
    if (asan_declared_not_applicable()) {
        std::println("load_file_pixels_allocation_failure_carries_path: not applicable under "
                     "AddressSanitizer (declared)");
        return;
    }
    const fs::path dir = scratch_folder("pixels-failure");
    const std::string path = write_file(
        dir, "good.png", std::span<const std::byte>(glintfx::test::png_files::k_good_png));

    // The pixels of a 1 x 1 RGBA8 image are 4 bytes: the first array request of that size is the
    // one the form makes for them (the file is read into a std::vector, a scalar request).
    glintfx::test::png_alloc::start_failing_size(4);
    const auto failed = glintfx::asset::gltfx_png_load_file(path, gltfx_png_output_format::rgba8);
    glintfx::test::png_alloc::stop();
    remove_scratch(dir);

    GLINTFX_CHECK(failed.has_error());
    GLINTFX_CHECK(failed.err().code() == glintfx::gltfx_err_code::out_of_memory);
    GLINTFX_CHECK(failed.err().rejected_value() == "pixels");
    GLINTFX_CHECK(failed.err().path() == path);
}

// P-67, I1 of the N1 review (revisao-n1-r1.md): a refusal of the read of the file's own bytes comes
// back out_of_memory WITH its path, as the refusal of the pixels does. The request refused is the
// scalar one of the file's size (the std::vector of the read).
GLINTFX_TEST(load_file_read_allocation_failure_carries_path) {
    if (asan_declared_not_applicable()) {
        std::println("load_file_read_allocation_failure_carries_path: not applicable under "
                     "AddressSanitizer (declared)");
        return;
    }
    const fs::path dir = scratch_folder("read-failure");
    const std::string path = write_file(
        dir, "good.png", std::span<const std::byte>(glintfx::test::png_files::k_good_png));

    glintfx::test::png_alloc::start_failing_scalar_size(
        glintfx::test::png_files::k_good_png.size());
    const auto failed = glintfx::asset::gltfx_png_load_file(path, gltfx_png_output_format::rgba8);
    glintfx::test::png_alloc::stop();
    remove_scratch(dir);

    GLINTFX_CHECK(failed.has_error());
    GLINTFX_CHECK(failed.err().code() == glintfx::gltfx_err_code::out_of_memory);
    GLINTFX_CHECK(failed.err().path() == path);
}

// The byte reader of the file, called on its own (no png_file wrapper, which attaches the path to
// any refusal by itself): a refusal of the file's bytes, back as out_of_memory, carries the path.
GLINTFX_TEST(load_file_bytes_allocation_failure_carries_path) {
    if (asan_declared_not_applicable()) {
        std::println("load_file_bytes_allocation_failure_carries_path: not applicable under "
                     "AddressSanitizer (declared)");
        return;
    }
    const fs::path dir = scratch_folder("bytes-failure");
    const std::string path = write_file(
        dir, "good.png", std::span<const std::byte>(glintfx::test::png_files::k_good_png));

    glintfx::test::png_alloc::start_failing_scalar_size(
        glintfx::test::png_files::k_good_png.size());
    const auto failed = glintfx::asset::gltfx_load_file_bytes(path);
    glintfx::test::png_alloc::stop();
    remove_scratch(dir);

    GLINTFX_CHECK(failed.has_error());
    GLINTFX_CHECK(failed.err().code() == glintfx::gltfx_err_code::out_of_memory);
    GLINTFX_CHECK(failed.err().path() == path);
}

// I2 of the N1 review (revisao-n1-r1.md): each hostile path or file has a case of its own. The
// oracle of each is the public contract (file.hpp, the decoder's refusals), written before the run.

// A directory given as the path: invalid_argument, with the path.
GLINTFX_TEST(load_file_directory_is_invalid_argument_with_path) {
    const fs::path dir = scratch_folder("hostile-directory");
    const std::string path = dir.string();
    const auto refused = glintfx::asset::gltfx_png_load_file(path, gltfx_png_output_format::rgba8);
    remove_scratch(dir);
    GLINTFX_CHECK(refused.has_error());
    GLINTFX_CHECK(refused.err().code() == glintfx::gltfx_err_code::invalid_argument);
    GLINTFX_CHECK(refused.err().path() == path);
}

// An empty file: parse_failure "signature", with the path.
GLINTFX_TEST(load_file_empty_file_is_parse_failure_signature_with_path) {
    const fs::path dir = scratch_folder("hostile-empty");
    const std::string path = write_file(dir, "empty.png", std::span<const std::byte>{});
    const auto refused = glintfx::asset::gltfx_png_load_file(path, gltfx_png_output_format::rgba8);
    remove_scratch(dir);
    GLINTFX_CHECK(refused.has_error());
    GLINTFX_CHECK(refused.err().code() == glintfx::gltfx_err_code::parse_failure);
    GLINTFX_CHECK(refused.err().rejected_value() == "signature");
    GLINTFX_CHECK(refused.err().path() == path);
}

// A file that is not a PNG (plain text): parse_failure "signature", with the path.
GLINTFX_TEST(load_file_not_png_is_parse_failure_signature_with_path) {
    const fs::path dir = scratch_folder("hostile-not-png");
    const std::string text = "this is a text file, not a PNG image\n";
    const std::string path = write_file(
        dir, "notes.png",
        std::span<const std::byte>(reinterpret_cast<const std::byte *>(text.data()), text.size()));
    const auto refused = glintfx::asset::gltfx_png_load_file(path, gltfx_png_output_format::rgba8);
    remove_scratch(dir);
    GLINTFX_CHECK(refused.has_error());
    GLINTFX_CHECK(refused.err().code() == glintfx::gltfx_err_code::parse_failure);
    GLINTFX_CHECK(refused.err().rejected_value() == "signature");
    GLINTFX_CHECK(refused.err().path() == path);
}

// A truncated PNG (the signature and two bytes of the first chunk length): parse_failure
// "chunk_length", with the path.
GLINTFX_TEST(load_file_truncated_png_is_parse_failure_chunk_length_with_path) {
    const fs::path dir = scratch_folder("hostile-truncated");
    const auto &good = glintfx::test::png_files::k_good_png;
    const std::span<const std::byte> cut(good.data(), 10);
    const std::string path = write_file(dir, "truncated.png", cut);
    const auto refused = glintfx::asset::gltfx_png_load_file(path, gltfx_png_output_format::rgba8);
    remove_scratch(dir);
    GLINTFX_CHECK(refused.has_error());
    GLINTFX_CHECK(refused.err().code() == glintfx::gltfx_err_code::parse_failure);
    GLINTFX_CHECK(refused.err().rejected_value() == "chunk_length");
    GLINTFX_CHECK(refused.err().path() == path);
}

// A file without read permission: io_failure, with the path. A process that can read the file
// anyway (root) cannot show this refusal: the case is then declared absent, never passed silently.
GLINTFX_TEST(load_file_unreadable_is_io_failure_with_path) {
    const fs::path dir = scratch_folder("hostile-unreadable");
    const std::string path = write_file(
        dir, "locked.png", std::span<const std::byte>(glintfx::test::png_files::k_good_png));
    bool readable_anyway = false;
    {
        // The lock lives only for this block: it is released before the cleanup below runs.
        const unreadable_file locked{fs::path(path)};
        GLINTFX_CHECK(locked.taken());
        readable_anyway = !locked.refuses_reads();
        if (!readable_anyway) {
            const auto refused =
                glintfx::asset::gltfx_png_load_file(path, gltfx_png_output_format::rgba8);
            GLINTFX_CHECK(refused.has_error());
            GLINTFX_CHECK(refused.err().code() == glintfx::gltfx_err_code::io_failure);
            GLINTFX_CHECK(refused.err().path() == path);
        }
    }
    remove_scratch(dir);
    if (readable_anyway) {
        std::println("load_file_unreadable_is_io_failure_with_path: absent here (the file is "
                     "readable by this process, as root does)");
    }
}

// A name with the bytes 0xff 0xfe: it is a valid name on Linux, so the file loads; where the
// system refuses the name, the refusal carries the path. The same oracle on every system.
GLINTFX_TEST(load_file_odd_name_bytes_load_or_refuse_with_path) {
    const fs::path dir = scratch_folder("hostile-odd-name");
    const std::string leaf = std::string("odd-\xff\xfe.png");
    const std::string path =
        write_file(dir, leaf, std::span<const std::byte>(glintfx::test::png_files::k_good_png));
    const auto result = glintfx::asset::gltfx_png_load_file(path, gltfx_png_output_format::rgba8);
    remove_scratch(dir);
    if (result.has_value()) {
        GLINTFX_CHECK_EQ(result.value().pixels_bytes, std::size_t{4});
    } else {
        // The path the error carries is the neutralised text (gltfx_err::with_path): the invalid
        // bytes are written as \xHH, so the leaf is compared in that form, never raw.
        GLINTFX_CHECK(result.err().path().ends_with("odd-\\xff\\xfe.png"));
    }
}

// An empty path: not_found, with the (empty) path.
GLINTFX_TEST(load_file_empty_path_is_not_found_with_path) {
    const auto refused = glintfx::asset::gltfx_png_load_file("", gltfx_png_output_format::rgba8);
    GLINTFX_CHECK(refused.has_error());
    GLINTFX_CHECK(refused.err().code() == glintfx::gltfx_err_code::not_found);
    GLINTFX_CHECK(refused.err().path().empty());
}

// A path with an embedded NUL is refused before any open: invalid_argument, on every system (the
// NUL decision of PR #372). The whole path is carried, neutralised: the NUL comes back as \x00.
GLINTFX_TEST(load_file_path_with_nul_carries_the_whole_path) {
    const std::string path("a\0b.png", 7);
    const auto refused = glintfx::asset::gltfx_png_load_file(path, gltfx_png_output_format::rgba8);
    GLINTFX_CHECK(refused.has_error());
    GLINTFX_CHECK(refused.err().code() == glintfx::gltfx_err_code::invalid_argument);
    GLINTFX_CHECK(refused.err().path() == "a\\x00b.png");
}
