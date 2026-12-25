// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// asset_file_refusal_test.cpp - ASSET-FILE-TETO, revisao automatica de
// 23/12/2026: the paths the file reader refuses before it reads anything. Three
// families are covered.
//
// Windows device namespace (\\.\, the NT prefix \??\, and every verbatim-looking
// spelling except the exact backslash \\?\ naming a drive or a UNC share), and
// Windows named-pipe channels (\\servidor\pipe\... and \\?\UNC\servidor\pipe\...).
// Both are classified by pure functions, so these cases run on every system. The
// refusal itself runs on Windows only.
//
// A directory is refused as invalid_argument on every system (the POSIX stat()
// filter, the Windows attribute filter), and so are POSIX character devices and
// FIFOs, which never block. Behaviour only: no test can observe whether open()
// was called, so the filter-before-open order is reviewed in the code, not proved.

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

#if !defined(_WIN32)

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

#endif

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

// The literals split "??" from "/" so no trigraph-like sequence reaches the compiler under -Werror.
GLINTFX_TEST(nt_object_prefix_is_device_namespace_with_any_separator) {
    using asset::detail::path_names_device_namespace;
    GLINTFX_CHECK(path_names_device_namespace(R"(\??\PhysicalDrive0)"));
    GLINTFX_CHECK(path_names_device_namespace("/?"
                                              "?/C:/x"));
    GLINTFX_CHECK(path_names_device_namespace("\\?"
                                              "?/C:/x"));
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

// The leader's decision (23/12/2026): a network folder stays allowed; a named-pipe channel is
// refused before any open. Only the pipe share is refused here, not the folder next to it.
GLINTFX_TEST(network_named_pipe_channels_are_recognised) {
    using asset::detail::path_names_named_pipe_channel;
    GLINTFX_CHECK(path_names_named_pipe_channel(R"(\\servidor\pipe\x)"));
    GLINTFX_CHECK(path_names_named_pipe_channel("//servidor/pipe/x"));
    GLINTFX_CHECK(path_names_named_pipe_channel(R"(\\?\UNC\servidor\pipe\x)"));
    GLINTFX_CHECK(path_names_named_pipe_channel(R"(\\?\UNC\SERVIDOR\PIPE\x)"));
    GLINTFX_CHECK(path_names_named_pipe_channel(R"(\\servidor\Pipe)"));
}

// Mailslots are a network communication channel too: the same refusal as the pipe, before any open.
GLINTFX_TEST(network_mailslot_channels_are_recognised) {
    using asset::detail::path_names_named_pipe_channel;
    GLINTFX_CHECK(path_names_named_pipe_channel(R"(\\servidor\mailslot\x)"));
    GLINTFX_CHECK(path_names_named_pipe_channel("//servidor/MAILSLOT/x"));
    GLINTFX_CHECK(path_names_named_pipe_channel(R"(\\?\UNC\servidor\mailslot\x)"));
    GLINTFX_CHECK(path_names_named_pipe_channel(R"(\\servidor\mailslot)"));
}

// Spellings Windows normalises before it opens: repeated separators, "." segments, and trailing
// dots or spaces on the share name. The classifier must see the same share the open would use.
GLINTFX_TEST(channel_spellings_windows_normalises_are_refused) {
    using asset::detail::path_names_named_pipe_channel;
    GLINTFX_CHECK(path_names_named_pipe_channel(R"(\\servidor\\pipe\x)"));
    GLINTFX_CHECK(path_names_named_pipe_channel(R"(\\servidor\.\pipe\x)"));
    GLINTFX_CHECK(path_names_named_pipe_channel(R"(\\servidor\pipe.\x)"));
    GLINTFX_CHECK(path_names_named_pipe_channel(R"(\\servidor\pipe \x)"));
    GLINTFX_CHECK(path_names_named_pipe_channel(R"(\\servidor\pipe.)"));
    GLINTFX_CHECK(path_names_named_pipe_channel(R"(\\servidor\mailslot.\x)"));
    GLINTFX_CHECK(path_names_named_pipe_channel(R"(\\servidor\mailslot \x)"));
    GLINTFX_CHECK(path_names_named_pipe_channel("//servidor//pipe//x"));
    GLINTFX_CHECK(path_names_named_pipe_channel(R"(\\?\UNC\servidor\.\pipe.\x)"));
}

// A UNC path without a host or a share, or whose host or share is "." or "..", is refused before
// the open: Windows would not name a file there, and the classifier cannot tell what is meant.
GLINTFX_TEST(malformed_unc_paths_are_refused) {
    using asset::detail::unc_name_is_malformed;
    GLINTFX_CHECK(unc_name_is_malformed(R"(\\servidor)"));
    GLINTFX_CHECK(unc_name_is_malformed(R"(\\servidor\)"));
    GLINTFX_CHECK(unc_name_is_malformed(R"(\\..\pipe\x)"));
    GLINTFX_CHECK(unc_name_is_malformed(R"(\\servidor\..\x)"));
}

// Windows resolves ".." and "." inside a non-verbatim UNC path, so the text the classifier reads is
// not the text the open would use. Such paths are refused before the open, whatever the channel.
GLINTFX_TEST(unc_dot_dot_and_dot_segments_are_refused) {
    using asset::detail::unc_name_is_malformed;
    GLINTFX_CHECK(unc_name_is_malformed(R"(\\servidor\pasta\..\pipe\x)"));
    GLINTFX_CHECK(unc_name_is_malformed(R"(\\servidor\.\pasta\..\pipe\x)"));
    GLINTFX_CHECK(unc_name_is_malformed(R"(\\servidor\.\pasta\x)"));
    GLINTFX_CHECK(unc_name_is_malformed(R"(\\servidor\pasta\...\x)"));
}

GLINTFX_TEST(unc_paths_with_host_and_share_are_not_malformed) {
    using asset::detail::unc_name_is_malformed;
    GLINTFX_CHECK(!unc_name_is_malformed(R"(\\servidor\pasta\x)"));
    GLINTFX_CHECK(!unc_name_is_malformed(R"(\\servidor\pasta\.\x)"));
    GLINTFX_CHECK(!unc_name_is_malformed(R"(C:\x)"));
    GLINTFX_CHECK(!unc_name_is_malformed("model.gltf"));
}

GLINTFX_TEST(network_folders_are_not_named_pipe_channels) {
    using asset::detail::path_names_named_pipe_channel;
    GLINTFX_CHECK(!path_names_named_pipe_channel(R"(\\servidor\mailslotx\x)"));
    GLINTFX_CHECK(!path_names_named_pipe_channel(R"(\\servidor\pasta\x)"));
    GLINTFX_CHECK(!path_names_named_pipe_channel(R"(\\servidor\pipeline\x)"));
    GLINTFX_CHECK(!path_names_named_pipe_channel(R"(\\pipe\share\x)"));
    GLINTFX_CHECK(!path_names_named_pipe_channel(R"(\\?\UNC\servidor\pasta\x)"));
    GLINTFX_CHECK(!path_names_named_pipe_channel(R"(C:\pipe\x)"));
}

// A control byte must not spell the verbatim marker '?'. 0x1F | 0x20 == 0x3F, the byte of '?', so
// the host slot "\x1F" used to read as "?" and the share was then looked for as "unc". Here "\x1F"
// is an ordinary host and "pipe" its share: a named-pipe channel. Windows refuses the control byte
// itself, but the classifier must not depend on that.
GLINTFX_TEST(control_byte_does_not_spell_the_verbatim_marker) {
    using asset::detail::path_names_named_pipe_channel;
    GLINTFX_CHECK(path_names_named_pipe_channel("\\\\\x1F\\pipe\\x"));
}

// A directory is not a file: refused as invalid_argument on every system. On Windows the open
// uses FILE_FLAG_BACKUP_SEMANTICS, so the directory opens and the handle check refuses it. Before
// that, the Windows open reported io_failure (ERROR_ACCESS_DENIED), so this case was red there.
GLINTFX_TEST(directory_is_invalid_argument_on_every_system) {
    const std::filesystem::path dir =
        std::filesystem::temp_directory_path() / "glintfx_asset_refusal_directory";
    std::error_code ignored;
    std::filesystem::create_directories(dir, ignored);
    const auto result = asset::gltfx_load_file_bytes(dir.string());
    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK(result.err().code() == glintfx::gltfx_err_code::invalid_argument);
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
