// SPDX-License-Identifier: AGPL-3.0-or-later
// asset_file_refusal_test.cpp - ASSET-FILE-TETO, revisao automatica de
// 23/12/2026: the paths the file reader refuses before it reads anything. Two
// families are covered.
//
// Windows device namespace (\\.\ and the verbatim \\?\ prefix naming a device,
// not a drive or a UNC share): the path text is classified by
// path_names_device_namespace(), a platform-neutral pure function, so these
// cases run on every system. The refusal itself runs on Windows only.
//
// POSIX character devices and FIFOs: refused as invalid_argument, and the read
// never blocks. The name is checked with stat() before open(), and the
// descriptor is checked with fstat() after it. Behaviour only: no test can
// observe whether open() was called, so the stat-first order is reviewed in the
// code, not proved here.

#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>

#if !defined(_WIN32)
#include <sys/stat.h>
#endif

#include <glintfx/core/err.hpp>
#include <glintfx/core/err_code.hpp>
#include <glintfx/platform/asset/file.hpp>

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

namespace {

namespace asset = glintfx::asset;

// make_scratch_dir - an EMPTY folder under the temporary directory (TMPDIR, the
// project convention). A leftover from an earlier run is removed first, so a
// fixture such as the FIFO is always created.
[[nodiscard]] std::filesystem::path make_scratch_dir(std::string_view tag) {
    const std::filesystem::path dir =
        std::filesystem::temp_directory_path() / ("glintfx_asset_refusal_" + std::string(tag));
    std::error_code ignored;
    std::filesystem::remove_all(dir, ignored);
    std::filesystem::create_directories(dir);
    return dir;
}

} // namespace

GLINTFX_TEST(windows_device_namespace_paths_are_recognised) {
    using asset::detail::path_names_device_namespace;
    GLINTFX_CHECK(path_names_device_namespace(R"(\\.\PhysicalDrive0)"));
    GLINTFX_CHECK(path_names_device_namespace(R"(\\.\C:)"));
    GLINTFX_CHECK(path_names_device_namespace(R"(//./C:/x)"));
    GLINTFX_CHECK(path_names_device_namespace(R"(\\?\GLOBALROOT\Device\HarddiskVolume1\x)"));
    GLINTFX_CHECK(
        path_names_device_namespace(R"(\\?\Volume{6e1d0c7a-0000-0000-0000-100000000000}\x)"));
}

// Windows normalises "/" and mixed separators in the verbatim prefix, and "..", so only the exact
// backslash prefix may be exempt; every other spelling of the verbatim or NT object prefix is
// refused.
GLINTFX_TEST(forward_slash_and_mixed_verbatim_variants_are_device_namespace) {
    using asset::detail::path_names_device_namespace;
    GLINTFX_CHECK(path_names_device_namespace("//?/C:/../GLOBALROOT/Device/x"));
    GLINTFX_CHECK(path_names_device_namespace("//?/UNC/../PhysicalDrive0"));
    GLINTFX_CHECK(path_names_device_namespace("\\/?\\C:\\x"));
    GLINTFX_CHECK(path_names_device_namespace("/\\?/C:/x"));
}

GLINTFX_TEST(nt_object_prefix_is_device_namespace_with_any_separator) {
    using asset::detail::path_names_device_namespace;
    GLINTFX_CHECK(path_names_device_namespace(R"(\??\PhysicalDrive0)"));
    GLINTFX_CHECK(path_names_device_namespace("/??/C:/x"));
    GLINTFX_CHECK(path_names_device_namespace("\\??/C:/x"));
}

GLINTFX_TEST(drive_unc_and_relative_paths_are_not_device_namespace) {
    using asset::detail::path_names_device_namespace;
    GLINTFX_CHECK(!path_names_device_namespace(R"(C:\assets\model.gltf)"));
    GLINTFX_CHECK(!path_names_device_namespace(R"(\\?\C:\assets\model.gltf)"));
    GLINTFX_CHECK(!path_names_device_namespace(R"(\\?\UNC\server\share\model.gltf)"));
    GLINTFX_CHECK(!path_names_device_namespace(R"(\\server\share\model.gltf)"));
    GLINTFX_CHECK(!path_names_device_namespace(R"(assets\model.gltf)"));
    GLINTFX_CHECK(!path_names_device_namespace("model.gltf"));
}

#if !defined(_WIN32)

GLINTFX_TEST(posix_character_device_is_invalid_argument) {
    const auto result = asset::gltfx_load_file_bytes("/dev/null");
    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK(result.err().code() == glintfx::gltfx_err_code::invalid_argument);
}

GLINTFX_TEST(posix_fifo_is_invalid_argument_and_never_blocks) {
    const std::filesystem::path fifo = make_scratch_dir("fifo") / "pipe";
    GLINTFX_CHECK(::mkfifo(fifo.c_str(), 0600) == 0);
    const auto result = asset::gltfx_load_file_bytes(fifo.string());
    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK(result.err().code() == glintfx::gltfx_err_code::invalid_argument);
}

#endif
