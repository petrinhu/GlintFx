// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
// tests/stdin_bytes_alloc_probe.cpp - the second child process of stdin_bytes_child_test.py, the
// proof of docs/api-conventions.md R5(b) for gltfx_read_stdin_bytes(): the vector that comes back
// is allocated on the consumer's side of the library boundary. The executable replaces the global
// operator new (harness/png_alloc_counter.cpp) and reports, as "<size> <requests>", the bytes read
// and how many scalar requests of exactly that size it saw during the call. The script gives it a
// redirected file smaller than one piece, so the vector asks once, for the whole size.
//
// DECLARED: on the Windows shared build a request made inside the library would not be seen here,
// so the count proves the side. On the other targets one allocator serves the process: it proves
// the request and its size, not the side.

#include <cstddef>
#include <cstdio>

#include <glintfx/platform/io/stdin_bytes.hpp>

#include "harness/png_alloc_counter.hpp"

int main() {
    namespace counter = glintfx::test::png_alloc;
    counter::start(0);
    const auto result = glintfx::io::gltfx_read_stdin_bytes();
    counter::stop();
    if (result.has_error()) {
        return 1;
    }
    const counter::request_log log = counter::requests();
    std::size_t matching = 0;
    for (std::size_t i = 0; i < log.count && i < counter::k_max_logged; ++i) {
        matching += !log.arrays[i] && log.sizes[i] == result.value().size() ? 1 : 0;
    }
    std::printf("%zu %zu\n", result.value().size(), matching);
    return 0;
}
