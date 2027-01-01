// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstddef>
#include <new>
#include <print>

#include <glintfx/core/diag/id.hpp>
#include <glintfx/core/diag/lookup.hpp>

#include "harness/check.hpp"
#include "harness/png_alloc_counter.hpp"
#include "harness/test_registry.hpp"

// diag_no_alloc_test.cpp - DIAG-D1: the five queries of the diagnostic registry ask for no
// memory, for a known identifier and for an unknown one. The global operator new is replaced
// (harness/png_alloc_counter.cpp).
//
// DECLARED LIMIT, the same as err_no_alloc_test.cpp's: on Windows with a shared library, the
// replacement of this executable does not reach the DLL, so a request made inside the library
// would go unseen on that one leg.

namespace {

namespace counter = glintfx::test::png_alloc;

std::size_t ask_everything(glintfx::gltfx_diag_id id) {
    return glintfx::gltfx_diag_name(id).size() + glintfx::gltfx_diag_number(id).size() +
           glintfx::gltfx_diag_message(id).size() + glintfx::gltfx_diag_help(id).size() +
           glintfx::gltfx_diag_url(id).size();
}

} // namespace

GLINTFX_TEST(the_counter_sees_a_request) {
    // Calibration: without it, a zero below could come from a counter that counts nothing.
    counter::start(0);
    void *volatile request = ::operator new(16);
    counter::stop();
    ::operator delete(request);
    GLINTFX_CHECK_EQ(counter::requests().count, std::size_t{1});
}

GLINTFX_TEST(the_five_queries_ask_for_no_memory) {
    constexpr std::array ids{
        glintfx::gltfx_diag_id::asset_file_missing,
        glintfx::gltfx_diag_id::gfss_color_bad_hex,
        glintfx::gltfx_diag_id::unknown,
    };
    std::size_t bytes_seen = 0;
    counter::start(0);
    for (const glintfx::gltfx_diag_id id : ids) {
        bytes_seen += ask_everything(id);
    }
    counter::stop();
    GLINTFX_CHECK_EQ(counter::requests().count, std::size_t{0});
    GLINTFX_CHECK(bytes_seen > 0);
    std::println("diag_no_alloc_test: {} identifier(s) asked, {} byte(s) of text seen", ids.size(),
                 bytes_seen);
}
