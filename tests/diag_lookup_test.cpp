// SPDX-License-Identifier: AGPL-3.0-or-later
// Additional permission for the Steamworks SDK: see STEAMWORKS-EXCEPTION.md
#include <array>
#include <cstdint>
#include <format>
#include <print>
#include <string>
#include <string_view>

#include <glintfx/core/diag/id.hpp>
#include <glintfx/core/diag/lookup.hpp>

#include "core/diag/table.hpp"
#include "harness/check.hpp"
#include "harness/test_registry.hpp"

// diag_lookup_test.cpp - DIAG-D1: the five public queries of the diagnostic registry. The
// internal table (src/core/diag/table.cpp, compiled into this test too) is what enumerates the
// entries, so an identifier added to the registry is checked here without editing this file.

namespace {

using glintfx::gltfx_diag_id;

static_assert(noexcept(glintfx::gltfx_diag_name(gltfx_diag_id::unknown)));
static_assert(noexcept(glintfx::gltfx_diag_number(gltfx_diag_id::unknown)));
static_assert(noexcept(glintfx::gltfx_diag_message(gltfx_diag_id::unknown)));
static_assert(noexcept(glintfx::gltfx_diag_help(gltfx_diag_id::unknown)));
static_assert(noexcept(glintfx::gltfx_diag_url(gltfx_diag_id::unknown)));

void check_answers(const glintfx::core::diag_entry &entry) {
    const std::string number = std::format("GF{:04}", static_cast<std::uint32_t>(entry.id));
    GLINTFX_CHECK(glintfx::gltfx_diag_name(entry.id) == entry.name);
    GLINTFX_CHECK(glintfx::gltfx_diag_name(entry.id) != std::string_view{"unknown"});
    GLINTFX_CHECK(glintfx::gltfx_diag_number(entry.id) == number);
    GLINTFX_CHECK(!glintfx::gltfx_diag_message(entry.id).empty());
    GLINTFX_CHECK(!glintfx::gltfx_diag_help(entry.id).empty());
    GLINTFX_CHECK(glintfx::gltfx_diag_url(entry.id).ends_with(number));
}

} // namespace

GLINTFX_TEST(unknown_identifier_gives_unknown_and_empty_views) {
    // The casts simulate a value from a newer glintfx: the point of the case.
    constexpr std::array<gltfx_diag_id, 3> outside{
        gltfx_diag_id::unknown,
        // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: see above
        static_cast<gltfx_diag_id>(9999U),
        // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange) reason: see above
        static_cast<gltfx_diag_id>(0xFFFFFFFFU),
    };
    for (const gltfx_diag_id id : outside) {
        GLINTFX_CHECK(glintfx::gltfx_diag_name(id) == std::string_view{"unknown"});
        GLINTFX_CHECK(glintfx::gltfx_diag_number(id).empty());
        GLINTFX_CHECK(glintfx::gltfx_diag_message(id).empty());
        GLINTFX_CHECK(glintfx::gltfx_diag_help(id).empty());
        GLINTFX_CHECK(glintfx::gltfx_diag_url(id).empty());
    }
}

GLINTFX_TEST(published_identifiers_keep_their_number_and_name) {
    GLINTFX_CHECK_EQ(static_cast<std::uint32_t>(gltfx_diag_id::asset_file_missing), 1003U);
    GLINTFX_CHECK_EQ(static_cast<std::uint32_t>(gltfx_diag_id::gfss_color_bad_hex), 3012U);
    GLINTFX_CHECK(glintfx::gltfx_diag_name(gltfx_diag_id::asset_file_missing) ==
                  std::string_view{"asset_file_missing"});
    GLINTFX_CHECK(glintfx::gltfx_diag_number(gltfx_diag_id::gfss_color_bad_hex) ==
                  std::string_view{"GF3012"});
}

GLINTFX_TEST(every_registry_entry_answers_the_five_queries) {
    const auto table = glintfx::core::diag_table();
    GLINTFX_CHECK(!table.empty()); // GL-40: nothing enumerated is a failure
    for (const glintfx::core::diag_entry &entry : table) {
        GLINTFX_CHECK(entry.id != gltfx_diag_id::unknown);
        GLINTFX_CHECK(entry.code != glintfx::gltfx_err_code::unknown);
        check_answers(entry);
    }
    std::println("diag_lookup_test: {} registry entr(ies) checked", table.size());
}
