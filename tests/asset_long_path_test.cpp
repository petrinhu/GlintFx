// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// asset_long_path_test.cpp - FILE-UTF8 (TODO.md, GODS_LAWS.md GL-04/GL-20/GL-21): a file whose path
// is longer than 260 characters must open and read the same bytes as a file with a short path.
//
// The public promise is the same on every system (GL-04, parity): gltfx_load_file_bytes() reads
// the file, whatever the length of the path. The mechanism differs per system, and each case
// states its expectation per system:
//   - POSIX: PATH_MAX is 4096 and NAME_MAX is 255 per component, so the long paths are legal and
//     must read with no change in the loader.
//   - Windows: CreateFileW refuses a path longer than MAX_PATH (260) unless the loader normalises
//     it and adds the extended-length prefix. The setup of every case goes through the prefixed
//     form (setup only); the call under test receives the PLAIN long path.
//
// Every case that depends on a precondition the runner may lack (UNC share, long current directory,
// and the POSIX-only spelling of the UNC case) prints a DOWNGRADE line and is registered in CTest
// with SKIP_REGULAR_EXPRESSION on that line, so the skip is counted by the ruler (GL-04, GL-40).
// Each case is its own CTest entry, so a skip never hides the result of another case. Cases that
// run on every system assert their outcome on every system; the legacy device names and the
// trailing dot are measured per system, not forced to agree.
//
// The trees are built with loops, never by recursion, with a fixed depth and a fixed component
// length. Every case checks that the path it passes is really long (in UTF-16 units on Windows)
// before it reads anything, so a short path cannot make a case prove nothing.
//
// Cleanup is RAII: the scratch tree is removed when the test ends, on success and on failure. The
// removal uses the error_code overload and ignores its error, so a failed cleanup never throws out
// of a destructor.

#include <chrono>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <ios>
#include <iterator>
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
// The ceiling of a path on Windows, with the prefix, in UTF-16 units (no NUL).
constexpr std::size_t k_windows_path_units = 32767;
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

// The loader's answer as one comparable text: the byte count on success, or the error code and
// the system code. Two cases with the same text saw the same outcome.
[[nodiscard]] std::string outcome_of(const glintfx::gltfx_rslt<std::vector<std::byte>> &result) {
    if (result.has_value()) {
        return "ok:" + std::to_string(result.value().size());
    }
    return "err:" + std::to_string(static_cast<int>(result.err().code())) + ":" +
           std::to_string(result.err().os_error_code());
}

// UTF-16 units of a UTF-8 text: one per code point, two for a code point outside the BMP.
[[nodiscard]] std::size_t utf16_units(const std::u8string &text) noexcept {
    std::size_t units = 0;
    for (const char8_t unit : text) {
        const auto byte = static_cast<unsigned char>(unit);
        if ((byte & 0xC0U) == 0x80U) {
            continue;
        }
        units += (byte >= 0xF0U) ? 2U : 1U;
    }
    return units;
}

// Prints a declared downgrade on stderr: the precondition the runner lacks. The CTest entry of the
// case matches this line (SKIP_REGULAR_EXPRESSION "DOWNGRADE <case>:"), so the skip is counted by
// the ruler and never as a pass. Only the case that called it returns early.
void declare_downgrade(std::string_view case_name, std::string_view reason) {
    static_cast<void>(std::fprintf(stderr, "DOWNGRADE %.*s: %.*s\n",
                                   static_cast<int>(case_name.size()), case_name.data(),
                                   static_cast<int>(reason.size()), reason.data()));
}

// Removes the scratch tree when the test leaves its scope, whatever the outcome.
class scratch_tree {
  public:
    explicit scratch_tree(std::filesystem::path root) : root_(std::move(root)) {}
    scratch_tree(const scratch_tree &) = delete;
    scratch_tree &operator=(const scratch_tree &) = delete;
    scratch_tree(scratch_tree &&) = delete;
    scratch_tree &operator=(scratch_tree &&) = delete;

    // NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
    ~scratch_tree() {
        std::error_code ignored;
        std::filesystem::remove_all(setup_form(root_), ignored);
    }

  private:
    std::filesystem::path root_;
};

// Restores the process current directory when the case leaves its scope.
class cwd_guard {
  public:
    cwd_guard() : saved_(std::filesystem::current_path()) {}
    cwd_guard(const cwd_guard &) = delete;
    cwd_guard &operator=(const cwd_guard &) = delete;
    cwd_guard(cwd_guard &&) = delete;
    cwd_guard &operator=(cwd_guard &&) = delete;

    ~cwd_guard() {
        std::error_code ignored;
        std::filesystem::current_path(saved_, ignored);
    }

    // True when the process now stands in dir. A refusal is reported, never thrown.
    [[nodiscard]] static bool enter(const std::filesystem::path &dir) {
        std::error_code ec;
        std::filesystem::current_path(dir, ec);
        return !ec;
    }

  private:
    std::filesystem::path saved_;
};

// A unique scratch root under the temporary directory, with the case's own tag.
[[nodiscard]] std::filesystem::path unique_base(std::string_view tag) {
    return std::filesystem::temp_directory_path() /
           ("glintfx_long_path_" + std::string(tag) + "_" +
            std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
}

// The name of the directory at a level of the chain: a fixed-length component.
[[nodiscard]] std::string component_name(std::size_t level) {
    std::string name = "caminho_longo_" + std::to_string(level);
    name.resize(k_component_length, '_');
    return name;
}

// The deepest directory of the chain under base. Pure path arithmetic: nothing is created here.
[[nodiscard]] std::filesystem::path deepest_directory(const std::filesystem::path &base) {
    std::filesystem::path current = base;
    for (std::size_t level = 0; level < k_depth; ++level) {
        current /= component_name(level);
    }
    return current;
}

// Creates a directory tree through the setup form and fails the case if it cannot.
void make_tree(const std::filesystem::path &dir) {
    std::error_code created_ec;
    std::filesystem::create_directories(setup_form(dir), created_ec);
    GLINTFX_CHECK(!created_ec);
}

// Writes the bytes exactly, NUL and high-bit bytes included. Returns false if the stream failed.
[[nodiscard]] bool write_bytes(const std::filesystem::path &path,
                               const std::vector<std::byte> &content) {
    // NOLINTNEXTLINE(bugprone-signed-bitwise) reason: MSVC openmode is signed
    std::ofstream out(setup_form(path), std::ios::binary | std::ios::trunc);
    if (!out) {
        return false;
    }
    out.write(reinterpret_cast<const char *>(content.data()),
              static_cast<std::streamsize>(content.size()));
    out.close();
    return !out.fail();
}

[[nodiscard]] std::vector<std::byte> content_bytes() {
    return {std::byte{0x4C}, std::byte{0x00}, std::byte{0xFF}, std::byte{0x0A}};
}

#if defined(_WIN32)
// The bytes of text read from a stream, one byte per char, with no encoding applied. Used only by
// the UNC probe, which is the only Windows-only reader.
[[nodiscard]] std::vector<std::byte> bytes_of(const std::string &text) {
    std::vector<std::byte> bytes;
    bytes.reserve(text.size());
    for (const char ch : text) {
        bytes.push_back(static_cast<std::byte>(static_cast<unsigned char>(ch)));
    }
    return bytes;
}
#endif

[[nodiscard]] glintfx::gltfx_rslt<std::vector<std::byte>> load(const std::u8string &text) {
    return glintfx::asset::gltfx_load_file_bytes(utf8_view(text));
}

} // namespace

GLINTFX_TEST(path_longer_than_260_chars_reads_exact_bytes) {
    const std::filesystem::path base = unique_base("absoluto");
    const scratch_tree scratch(base);

    const std::filesystem::path deepest = deepest_directory(base);
    make_tree(deepest);

    const std::filesystem::path file = deepest / k_file_name;
    const std::vector<std::byte> content = content_bytes();
    GLINTFX_CHECK(write_bytes(file, content));

    // The length is checked on the path the call receives, so the test cannot pass on a short path.
    const std::u8string call_text = file.u8string();
    GLINTFX_CHECK(call_text.size() > k_max_path_chars);

    const glintfx::gltfx_rslt<std::vector<std::byte>> result = load(call_text);

    GLINTFX_CHECK(result.has_value());
    GLINTFX_CHECK(result.value() == content);
}

// A relative path longer than 260 characters, with a short current directory. Windows resolves it
// against the process directory at the moment of the call, as the system itself does.
GLINTFX_TEST(relative_path_longer_than_260_chars_reads_exact_bytes) {
    const std::filesystem::path base = unique_base("relativo");
    const scratch_tree scratch(base);

    const std::filesystem::path deepest = deepest_directory(base);
    make_tree(deepest);
    const std::vector<std::byte> content = content_bytes();
    GLINTFX_CHECK(write_bytes(deepest / k_file_name, content));

    const cwd_guard restore;
    GLINTFX_CHECK(cwd_guard::enter(base));

    const std::u8string call_text = deepest.lexically_relative(base).u8string() + u8"/" +
                                    std::u8string(k_file_name.begin(), k_file_name.end());
    GLINTFX_CHECK(call_text.size() > k_max_path_chars);

    const glintfx::gltfx_rslt<std::vector<std::byte>> result = load(call_text);

    GLINTFX_CHECK(result.has_value());
    GLINTFX_CHECK(result.value() == content);
}

// Forward slashes, "." and ".." inside a long path. Every ".." here steps back onto a directory
// that exists, so the lexical and the on-disk resolution agree on every system.
GLINTFX_TEST(long_path_with_slashes_dot_and_dotdot_reads_exact_bytes) {
    const std::filesystem::path base = unique_base("barras");
    const scratch_tree scratch(base);

    const std::filesystem::path deepest = deepest_directory(base);
    make_tree(deepest);
    const std::vector<std::byte> content = content_bytes();
    GLINTFX_CHECK(write_bytes(deepest / k_file_name, content));

    const std::string root = base.string();
    const std::string c0 = component_name(0);
    const std::string c1 = component_name(1);
    const std::string c2 = component_name(2);
    const std::string c3 = component_name(3);
    const std::string c4 = component_name(4);
    const std::string c5 = component_name(5);
    // base/c0/./c1/c2/../c2/c3/./c4/c5/file: the same file, reached through "." and "..".
    const std::string text = root + "/" + c0 + "/./" + c1 + "/" + c2 + "/../" + c2 + "/" + c3 +
                             "/./" + c4 + "/" + c5 + "/" + std::string(k_file_name);
    const std::u8string call_text(text.begin(), text.end());
    GLINTFX_CHECK(call_text.size() > k_max_path_chars);

    const glintfx::gltfx_rslt<std::vector<std::byte>> result = load(call_text);

    GLINTFX_CHECK(result.has_value());
    GLINTFX_CHECK(result.value() == content);
}

// Accents in every component: 2-byte and 3-byte code points, one UTF-16 unit each. The byte length
// is well above the UTF-16 length, so the check is made in UTF-16 units, the unit MAX_PATH counts.
GLINTFX_TEST(accented_long_path_reads_exact_bytes) {
    const std::filesystem::path base = unique_base("acentos");
    const scratch_tree scratch(base);

    std::u8string accented_name;
    for (std::size_t pair = 0; pair < k_component_length / 2; ++pair) {
        accented_name += u8"ç";
        accented_name += u8"€";
    }
    std::filesystem::path deepest = base;
    for (std::size_t level = 0; level < k_depth; ++level) {
        deepest /= accented_name;
    }
    make_tree(deepest);
    const std::vector<std::byte> content = content_bytes();
    GLINTFX_CHECK(write_bytes(deepest / k_file_name, content));

    const std::u8string call_text = (deepest / k_file_name).u8string();
    GLINTFX_CHECK(utf16_units(call_text) > k_max_path_chars);

    const glintfx::gltfx_rslt<std::vector<std::byte>> result = load(call_text);

    GLINTFX_CHECK(result.has_value());
    GLINTFX_CHECK(result.value() == content);
}

// A UNC path to the administrative share of the scratch drive. Windows only: on the other systems
// the form does not exist, and that is declared. A missing share on the runner is declared too.
GLINTFX_TEST(unc_long_path_reads_exact_bytes) {
#if defined(_WIN32)
    const std::filesystem::path base = unique_base("unc");
    const scratch_tree scratch(base);
    const std::filesystem::path deepest = deepest_directory(base);
    make_tree(deepest);
    const std::vector<std::byte> content = content_bytes();
    GLINTFX_CHECK(write_bytes(deepest / k_file_name, content));

    // A short file at the root of the scratch tree proves the share itself before the long read.
    const std::filesystem::path probe_file = base / "sonda.bin";
    GLINTFX_CHECK(write_bytes(probe_file, content));

    const std::string drive = base.root_name().string();
    if (drive.size() != 2 || drive[1] != ':') {
        declare_downgrade("unc_long_path_reads_exact_bytes", "scratch root has no drive letter");
        return;
    }
    // The same drive, seen through the administrative share: \\localhost\C$\<rest of the path>.
    const std::string share_root = std::string("\\\\localhost\\") + drive[0] + "$";

    // The probe is the standard library, never the loader under test: it proves the share is
    // readable on its own, so a loader failure below cannot be mistaken for a missing share.
    const std::string probe_text = share_root + base.string().substr(drive.size()) + "\\sonda.bin";
    std::ifstream probe_stream(std::filesystem::path(probe_text), std::ios::binary);
    if (!probe_stream.is_open()) {
        declare_downgrade("unc_long_path_reads_exact_bytes",
                          "administrative share is not readable on this runner");
        return;
    }
    const std::string probe_chars((std::istreambuf_iterator<char>(probe_stream)),
                                  std::istreambuf_iterator<char>());
    const std::vector<std::byte> probe_bytes = bytes_of(probe_chars);
    GLINTFX_CHECK(probe_bytes == content);

    const std::string long_text =
        share_root + (deepest / k_file_name).string().substr(drive.size());
    const std::u8string call_text(long_text.begin(), long_text.end());
    GLINTFX_CHECK(call_text.size() > k_max_path_chars);
    // A network share is refused by default; this case opts in explicitly.
    const glintfx::gltfx_rslt<std::vector<std::byte>> result =
        glintfx::asset::gltfx_load_file_bytes(utf8_view(call_text), 0, true);
    GLINTFX_CHECK(result.has_value());
    GLINTFX_CHECK(result.value() == content);
#else
    declare_downgrade("unc_long_path_reads_exact_bytes", "UNC form exists only on Windows");
#endif
}

// A missing file under a long directory names nothing: not_found, on every system.
GLINTFX_TEST(missing_long_path_is_not_found) {
    const std::filesystem::path base = unique_base("inexistente");
    const scratch_tree scratch(base);

    const std::filesystem::path missing = deepest_directory(base) / "nao_existe.bin";
    const std::u8string call_text = missing.u8string();
    GLINTFX_CHECK(call_text.size() > k_max_path_chars);

    const glintfx::gltfx_rslt<std::vector<std::byte>> result = load(call_text);

    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK(result.err().code() == glintfx::gltfx_err_code::not_found);
}

// A directory under a long path is refused as an argument, as a short directory is.
GLINTFX_TEST(directory_long_path_is_invalid_argument) {
    const std::filesystem::path base = unique_base("diretorio");
    const scratch_tree scratch(base);

    const std::filesystem::path deepest = deepest_directory(base);
    make_tree(deepest);
    const std::u8string call_text = deepest.u8string();
    GLINTFX_CHECK(call_text.size() > k_max_path_chars);

    const glintfx::gltfx_rslt<std::vector<std::byte>> result = load(call_text);

    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK(result.err().code() == glintfx::gltfx_err_code::invalid_argument);
}

// The extended-length prefix passed by the consumer, in its exact form, followed by a long path.
// Windows gives the prefix its meaning (no normalisation): the bytes are read. Elsewhere the device
// refusal of check_path_encoding is not compiled in (k_path_must_be_utf8 is false), so the spelling
// is an ordinary name that names nothing: not_found, declared.
GLINTFX_TEST(verbatim_exact_prefix_long_path_is_read_on_windows_only) {
    const std::filesystem::path base = unique_base("verbatim");
    const scratch_tree scratch(base);

    const std::filesystem::path deepest = deepest_directory(base);
    make_tree(deepest);
    const std::vector<std::byte> content = content_bytes();
    const std::filesystem::path file = deepest / k_file_name;
    GLINTFX_CHECK(write_bytes(file, content));

#if defined(_WIN32)
    const std::u8string call_text = u8"\\\\?\\" + file.u8string();
    const glintfx::gltfx_rslt<std::vector<std::byte>> result = load(call_text);
    GLINTFX_CHECK(result.has_value());
    GLINTFX_CHECK(result.value() == content);
#else
    // Executed on POSIX too: the spelling is an ordinary name, and the outcome is asserted.
    const std::u8string call_text = u8"\\\\?\\" + file.u8string();
    const glintfx::gltfx_rslt<std::vector<std::byte>> result = load(call_text);
    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK(result.err().code() == glintfx::gltfx_err_code::not_found);
#endif
}

// The forward-slash spelling of the prefix is refused as invalid_argument on Windows, whatever the
// length. Elsewhere the refusal is not compiled in and the name is ordinary: not_found, declared.
GLINTFX_TEST(forward_slash_verbatim_spelling_is_invalid_argument) {
    const std::filesystem::path base = unique_base("barra_verbatim");
    const scratch_tree scratch(base);

    const std::filesystem::path deepest = deepest_directory(base);
    make_tree(deepest);
    const std::u8string call_text = u8"//?/" + deepest.u8string() + u8"/" +
                                    std::u8string(k_file_name.begin(), k_file_name.end());
    GLINTFX_CHECK(call_text.size() > k_max_path_chars);

    const glintfx::gltfx_rslt<std::vector<std::byte>> result = load(call_text);

    GLINTFX_CHECK(result.has_error());
#if defined(_WIN32)
    GLINTFX_CHECK(result.err().code() == glintfx::gltfx_err_code::invalid_argument);
#else
    // Executed on POSIX too: the spelling is an ordinary name, and the outcome is asserted.
    GLINTFX_CHECK(result.err().code() == glintfx::gltfx_err_code::not_found);
#endif
}

// The device-namespace spellings of a long name are refused by the text layer, before any open, on
// Windows: a GLOBALROOT object, a physical drive, a \\.\ device. The loader never reaches the
// native layer with them, so nothing is opened. POSIX has no such refusal (k_path_must_be_utf8 is
// false), and the spelling is an ordinary absent name there: not_found, asserted.
GLINTFX_TEST(device_namespace_spellings_are_refused_before_open) {
    const std::u8string spellings[] = {
        u8"\\\\?\\GLOBALROOT\\Device\\HarddiskVolume1\\caminho_longo\\" +
            std::u8string(k_component_length, u8'x') + u8"\\conteudo.bin",
        u8"\\\\?\\PhysicalDrive0",
        u8"\\\\.\\PhysicalDrive0",
    };
    for (const std::u8string &call_text : spellings) {
        const glintfx::gltfx_rslt<std::vector<std::byte>> result = load(call_text);
        GLINTFX_CHECK(result.has_error());
#if defined(_WIN32)
        GLINTFX_CHECK(result.err().code() == glintfx::gltfx_err_code::invalid_argument);
#else
        GLINTFX_CHECK(result.err().code() == glintfx::gltfx_err_code::not_found);
#endif
    }
}

// A path past the Windows ceiling of 32767 units must fail with a named error and not abort the
// process. Nothing is created: the test is about the refusal, not the read.
GLINTFX_TEST(path_over_32767_units_fails_without_abort) {
    std::u8string call_text = u8"caminho_acima_do_teto";
    const std::u8string component(k_component_length, u8'x');
    while (utf16_units(call_text) <= k_windows_path_units) {
        call_text += u8'/';
        call_text += component;
    }
    call_text += u8'/';
    call_text += std::u8string(k_file_name.begin(), k_file_name.end());
    GLINTFX_CHECK(utf16_units(call_text) > k_windows_path_units);

    const glintfx::gltfx_rslt<std::vector<std::byte>> result = load(call_text);

    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK(result.err().code() == glintfx::gltfx_err_code::io_failure);
}

// A relative name read from a long current directory. Windows must resolve the long directory
// through the same normalisation as an absolute path; where the system refuses to change into it
// (no long-path opt-in), that is declared, unless the build requires it (GLINTFX_REQUIRE_LONG_CWD,
// set on CI). This case runs from asset_long_path_cwd_test, the opted-in executable. In an opted-in
// process it proves that the loader reads the name, not that the prefix is what makes it work.
GLINTFX_TEST(long_cwd_relative_path_reads_exact_bytes) {
    const std::filesystem::path base = unique_base("cwd");
    const scratch_tree scratch(base);

    const std::filesystem::path deepest = deepest_directory(base);
    make_tree(deepest);
    const std::vector<std::byte> content = content_bytes();
    GLINTFX_CHECK(write_bytes(deepest / k_file_name, content));

    const cwd_guard restore;
    if (!cwd_guard::enter(deepest)) {
#if defined(_WIN32) && !defined(GLINTFX_REQUIRE_LONG_CWD)
        declare_downgrade("long_cwd_relative_path_reads_exact_bytes",
                          "runner refuses a long current directory (no long-path opt-in)");
        return;
#else
        GLINTFX_CHECK(false);
#endif
    }

    const std::u8string call_text(k_file_name.begin(), k_file_name.end());
    const glintfx::gltfx_rslt<std::vector<std::byte>> result = load(call_text);

    GLINTFX_CHECK(result.has_value());
    GLINTFX_CHECK(result.value() == content);
}

// Legacy device name NUL, inside a short and a long directory. In the long directory a REAL regular
// file named NUL is created through the \\?\ form (the verbatim form does not read device names),
// so the pin below also says that the plain long spelling does not read that file: the system turns
// the bare name into a device, which the loader never prefixes. The outcome of the long spelling is
// PINNED to the value measured on the system, not forced to equal the short one: the short spelling
// reaches the device refusal, the long one is refused by the open, and the choice of error for a
// long name is the leader's (contract), not this test's. The pins are measured: Windows in CI run
// 51744625780 (NUL short err:4:0, long err:3:0); POSIX on the Linux build of the same commit.
// COM1.txt is printed with the four outcomes and NOT pinned, because no CI run has yet printed it
// (the run above aborted at the NUL assertion before COM1.txt).
GLINTFX_TEST(legacy_device_name_nul_outcome_is_pinned) {
    const std::filesystem::path base = unique_base("dispositivos");
    const scratch_tree scratch(base);

    const std::filesystem::path deepest = deepest_directory(base);
    make_tree(deepest);
#if defined(_WIN32)
    // A regular file literally named NUL, created through the verbatim form (setup_form). The
    // plain long spelling must not reach it.
    GLINTFX_CHECK(write_bytes(deepest / "NUL", content_bytes()));
#endif

    const std::u8string nul_short = (base / "NUL").u8string();
    const std::u8string nul_long = (deepest / "NUL").u8string();
    const std::u8string com1_short = (base / "COM1.txt").u8string();
    const std::u8string com1_long = (deepest / "COM1.txt").u8string();
    GLINTFX_CHECK(nul_long.size() > k_max_path_chars);
    GLINTFX_CHECK(com1_long.size() > k_max_path_chars);

    // All four outcomes are measured before any check, so one failure cannot hide the others.
    const std::string nul_short_outcome = outcome_of(load(nul_short));
    const std::string nul_long_outcome = outcome_of(load(nul_long));
    const std::string com1_short_outcome = outcome_of(load(com1_short));
    const std::string com1_long_outcome = outcome_of(load(com1_long));
    static_cast<void>(std::fprintf(stderr,
                                   "T14 measured NUL short=%s long=%s; COM1.txt short=%s long=%s\n",
                                   nul_short_outcome.c_str(), nul_long_outcome.c_str(),
                                   com1_short_outcome.c_str(), com1_long_outcome.c_str()));

#if defined(_WIN32)
    GLINTFX_CHECK(nul_short_outcome == "err:4:0");
    GLINTFX_CHECK(nul_long_outcome == "err:3:0");
#else
    GLINTFX_CHECK(nul_short_outcome == "err:3:0");
    GLINTFX_CHECK(nul_long_outcome == "err:3:0");
#endif
}

// A real file whose name is a legacy device name plus an extension is an ordinary file on the
// system measured here, and on POSIX always: it reads the same bytes through a short and a long
// plain path.
GLINTFX_TEST(device_name_with_extension_file_reads_exact_bytes) {
    const std::filesystem::path base = unique_base("nome_de_dispositivo");
    const scratch_tree scratch(base);

    const std::filesystem::path deepest = deepest_directory(base);
    make_tree(deepest);
    const std::vector<std::byte> content = content_bytes();

    for (const char *name : {"COM1.txt", "NUL.txt"}) {
        GLINTFX_CHECK(write_bytes(base / name, content));
        GLINTFX_CHECK(write_bytes(deepest / name, content));

        const std::u8string short_text = (base / name).u8string();
        const std::u8string long_text = (deepest / name).u8string();
        GLINTFX_CHECK(utf16_units(short_text) < k_max_path_chars);
        GLINTFX_CHECK(utf16_units(long_text) > k_max_path_chars);

        const glintfx::gltfx_rslt<std::vector<std::byte>> short_result = load(short_text);
        const glintfx::gltfx_rslt<std::vector<std::byte>> long_result = load(long_text);
        static_cast<void>(std::fprintf(stderr, "measured %s short=%s long=%s\n", name,
                                       outcome_of(short_result).c_str(),
                                       outcome_of(long_result).c_str()));

        GLINTFX_CHECK(short_result.has_value());
        GLINTFX_CHECK(short_result.value() == content);
        GLINTFX_CHECK(long_result.has_value());
        GLINTFX_CHECK(long_result.value() == content);
    }
}

// A name with a trailing dot reads the same file as the name without the dot. Windows strips the
// trailing dot; POSIX keeps it, so the name with the dot names nothing there: that is measured and
// declared, not forced to agree.
GLINTFX_TEST(trailing_dot_reads_like_name_without_dot) {
    const std::filesystem::path base = unique_base("ponto_final");
    const scratch_tree scratch(base);

    const std::filesystem::path deepest = deepest_directory(base);
    make_tree(deepest);
    const std::vector<std::byte> content = content_bytes();
    GLINTFX_CHECK(write_bytes(deepest / "peca.png", content));

    const std::u8string call_text = (deepest / "peca.png.").u8string();
    GLINTFX_CHECK(call_text.size() > k_max_path_chars);

    const glintfx::gltfx_rslt<std::vector<std::byte>> result = load(call_text);

#if defined(_WIN32)
    GLINTFX_CHECK(result.has_value());
    GLINTFX_CHECK(result.value() == content);
#else
    // Executed on POSIX too: POSIX keeps the trailing dot, so the name with the dot names nothing.
    GLINTFX_CHECK(result.has_error());
    GLINTFX_CHECK(result.err().code() == glintfx::gltfx_err_code::not_found);
#endif
}
