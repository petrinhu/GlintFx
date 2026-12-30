// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// asset_file_os_code_test.cpp - FILE-UTF8 (TODO.md, GODS_LAWS.md GL-04/GL-20): an io_failure of
// gltfx_load_file_bytes() carries the system's OWN code in os_error_code(): errno on POSIX,
// GetLastError() on Windows (err.hpp). Leader's decision of 25/12/2026 for a path above the Windows
// ceiling: the same read failure, "com o código do Windows junto".
//
// Three ways to fail, one per place where the native layer reports a code: the path resolution,
// the open and the read. Each provokes a failure whose code is known in advance on each system.

#include <cerrno>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <glintfx/core/err.hpp>
#include <glintfx/platform/asset/file.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

namespace {

#if defined(_WIN32)

// A scratch file with four bytes, removed when the case leaves its scope.
class scratch_file {
  public:
    explicit scratch_file(const char *tag)
        : path_(std::filesystem::temp_directory_path() /
                ("glintfx_os_code_" + std::string(tag) + "_" +
                 std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))) {
        std::ofstream(path_, std::ios::binary) << "abcd";
    }
    scratch_file(const scratch_file &) = delete;
    scratch_file &operator=(const scratch_file &) = delete;
    ~scratch_file() {
        std::error_code ignored;
        std::filesystem::remove(path_, ignored);
    }
    [[nodiscard]] const std::filesystem::path &path() const noexcept { return path_; }

  private:
    std::filesystem::path path_;
};

// A second handle on the file, with the share mode the case asks for. Closing it also drops any
// byte-range lock taken on it.
class held_handle {
  public:
    held_handle(const std::filesystem::path &path, DWORD share) noexcept
        : handle_(::CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, share, nullptr,
                                OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr)) {}
    held_handle(const held_handle &) = delete;
    held_handle &operator=(const held_handle &) = delete;
    ~held_handle() {
        if (handle_ != INVALID_HANDLE_VALUE) {
            ::CloseHandle(handle_);
        }
    }
    [[nodiscard]] HANDLE get() const noexcept { return handle_; }

  private:
    HANDLE handle_;
};

#endif

[[nodiscard]] std::string utf8_of(const std::filesystem::path &path) {
    const std::u8string text = path.u8string();
    return std::string(text.begin(), text.end());
}

} // namespace

// The path is refused before any open: above 32767 units on Windows (the verbatim form, so the
// loader's own check decides, with no system call), above PATH_MAX on POSIX.
GLINTFX_TEST(path_above_the_ceiling_carries_the_system_code) {
    std::string text;
#if defined(_WIN32)
    text = "\\\\?\\C:";
    const std::int64_t expected = ERROR_FILENAME_EXCED_RANGE;
#else
    text = "caminho_acima_do_teto";
    const std::int64_t expected = ENAMETOOLONG;
#endif
    while (text.size() <= 32767) {
        text += "\\componente_de_um_caminho_muito_longo";
    }
#if !defined(_WIN32)
    for (char &ch : text) {
        ch = ch == '\\' ? '/' : ch;
    }
#endif

    const auto result = glintfx::asset::gltfx_load_file_bytes(text);

    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK(result.err().code() == glintfx::gltfx_err_code::io_failure);
    GLINTFX_CHECK_EQ(result.err().os_error_code(), expected);
}

// The open fails: a sharing violation on Windows, a symlink that points to itself on POSIX.
GLINTFX_TEST(refused_open_carries_the_system_code) {
#if defined(_WIN32)
    const scratch_file file("open");
    const held_handle exclusive(file.path(), 0);
    GLINTFX_CHECK(exclusive.get() != INVALID_HANDLE_VALUE);

    const auto result = glintfx::asset::gltfx_load_file_bytes(utf8_of(file.path()));
    const std::int64_t expected = ERROR_SHARING_VIOLATION;
#else
    const std::filesystem::path loop =
        std::filesystem::temp_directory_path() /
        ("glintfx_os_code_loop_" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_symlink(loop, loop);

    const auto result = glintfx::asset::gltfx_load_file_bytes(utf8_of(loop));
    const std::int64_t expected = ELOOP;
    std::error_code ignored;
    std::filesystem::remove(loop, ignored);
#endif

    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK(result.err().code() == glintfx::gltfx_err_code::io_failure);
    GLINTFX_CHECK_EQ(result.err().os_error_code(), expected);
}

// The open succeeds and the read fails: a byte range locked by another handle on Windows, the
// unmapped first page of /proc/self/mem on Linux.
GLINTFX_TEST(failed_read_carries_the_system_code) {
#if defined(_WIN32)
    const scratch_file file("read");
    const held_handle locker(file.path(), FILE_SHARE_READ | FILE_SHARE_WRITE);
    OVERLAPPED from_start{};
    GLINTFX_CHECK(::LockFileEx(locker.get(), LOCKFILE_EXCLUSIVE_LOCK, 0, 4, 0, &from_start) !=
                  FALSE);

    const auto result = glintfx::asset::gltfx_load_file_bytes(utf8_of(file.path()));
    const std::int64_t expected = ERROR_LOCK_VIOLATION;
#else
    const auto result = glintfx::asset::gltfx_load_file_bytes("/proc/self/mem");
    const std::int64_t expected = EIO;
#endif

    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK(result.err().code() == glintfx::gltfx_err_code::io_failure);
    GLINTFX_CHECK_EQ(result.err().os_error_code(), expected);
}
