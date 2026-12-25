// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <print>
#include <string>

#if !defined(_WIN32)
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "platform/port/power_saver.hpp"

#include "harness/check.hpp"
#include "harness/test_registry.hpp"

#if !defined(_WIN32)
#include "platform/wayland/power_saver_adapter.hpp"
#include "platform/wayland/selected_power_saver_adapter.hpp"
#else
#include "platform/win32/selected_power_saver_adapter.hpp"
#endif

// power_saver_adapter_test.cpp - GFX-POWER-SAVER, P2 (D-WP1-0258). On Linux the
// reader runs against a FAKE file built under $TMPDIR (never /tmp). On Windows
// the one live case reads GetSystemPowerStatus and checks it is one of the three
// values; the Windows rule itself is closed in power_saver_status_rule_test.
using glintfx::platform::gltfx_power_saver;

#if !defined(_WIN32)
using glintfx::platform::read_power_saver_at;

namespace {

// Writes `content` to `path` (bytes, may include NUL), returns false on failure.
bool write_file(const std::string &path, const std::string &content) {
    std::FILE *file = std::fopen(path.c_str(), "wb");
    if (file == nullptr) {
        return false;
    }
    const bool ok = std::fwrite(content.data(), 1, content.size(), file) == content.size();
    return std::fclose(file) == 0 && ok;
}

// A fresh directory under $TMPDIR, or an empty string when it cannot be made.
std::string make_fake_dir() {
    const char *base = std::getenv("TMPDIR");
    const std::string templ =
        std::string(base != nullptr ? base : ".") + "/power_saver_adapter.XXXXXX";
    std::string buffer = templ;
    buffer.push_back('\0');
    if (mkdtemp(buffer.data()) == nullptr) {
        return {};
    }
    return std::string(buffer.c_str());
}

} // namespace

GLINTFX_TEST(power_saver_adapter_reads_fake_profile_file) {
    const std::string dir = make_fake_dir();
    GLINTFX_CHECK(!dir.empty());
    if (dir.empty()) {
        return;
    }
    const std::string path = dir + "/platform_profile";
    int analyzed = 0;
    int skipped = 0;

    // Absent file: unknown.
    GLINTFX_CHECK(read_power_saver_at(path.c_str()) == gltfx_power_saver::unknown);
    ++analyzed;

    GLINTFX_CHECK(write_file(path, ""));
    GLINTFX_CHECK(read_power_saver_at(path.c_str()) == gltfx_power_saver::unknown);
    ++analyzed;

    GLINTFX_CHECK(write_file(path, "low-power\n"));
    GLINTFX_CHECK(read_power_saver_at(path.c_str()) == gltfx_power_saver::on);
    ++analyzed;

    GLINTFX_CHECK(write_file(path, "balanced\n"));
    GLINTFX_CHECK(read_power_saver_at(path.c_str()) == gltfx_power_saver::off);
    ++analyzed;

    // Longer than the 64-byte buffer, starting with a valid name: fail closed.
    GLINTFX_CHECK(write_file(path, "low-power\n" + std::string(4096, 'x')));
    GLINTFX_CHECK(read_power_saver_at(path.c_str()) == gltfx_power_saver::unknown);
    ++analyzed;

    GLINTFX_CHECK(write_file(path, std::string(4096, 'a')));
    GLINTFX_CHECK(read_power_saver_at(path.c_str()) == gltfx_power_saver::unknown);
    ++analyzed;

    // A NUL inside the text: not a name.
    GLINTFX_CHECK(write_file(path, std::string("low-power\0x", 11)));
    GLINTFX_CHECK(read_power_saver_at(path.c_str()) == gltfx_power_saver::unknown);
    ++analyzed;

    // Unreadable file: permission 000. As root the permission is not enforced, so
    // the case is declared SKIPPED and counted, never silently passed.
    if (geteuid() == 0) {
        std::println("power_saver_adapter_test: CASO PULADO (root ignora permissao 000)");
        ++skipped;
    } else {
        GLINTFX_CHECK(write_file(path, "low-power\n"));
        GLINTFX_CHECK(chmod(path.c_str(), 0) == 0);
        GLINTFX_CHECK(read_power_saver_at(path.c_str()) == gltfx_power_saver::unknown);
        GLINTFX_CHECK(chmod(path.c_str(), 0644) == 0);
        ++analyzed;
    }

    GLINTFX_CHECK(std::remove(path.c_str()) == 0);
    GLINTFX_CHECK(rmdir(dir.c_str()) == 0);
    GLINTFX_CHECK_EQ(analyzed + skipped, 8);
    std::println("power_saver_adapter_test: {} caso(s) conferido(s), {} pulado(s), de 8", analyzed,
                 skipped);
}

#else

GLINTFX_TEST(power_saver_adapter_live_windows_reads_a_known_value) {
    using glintfx::platform::selected_power_saver_adapter;
    const selected_power_saver_adapter adapter{};
    const gltfx_power_saver value = adapter.read();
    const bool known = value == gltfx_power_saver::unknown || value == gltfx_power_saver::off ||
                       value == gltfx_power_saver::on;
    GLINTFX_CHECK(known);
    std::println("power_saver_adapter_test: leitura viva Windows = {}", static_cast<int>(value));
}

#endif
