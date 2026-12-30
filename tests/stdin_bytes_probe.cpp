// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// tests/stdin_bytes_probe.cpp - the child process of stdin_bytes_child_test.py: reads its own
// standard input with the public gltfx_read_stdin_bytes() and reports what it got as text.
// argv[1] is max_bytes (0 = the library default). It starts no process.
//   ok <size> <hex bytes, or - when empty>
//   err <code name> <rejected value, or -> <system code>

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <string>

#include <glintfx/core/err_code.hpp>
#include <glintfx/platform/io/stdin_bytes.hpp>

// NOLINTNEXTLINE(bugprone-exception-escape) reason: a throw fails the test
int main(int argc, char *const *argv) {
    const unsigned long long max_bytes = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 0;
    const auto result = glintfx::io::gltfx_read_stdin_bytes(max_bytes);
    if (result.has_error()) {
        const std::string name{glintfx::gltfx_err_code_name(result.err().code())};
        const std::string rejected{result.err().rejected_value()};
        std::printf("err %s %s %lld\n", name.c_str(), rejected.empty() ? "-" : rejected.c_str(),
                    static_cast<long long>(result.err().os_error_code()));
        return 0;
    }
    std::printf("ok %zu ", result.value().size());
    for (const std::byte value : result.value()) {
        std::printf("%02x", std::to_integer<unsigned>(value));
    }
    std::printf("%s\n", result.value().empty() ? "-" : "");
    return 0;
}
